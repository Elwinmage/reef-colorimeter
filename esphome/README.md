# Firmware (ESPHome)

```
components/reef_colorimeter/   the component: C++, its Python side, the page of the device (index.html)
packages/                      one YAML per board and per option
builds/                        the ready-made images of the releases, and two CI-only configurations
adopt/                         what the ESPHome dashboard includes when it adopts a ready-made image
reef-colorimeter.yaml          the configuration to copy and adapt
fonts/                         font of the small screen
voice/                         spoken sentences for the voice-fr and voice-en packages
```

Installation and use: the [guide](../doc/en/guide.md).

## The component

```yaml
reef_colorimeter:
  id: colorimeter
  camera_id: cam               # an esp32_camera
  light_id: chamber_light      # optional: switched on for the pictures
  sled_id: sled_closed         # optional: binary sensor, on while the sled is closed
  sd_card:                     # optional: memory card (type sdmmc: clk_pin, cmd_pin, data0_pin;
    type: sdmmc                #           type spi: clk_pin, mosi_pin, miso_pin, cs_pin)
    clk_pin: GPIO39
    cmd_pin: GPIO38
    data0_pin: GPIO40
  aquarium: "My reef"          # optional: aquarium of the reeftank integration
  storage_size: 2097152B       # optional: flash kept for calibrations and photos
  username: admin              # optional: password of the page
  password: "..."
  value: {name: Last value}    # sensor
  result: {name: Last result}  # text sensor: "NO3 7.40 ppm (ok)"
  status: {name: Status}       # text sensor: idle, ready, measuring, choose, confirm, ok, warning, error
  timers: {name: Reaction timers}
  queue: {name: Values waiting for Home Assistant}
  on_result:                   # test, label, parameter, value, unit, status
  on_error:                    # message
  on_choose:                   # tests: "NO3 / NO2"
  on_state:                    # state
  on_timer_started:            # test, label, seconds
  on_timer_finished:           # test, label, seconds
  on_timer_reminder:           # test, label, seconds
  on_dose:                     # label, pump, status, current, proposed, unit
  sleep_after: 300s            # optional: idle time before on_sleep runs (0 = never; Settings > Sleep after)
  on_sleep:                    # reason: menu, idle, action - enter deep sleep here (packages/sleep.yaml)
```

With an `on_sleep` automation, the menu of the screen offers *Power off* and
*Settings > Sleep after*, and the device sleeps by itself after `sleep_after`
when nothing is pending (measurement, timer, vial waiting, question, open
menu). The automation is expected to enter deep sleep (`packages/sleep.yaml`
does it, with button A as the wake-up pin).

`on_dose` fires for each dosing pump that answers about a value recorded in
Home Assistant (`status`: `proposal`, `confirmed`, `suspect`), then once more
with what became of a proposal (`applied`, `declined`, `stale`, `failed`).
`label` is the test ("I"), `pump` "ReefDose 4 #1", `current` and `proposed`
the doses in `unit` (mL/d).

Actions: `reef_colorimeter.measure` (`test`: an id, `auto`, or empty for the
selected test), `.input` (`input`: next, previous, ok, timer, back),
`.select` (`test`), `.start_timer` (`test`, `seconds`), `.cancel_timer`
(`test`), `.choose` (`test`), `.discard`, `.send_queue`, `.answer_dose`
(`advice`: the id of a proposed dose, `apply`: true sets it on the pump,
false leaves it pending), `.power_off` (runs `on_sleep`). Condition:
`reef_colorimeter.is_busy`. In lambdas: `id(colorimeter).draw(it, small, big)`
for a display, `can_sleep()`, `idle_seconds()`, `sound_enabled()`,
`state_to_json(root)`.

The component needs ESP-IDF, PSRAM and an `esp32_camera`. It adds a `storage`
partition (SPIFFS) to the partition table: flash a device over USB the first
time, an update over the air cannot change the partitions.

Inside: the colour reading, the timers and the logic of the buttons and of
the screen have no ESPHome code (`color`, `image`, `drift`, `scale`,
`analysis`, `timers`, `ui`, `rc_store`, `rc_catalog`, `rc_archive`, `rc_engine`, `rc_advice`) and are
tested on a computer (`test/host`). `reef_colorimeter.cpp` ties them to
ESPHome: entities, camera frames, worker task, Home Assistant; `rc_web.cpp` is
the page and its JSON API.
