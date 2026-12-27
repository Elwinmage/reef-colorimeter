# Lovelace card

`dist/reef-colorimeter-card.js` (where the Marketplace, formerly HACS, looks for it): reaction timers, measurement, choice between tests
of the same colour and last result of a reef colorimeter, in a Home Assistant
dashboard. One file, no build step. With the reeftank integration and a dosing
pump in assisted dosing, the result comes with its trend and the dose the pump
proposes: *Apply* sets it on the pump, *Not now* leaves it pending.

From the Marketplace (HACS before Home Assistant 2026.11):

[![Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=Elwinmage&repository=reef-colorimeter&category=plugin)

By hand:

1. Copy `dist/reef-colorimeter-card.js` to `config/www/`.
2. Settings > Dashboards > Resources: add `/local/reef-colorimeter-card.js`
   (JavaScript module).
3. Add the card:

```yaml
type: custom:reef-colorimeter-card
```

The card finds the colorimeters of Home Assistant by itself (their
`esphome.<device>_...` actions, and the device registry for the name, the page
and the status sensor). With several it shows a list; the editor of the card, or
these options, keep it on one:

```yaml
device: reef_colorimeter                 # name of the ESPHome device, with underscores
entity: sensor.reef_colorimeter_status   # another status sensor than the one found
url: http://192.168.1.50                 # another address of the page than the one found
title: Colorimeter
```

The card only calls the actions that the firmware registers in Home Assistant
(`esphome.<device>_get_state`, `_measure`, `_timer_start`, `_timer_cancel`,
`_choose`, `_discard`, `_send_waiting`, `_power_off`, `_dose_answer`, `_page_request`,
`_page_read`): it works wherever Home
Assistant does. Card and firmware go together: this card needs the 0.4.0
firmware for the doses.
It is in English or French, after the language of Home Assistant.

The ⏻ button (deep sleep, asked first) is there when the firmware has the
`sleep` or `battery` package.

To work on it without a device: `python3 test/page/test_card.py` runs it in a
browser against the pretend device of `tools/mock_device.py`.
