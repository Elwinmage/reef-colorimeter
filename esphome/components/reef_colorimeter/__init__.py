"""Reef colorimeter: reads colorimetric water tests in a closed chamber.

The component brings to an ESPHome firmware what ESPHome does not have:
 - its own web page and JSON API on the web server of ESPHome (station,
   calibration on a picture, measurement, settings);
 - the colour analysis and the files it needs (flash partition "storage");
 - the reaction timers and the logic of the buttons and of the small screen;
 - the values waiting for Home Assistant while it cannot be reached.

Everything that is wired stays plain YAML: see the packages next to it.
"""

import gzip
from pathlib import Path

from esphome import automation, pins
import esphome.codegen as cg
from esphome.components import (
    binary_sensor,
    esp32,
    esp32_camera,
    light,
    sensor,
    switch,
    text_sensor,
    web_server_base,
)
from esphome.components.web_server_base import CONF_WEB_SERVER_BASE_ID
import esphome.config_validation as cv
from esphome.const import (
    CONF_CLK_PIN,
    CONF_CS_PIN,
    CONF_ID,
    CONF_MISO_PIN,
    CONF_MOSI_PIN,
    CONF_PASSWORD,
    CONF_STATUS,
    CONF_TRIGGER_ID,
    CONF_TYPE,
    CONF_USERNAME,
    CONF_VALUE,
    ENTITY_CATEGORY_DIAGNOSTIC,
)
from esphome.core import CORE

CODEOWNERS = ["@Elwinmage"]
DEPENDENCIES = ["esp32_camera", "network"]
AUTO_LOAD = ["web_server_base", "json", "sensor", "text_sensor"]

VERSION = "0.4.0"

CONF_CAMERA_ID = "camera_id"
CONF_LIGHT_ID = "light_id"
CONF_AQUARIUM = "aquarium"
CONF_STORAGE_SIZE = "storage_size"
CONF_QUEUE = "queue"
CONF_RESULT = "result"
CONF_TIMERS = "timers"
CONF_TEST = "test"
CONF_INPUT = "input"
CONF_SECONDS = "seconds"
CONF_ON_RESULT = "on_result"
CONF_ON_ERROR = "on_error"
CONF_ON_CHOOSE = "on_choose"
CONF_ON_STATE = "on_state"
CONF_ON_DOSE = "on_dose"
CONF_ADVICE = "advice"
CONF_APPLY = "apply"
CONF_ON_TIMER_STARTED = "on_timer_started"
CONF_ON_TIMER_FINISHED = "on_timer_finished"
CONF_ON_TIMER_REMINDER = "on_timer_reminder"
CONF_ON_SLEEP = "on_sleep"
CONF_SLEEP_AFTER = "sleep_after"
CONF_SLED_ID = "sled_id"
CONF_POWER_HOLD_ID = "power_hold_id"
CONF_SD_CARD = "sd_card"
CONF_CMD_PIN = "cmd_pin"
CONF_DATA0_PIN = "data0_pin"

# down / up: next / previous that stop at the ends of the lists (knob)
INPUTS = ["next", "previous", "down", "up", "ok", "timer", "back"]

ns = cg.esphome_ns.namespace("reef_colorimeter")
ReefColorimeter = ns.class_("ReefColorimeter", cg.Component)
EventKind = ns.struct("Event").enum("Kind")

MeasureAction = ns.class_("MeasureAction", automation.Action)
InputAction = ns.class_("InputAction", automation.Action)
SelectAction = ns.class_("SelectAction", automation.Action)
StartTimerAction = ns.class_("StartTimerAction", automation.Action)
CancelTimerAction = ns.class_("CancelTimerAction", automation.Action)
ChooseAction = ns.class_("ChooseAction", automation.Action)
DiscardAction = ns.class_("DiscardAction", automation.Action)
SendQueueAction = ns.class_("SendQueueAction", automation.Action)
PowerOffAction = ns.class_("PowerOffAction", automation.Action)
AnswerDoseAction = ns.class_("AnswerDoseAction", automation.Action)
BusyCondition = ns.class_("BusyCondition", automation.Condition)

ResultTrigger = ns.class_(
    "ResultTrigger",
    automation.Trigger.template(
        cg.std_string, cg.std_string, cg.std_string, cg.float_, cg.std_string, cg.std_string
    ),
)
TimerTrigger = ns.class_(
    "TimerTrigger", automation.Trigger.template(cg.std_string, cg.std_string, cg.uint32)
)
TextTrigger = ns.class_("TextTrigger", automation.Trigger.template(cg.std_string))
DoseTrigger = ns.class_(
    "DoseTrigger",
    automation.Trigger.template(
        cg.std_string, cg.std_string, cg.std_string, cg.float_, cg.float_, cg.std_string
    ),
)

RESULT_ARGS = [
    (cg.std_string, "test"),
    (cg.std_string, "label"),
    (cg.std_string, "parameter"),
    (cg.float_, "value"),
    (cg.std_string, "unit"),
    (cg.std_string, "status"),
]
TIMER_ARGS = [(cg.std_string, "test"), (cg.std_string, "label"), (cg.uint32, "seconds")]
# What a dosing pump makes of the last value, then what became of its proposal
DOSE_ARGS = [
    (cg.std_string, "label"),
    (cg.std_string, "pump"),
    (cg.std_string, "status"),
    (cg.float_, "current"),
    (cg.float_, "proposed"),
    (cg.std_string, "unit"),
]

# trigger key -> (class, Event::Kind or None, arguments)
TRIGGERS = {
    CONF_ON_RESULT: (ResultTrigger, None, RESULT_ARGS),
    CONF_ON_ERROR: (TextTrigger, "kError", [(cg.std_string, "message")]),
    CONF_ON_CHOOSE: (TextTrigger, "kChoose", [(cg.std_string, "tests")]),
    CONF_ON_STATE: (TextTrigger, "kState", [(cg.std_string, "state")]),
    CONF_ON_DOSE: (DoseTrigger, None, DOSE_ARGS),
    CONF_ON_TIMER_STARTED: (TimerTrigger, "kTimerStarted", TIMER_ARGS),
    CONF_ON_TIMER_FINISHED: (TimerTrigger, "kTimerFinished", TIMER_ARGS),
    CONF_ON_TIMER_REMINDER: (TimerTrigger, "kTimerReminder", TIMER_ARGS),
    # Time to sleep (menu, idle time, action): the automation enters deep sleep
    CONF_ON_SLEEP: (TextTrigger, "kSleep", [(cg.std_string, "reason")]),
}


def _storage_size(value):
    """Size of the storage partition, rounded up to the 4 kB of a flash sector."""
    value = cv.validate_bytes(value)
    if value < 0x80000:
        raise cv.Invalid("The storage partition needs at least 512 kB")
    return (value + 0xFFF) & ~0xFFF


# Memory card: the slot of the Freenove board is wired as SD/MMC (one data
# line), the one of the XIAO Sense expansion board as SPI
SD_CARD_SCHEMA = cv.typed_schema(
    {
        "sdmmc": cv.Schema(
            {
                cv.Required(CONF_CLK_PIN): pins.internal_gpio_output_pin_number,
                cv.Required(CONF_CMD_PIN): pins.internal_gpio_output_pin_number,
                cv.Required(CONF_DATA0_PIN): pins.internal_gpio_output_pin_number,
            }
        ),
        "spi": cv.Schema(
            {
                cv.Required(CONF_CLK_PIN): pins.internal_gpio_output_pin_number,
                cv.Required(CONF_MOSI_PIN): pins.internal_gpio_output_pin_number,
                cv.Required(CONF_MISO_PIN): pins.internal_gpio_input_pin_number,
                cv.Required(CONF_CS_PIN): pins.internal_gpio_output_pin_number,
            }
        ),
    },
    lower=True,
)

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(ReefColorimeter),
            cv.GenerateID(CONF_CAMERA_ID): cv.use_id(esp32_camera.ESP32Camera),
            cv.GenerateID(CONF_WEB_SERVER_BASE_ID): cv.use_id(web_server_base.WebServerBase),
            # Light of the chamber: switched on for the pictures, off some time after
            cv.Optional(CONF_LIGHT_ID): cv.use_id(light.LightState),
            # Switch that is on while the sled is closed: no measurement with the sled
            # open, and closing it on a vial that is ready starts the measurement
            cv.Optional(CONF_SLED_ID): cv.use_id(binary_sensor.BinarySensor),
            # Keeps the supply on (package power-latch): released to switch off
            cv.Optional(CONF_POWER_HOLD_ID): cv.use_id(switch.Switch),
            # Memory card: photos of the calibrations, last measurements of each test
            cv.Optional(CONF_SD_CARD): SD_CARD_SCHEMA,
            # Aquarium of the reeftank integration (can be changed from the page)
            cv.Optional(CONF_AQUARIUM, default=""): cv.string,
            cv.Optional(CONF_STORAGE_SIZE, default="2097152B"): _storage_size,
            # Password of the page and of its API (none by default, as for ESPHome's own page)
            cv.Inclusive(CONF_USERNAME, "auth"): cv.string_strict,
            cv.Inclusive(CONF_PASSWORD, "auth"): cv.string_strict,
            cv.Optional(CONF_VALUE): sensor.sensor_schema(accuracy_decimals=2, icon="mdi:test-tube"),
            cv.Optional(CONF_QUEUE): sensor.sensor_schema(
                accuracy_decimals=0,
                icon="mdi:tray-full",
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
            cv.Optional(CONF_STATUS): text_sensor.text_sensor_schema(icon="mdi:state-machine"),
            cv.Optional(CONF_RESULT): text_sensor.text_sensor_schema(icon="mdi:test-tube"),
            cv.Optional(CONF_TIMERS): text_sensor.text_sensor_schema(icon="mdi:timer-sand"),
            # Idle time before on_sleep runs by itself (0 = never); can be
            # changed from the menu (Settings > Sleep after)
            cv.Optional(CONF_SLEEP_AFTER, default="0s"): cv.positive_time_period_seconds,
            **{
                cv.Optional(key): automation.validate_automation(
                    {cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(cls)}
                )
                for key, (cls, _, _) in TRIGGERS.items()
            },
        }
    ).extend(cv.COMPONENT_SCHEMA),
    cv.only_on_esp32,
)


async def to_code(config):
    base = await cg.get_variable(config[CONF_WEB_SERVER_BASE_ID])
    cam = await cg.get_variable(config[CONF_CAMERA_ID])
    var = cg.new_Pvariable(config[CONF_ID], base, cam)
    await cg.register_component(var, config)
    cg.add(var.set_version(VERSION))
    cg.add(var.set_default_aquarium(config[CONF_AQUARIUM]))
    if CONF_USERNAME in config:
        cg.add_define("USE_WEBSERVER_AUTH")
        cg.add(var.set_auth(config[CONF_USERNAME], config[CONF_PASSWORD]))
    if CONF_LIGHT_ID in config:
        cg.add(var.set_light(await cg.get_variable(config[CONF_LIGHT_ID])))
    if CONF_POWER_HOLD_ID in config:
        cg.add(var.set_power_hold(await cg.get_variable(config[CONF_POWER_HOLD_ID])))
    if CONF_SLED_ID in config:
        cg.add(var.set_sled(await cg.get_variable(config[CONF_SLED_ID])))
    if card := config.get(CONF_SD_CARD):
        cg.add_define("USE_REEF_COLORIMETER_SD")
        # FAT and the SD drivers are part of ESP-IDF but left out of ESPHome builds
        for component in ("fatfs", "sdmmc", "esp_driver_sdmmc", "esp_driver_sdspi", "wear_levelling"):
            esp32.include_builtin_idf_component(component)
        # Folder names are test ids: longer than the 8.3 names of plain FAT
        esp32.add_idf_sdkconfig_option("CONFIG_FATFS_LFN_HEAP", True)
        esp32.add_idf_sdkconfig_option("CONFIG_FATFS_MAX_LFN", 255)
        if card[CONF_TYPE] == "sdmmc":
            cg.add(var.set_card_sdmmc(card[CONF_CLK_PIN], card[CONF_CMD_PIN], card[CONF_DATA0_PIN]))
        else:
            cg.add(
                var.set_card_spi(
                    card[CONF_CLK_PIN], card[CONF_MOSI_PIN], card[CONF_MISO_PIN], card[CONF_CS_PIN]
                )
            )
    if CONF_VALUE in config:
        cg.add(var.set_value_sensor(await sensor.new_sensor(config[CONF_VALUE])))
    if CONF_QUEUE in config:
        cg.add(var.set_queue_sensor(await sensor.new_sensor(config[CONF_QUEUE])))
    if CONF_STATUS in config:
        cg.add(var.set_status_sensor(await text_sensor.new_text_sensor(config[CONF_STATUS])))
    if CONF_RESULT in config:
        cg.add(var.set_result_sensor(await text_sensor.new_text_sensor(config[CONF_RESULT])))
    if CONF_TIMERS in config:
        cg.add(var.set_timers_sensor(await text_sensor.new_text_sensor(config[CONF_TIMERS])))

    cg.add(var.set_sleep_after(config[CONF_SLEEP_AFTER].total_seconds))
    if config.get(CONF_ON_SLEEP):
        cg.add(var.set_sleep_capable(True))

    for key, (_, kind, args) in TRIGGERS.items():
        for conf in config.get(key, []):
            if kind is None:
                trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
            else:
                trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var, getattr(EventKind, kind))
            await automation.build_automation(trigger, args, conf)

    # The page of the device, gzipped, as a C array (same way as ESPHome's web_server)
    page = gzip.compress((Path(__file__).parent / "index.html").read_bytes(), compresslevel=9, mtime=0)
    cg.extern_progmem_array("REEF_COLORIMETER_PAGE_GZ", cg.uint8, list(page))
    cg.add(var.set_page(cg.RawExpression("REEF_COLORIMETER_PAGE_GZ"), len(page)))

    # Flash filesystem for the calibrations and the photos: SPIFFS is part of
    # ESP-IDF but left out of ESPHome builds by default; the component adds
    # its own data partition. Long names: "plate_<test id>.jpg".
    esp32.include_builtin_idf_component("spiffs")
    esp32.add_partition("storage", "data", "spiffs", config[CONF_STORAGE_SIZE])
    esp32.add_idf_sdkconfig_option("CONFIG_SPIFFS_OBJ_NAME_LEN", 64)
    # ESPHome builds leave out the directory functions of the file layer
    # (stat, unlink, rename, opendir...): the store needs them
    esp32.require_vfs_dir()
    # Catalog download from GitHub (HTTPS)
    esp32.request_http_client()
    esp32.require_certificate_bundle()
    # Values are recorded in Home Assistant through the native API when there is
    # one, and the answer is read: the trend of the value and the doses proposed
    if "api" in CORE.config:
        cg.add_define("USE_API_HOMEASSISTANT_SERVICES")
        cg.add_define("USE_API_HOMEASSISTANT_ACTION_RESPONSES")
        cg.add_define("USE_API_HOMEASSISTANT_ACTION_RESPONSES_JSON")


def _action_schema(extra=None):
    return automation.maybe_simple_id(
        {cv.GenerateID(): cv.use_id(ReefColorimeter), **(extra or {})}
    )


async def _new_action(config, action_id, template_arg, args, fields=()):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    for key, type_, default in fields:
        value = config.get(key, default)
        if value is None:
            continue
        cg.add(getattr(var, f"set_{key}")(await cg.templatable(value, args, type_)))
    return var


@automation.register_action(
    "reef_colorimeter.measure",
    MeasureAction,
    _action_schema({cv.Optional(CONF_TEST, default=""): cv.templatable(cv.string)}),
    synchronous=True,
)
async def measure_to_code(config, action_id, template_arg, args):
    return await _new_action(config, action_id, template_arg, args, [(CONF_TEST, cg.std_string, "")])


@automation.register_action(
    "reef_colorimeter.input",
    InputAction,
    cv.Schema(
        {
            cv.GenerateID(): cv.use_id(ReefColorimeter),
            cv.Required(CONF_INPUT): cv.templatable(cv.one_of(*INPUTS, lower=True)),
        }
    ),
    synchronous=True,
)
async def input_to_code(config, action_id, template_arg, args):
    return await _new_action(config, action_id, template_arg, args, [(CONF_INPUT, cg.std_string, None)])


@automation.register_action(
    "reef_colorimeter.select",
    SelectAction,
    cv.Schema(
        {
            cv.GenerateID(): cv.use_id(ReefColorimeter),
            cv.Required(CONF_TEST): cv.templatable(cv.string),
        }
    ),
    synchronous=True,
)
async def select_to_code(config, action_id, template_arg, args):
    return await _new_action(config, action_id, template_arg, args, [(CONF_TEST, cg.std_string, None)])


@automation.register_action(
    "reef_colorimeter.start_timer",
    StartTimerAction,
    _action_schema(
        {
            cv.Optional(CONF_TEST, default=""): cv.templatable(cv.string),
            # 0: the reaction time of the test
            cv.Optional(CONF_SECONDS, default=0): cv.templatable(cv.int_range(min=0, max=86400)),
        }
    ),
    synchronous=True,
)
async def start_timer_to_code(config, action_id, template_arg, args):
    return await _new_action(
        config,
        action_id,
        template_arg,
        args,
        [(CONF_TEST, cg.std_string, ""), (CONF_SECONDS, cg.uint32, 0)],
    )


@automation.register_action(
    "reef_colorimeter.cancel_timer",
    CancelTimerAction,
    _action_schema({cv.Optional(CONF_TEST, default=""): cv.templatable(cv.string)}),
    synchronous=True,
)
async def cancel_timer_to_code(config, action_id, template_arg, args):
    return await _new_action(config, action_id, template_arg, args, [(CONF_TEST, cg.std_string, "")])


@automation.register_action(
    "reef_colorimeter.choose",
    ChooseAction,
    cv.Schema(
        {
            cv.GenerateID(): cv.use_id(ReefColorimeter),
            cv.Required(CONF_TEST): cv.templatable(cv.string),
        }
    ),
    synchronous=True,
)
async def choose_to_code(config, action_id, template_arg, args):
    return await _new_action(config, action_id, template_arg, args, [(CONF_TEST, cg.std_string, None)])


@automation.register_action(
    "reef_colorimeter.discard", DiscardAction, _action_schema(), synchronous=True
)
@automation.register_action(
    "reef_colorimeter.send_queue", SendQueueAction, _action_schema(), synchronous=True
)
async def simple_action_to_code(config, action_id, template_arg, args):
    return await _new_action(config, action_id, template_arg, args)


@automation.register_action(
    "reef_colorimeter.power_off", PowerOffAction, _action_schema(), synchronous=True
)
async def power_off_to_code(config, action_id, template_arg, args):
    return await _new_action(config, action_id, template_arg, args)


@automation.register_action(
    "reef_colorimeter.answer_dose",
    AnswerDoseAction,
    cv.Schema(
        {
            cv.GenerateID(): cv.use_id(ReefColorimeter),
            # The id of the proposal, as the state of the device gives it
            cv.Required(CONF_ADVICE): cv.templatable(cv.string),
            # true: set the dose on the pump; false: leave it pending
            cv.Required(CONF_APPLY): cv.templatable(cv.boolean),
        }
    ),
    synchronous=True,
)
async def answer_dose_to_code(config, action_id, template_arg, args):
    return await _new_action(
        config,
        action_id,
        template_arg,
        args,
        [(CONF_ADVICE, cg.std_string, None), (CONF_APPLY, cg.bool_, None)],
    )


@automation.register_condition("reef_colorimeter.is_busy", BusyCondition, _action_schema())
async def busy_to_code(config, condition_id, template_arg, args):
    var = cg.new_Pvariable(condition_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    return var
