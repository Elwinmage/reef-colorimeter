#!/usr/bin/env python3
"""Drives the Lovelace card in a headless browser. Home Assistant is replaced
by a stand-in (card_harness.html) that passes the actions of the card to the
pretend device (tools/mock_device.py).

    python3 test/page/test_card.py [directory for screenshots]
"""

import functools
import http.server
import subprocess
import sys
import threading
import time
from pathlib import Path

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parent.parent.parent
DEVICE_PORT, PAGE_PORT = 8766, 8767
DEVICE = f"http://127.0.0.1:{DEVICE_PORT}"
shots = Path(sys.argv[1]) if len(sys.argv) > 1 else None

device = subprocess.Popen([sys.executable, str(ROOT / "tools" / "mock_device.py"), str(DEVICE_PORT)], stdout=subprocess.DEVNULL)
handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=str(ROOT))
handler.log_message = lambda *a: None
files = http.server.ThreadingHTTPServer(("127.0.0.1", PAGE_PORT), handler)
threading.Thread(target=files.serve_forever, daemon=True).start()

errors, checks = [], []


def check(what, ok):
    checks.append(bool(ok))
    print(("ok   " if ok else "FAIL ") + what)


try:
    time.sleep(1.0)
    with sync_playwright() as p:
        browser = p.chromium.launch()
        ctx = browser.new_context(viewport={"width": 460, "height": 640})
        pg = ctx.new_page()
        pg.on("pageerror", lambda e: errors.append(str(e)))
        pg.on("console", lambda m: errors.append(m.text) if m.type == "error" else None)

        def post(path, body=None):
            return ctx.request.post(DEVICE + path, data=body or {})

        url = f"http://127.0.0.1:{PAGE_PORT}/test/page/card_harness.html?device={DEVICE}"
        pg.goto(url)
        pg.wait_for_timeout(1200)
        card = pg.locator("reef-colorimeter-card")
        check("without calibrated test the card sends to the page of the device", "No calibrated test yet" in card.locator("ha-card").inner_text())

        check("no power off without deep sleep", card.locator("#power").count() == 0)
        post("/mock/set", {"can_power_off": True})

        # Three tests calibrated on the device
        for test in ("red-sea-nitrate", "red-sea-nitrite", "colombo-marine-iodine"):
            post(f"/api/calibration/card?test={test}")
            post(f"/api/calibration/swatches?test={test}", {"swatches": [{"value": 0, "areas": [{"x": 300, "y": 200, "w": 20, "h": 20}]}]})
            post(f"/api/calibration/plate?test={test}")
        pg.wait_for_timeout(3500)
        check("three tests with their timers", card.locator("table.timers tr").count() == 3)

        # Iodine then nitrate are prepared: two countdowns
        card.locator("[data-start=colombo-marine-iodine]").click()
        pg.wait_for_timeout(1500)
        card.locator("[data-start=red-sea-nitrate]").click()
        pg.wait_for_timeout(2500)
        check("two countdowns", card.locator("[data-left]").count() == 2)
        first = card.locator("[data-left=red-sea-nitrate]").inner_text()
        pg.wait_for_timeout(2200)
        check("the countdown moves", card.locator("[data-left=red-sea-nitrate]").inner_text() != first)

        # Nitrate is ready first
        post("/mock/finish?test=red-sea-nitrate")
        pg.wait_for_timeout(3500)
        check("nitrate is ready, with its own measure button", card.locator("tr.ready [data-measure=red-sea-nitrate]").count() == 1)
        if shots:
            shots.mkdir(parents=True, exist_ok=True)
            card.screenshot(path=str(shots / "card-timers.png"))
        card.locator("#go").click()
        pg.wait_for_timeout(2500)
        text = card.locator("ha-card").inner_text()
        check("automatic measurement: nitrate, thanks to its timer", "NO3" in text and "timer" in text)
        check("the nitrate timer is over, iodine still counts", card.locator("[data-left]").count() == 1)

        # Same colour without any vial ready: the card asks
        card.locator("#go").click()
        pg.wait_for_timeout(2500)
        check("the card asks which test", card.locator("[data-choose]").count() == 2)
        if shots:
            card.screenshot(path=str(shots / "card-choose.png"))
        card.locator("[data-choose=red-sea-nitrite]").click()
        pg.wait_for_timeout(2500)
        check("the choice gives the result", "NO2" in card.locator("ha-card").inner_text() and card.locator("[data-choose]").count() == 0)
        calls = pg.evaluate("window.calls.map(c => c[1])")
        check("only actions of the device were called", all(c.startswith("reef_colorimeter_") for c in calls) and "reef_colorimeter_choose" in calls)

        # Home Assistant connected, the aquarium set: the value comes back with
        # what the dosing pump makes of it
        post("/api/config", {"aquarium": "Reef 300"})
        post("/mock/set", {"ha": True})
        card.locator("#test").select_option("colombo-marine-iodine")
        card.locator("#go").click()
        pg.wait_for_timeout(2500)
        text = card.locator("ha-card").inner_text()
        check("first iodine value: the current dose is confirmed", "ReefDose 4" in text and "confirmed" in text and card.locator("[data-dose]").count() == 0)
        card.locator("#go").click()
        pg.wait_for_timeout(2500)
        text = card.locator("ha-card").inner_text()
        check("lower iodine: trend and proposed dose", "▼" in text and "falling" in text and "2.1" in text and "2.5" in text)
        check("yes or no is asked", card.locator("[data-dose][data-apply='1']").count() == 1 and card.locator("[data-dose][data-apply='']").count() == 1)
        if shots:
            card.screenshot(path=str(shots / "card-dose.png"))
        card.locator("[data-dose][data-apply='']").click()
        pg.wait_for_timeout(1800)
        text = card.locator("ha-card").inner_text()
        check("no: left pending, can still be applied", "Left pending" in text and card.locator("[data-dose][data-apply='1']").count() == 1)
        card.locator("[data-dose][data-apply='1']").click()
        pg.wait_for_timeout(3500)
        check("yes: applied on the pump", "Dose applied on the pump" in card.locator("ha-card").inner_text() and card.locator("[data-dose]").count() == 0)
        answers = pg.evaluate("window.calls.filter(c => c[1] === 'reef_colorimeter_dose_answer').map(c => c[2])")
        check("the answers went through the action of the device", [a["apply"] for a in answers] == [False, True]
              and all(a["advice"].startswith("redsea:") for a in answers))
        if shots:
            card.screenshot(path=str(shots / "card-dose-applied.png"))

        # A value waiting for Home Assistant, in French
        post("/mock/set", {"queue": 2, "ha": True})
        pg.goto(url + "&lang=fr")
        pg.wait_for_timeout(1500)
        card = pg.locator("reef-colorimeter-card")
        check("French, waiting values and their button", "en attente" in card.locator("ha-card").inner_text() and card.locator("#send").count() == 1)
        if shots:
            card.screenshot(path=str(shots / "card-result-fr.png"))

        # Power off: asked first, then the card says how to wake the device up
        answers = []
        pg.on("dialog", lambda d: (answers.append(d.message), d.accept() if len(answers) > 1 else d.dismiss()))
        card.locator("#power").click()
        pg.wait_for_timeout(300)
        check("power off refused: nothing sent", pg.evaluate("!window.asleep") and card.locator("#power").count() == 1)
        card.locator("#power").click()
        pg.wait_for_timeout(500)
        check("power off confirmed: the card says it is asleep", pg.evaluate("window.calls.at(-1)[1]") == "reef_colorimeter_power_off"
              and "en veille" in card.locator("ha-card").inner_text() and card.locator("button").count() == 0)
        pg.wait_for_timeout(9500)
        check("still asleep later", "est en veille" in card.locator("ha-card").inner_text())
        pg.evaluate("window.asleep = false")
        pg.wait_for_timeout(3500)
        check("awake: the card is back", card.locator("#go").count() == 1)
        pg.evaluate("window.asleep = true")
        pg.wait_for_timeout(10500)
        check("asleep by itself: no button on an old state", "ne répond pas" in card.locator("ha-card").inner_text() and card.locator("button").count() == 0)

        # The card finds the colorimeters by itself
        def text_of():
            return pg.locator("reef-colorimeter-card").locator("ha-card").inner_text()

        pg.goto(url + "&found=0")
        pg.wait_for_timeout(800)
        check("no colorimeter in Home Assistant: the card says so", "No colorimeter found" in text_of())
        pg.goto(url + "&found=1")
        pg.wait_for_timeout(1200)
        card = pg.locator("reef-colorimeter-card")
        check("one colorimeter: used without any option, no list", card.locator("#go").count() == 1 and card.locator("#device").count() == 0)
        check("its page and its status entity are found", card.locator(".head a").get_attribute("href") == "http://reef_colorimeter.local:80"
              and pg.evaluate("card._entity") == "sensor.reef_colorimeter_status")
        # Station and calibration, in a window of the card
        post("/mock/set", {"station_ok": False})
        pg.wait_for_timeout(3500)
        check("no station: the card offers to set it up", "Set up the station" in text_of() and card.locator("button[data-page=station]").count() == 2)
        card.locator(".row [data-page=station]").click()
        frame = pg.frame_locator("dialog.reef-colorimeter-page iframe")
        frame.locator("#s_snap").wait_for()
        check("only the station and the calibration are shown", frame.locator("#tabs button:visible").count() == 2 and frame.locator("header").is_hidden())
        frame.locator("#s_snap").click()
        frame.locator("#s_canvas").evaluate("c => new Promise(ok => { const i = setInterval(() => { if (c.width === 800) { clearInterval(i); ok(); } }, 100); setTimeout(ok, 25000); })")
        check("the photo came through Home Assistant, whole", frame.locator("#s_canvas").evaluate("c => c.width") == 800)
        reads = pg.evaluate("asked.filter(a => a.endsWith('page_read')).length")
        check("by pieces", reads > 6)
        check("lost answers are asked again", pg.evaluate("window.dropped") >= 1)
        if shots:
            pg.screenshot(path=str(shots / "card-station.png"))
        frame.locator("#s_expose").click()
        pg.wait_for_timeout(8000)
        frame.locator("#s_save").click()
        pg.wait_for_timeout(8000)
        states = pg.evaluate("asked.filter(a => a.endsWith('get_state')).length")
        pg.wait_for_timeout(3300)
        check("the card leaves the device alone meanwhile", pg.evaluate("asked.filter(a => a.endsWith('get_state')).length") == states)
        frame.locator("[data-tab=calib]").click()
        frame.locator("#c_tests tr").nth(2).wait_for()
        check("the calibration screen lists the tests", frame.locator("#c_tests tr").count() >= 3)
        pg.locator("dialog.reef-colorimeter-page .bar button").click()
        pg.wait_for_timeout(1000)
        check("closed: the station is there", pg.locator("dialog").count() == 0 and "Set up the station" not in text_of())
        pg.set_viewport_size({"width": 380, "height": 700})
        card.locator("[data-page=calib]").first.click()
        frame.locator("#c_tests tr").first.wait_for()
        pg.wait_for_timeout(1000)
        if shots:
            pg.screenshot(path=str(shots / "card-calib-phone.png"))
        pg.keyboard.press("Escape")
        pg.goto(url + "&found=1&old=1")
        pg.wait_for_timeout(1200)
        check("older firmware: no window offered", card.locator("[data-page]").count() == 0 and card.locator(".head a").count() == 1)

        # The status entity tells that the device sleeps: nothing is asked meanwhile
        def status(value):
            pg.evaluate("""(v) => {
                window.hass = { ...window.hass, states: { "sensor.reef_colorimeter_status": { state: v } } };
                card.hass = window.hass;
            }""", value)
            pg.wait_for_timeout(700)

        pg.goto(url + "&found=1")
        pg.wait_for_timeout(1000)
        status("idle")
        for value, words in (("sleeping", "asleep"), ("unavailable", "the device does no")):
            status(value)
            asked = pg.evaluate("asked.length")
            pg.wait_for_timeout(6500)
            check(f"{value}: said at once, the device is left alone", words in text_of().lower()
                  and card.locator("button").count() == 0 and pg.evaluate("asked.length") == asked)
            status("idle")
            check(f"back from {value}: at once", card.locator("#go").count() == 1)

        check("no level while the cell is not measured", card.locator(".battery").count() == 0)
        for state, text, icon, low in (({"battery": 78}, "78 %", "mdi:battery-80", 0), ({"battery": 9}, "9 %", "mdi:battery-10", 1),
                                       ({"usb": True}, "", "mdi:power-plug", 0)):
            post("/mock/set", state)
            pg.evaluate("card._refresh()")
            pg.wait_for_timeout(900)
            check(f"level of the cell: {state}", card.locator(".battery").inner_text().strip() == text
                  and card.locator(".battery ha-icon").get_attribute("icon") == icon and card.locator(".battery.low").count() == low)
        post("/mock/set", {"battery": None, "usb": False})

        pg.goto(url + "&found=2")
        pg.wait_for_timeout(1200)
        check("two colorimeters: a list with their names", card.locator("#device option").all_inner_texts() == ["Second one", "Colorimètre du salon"])
        card.locator("#device").select_option("reef_colorimeter")
        pg.wait_for_timeout(800)
        check("the picked one is asked", pg.evaluate("asked.at(-1)") == "reef_colorimeter_get_state" and pg.evaluate("card._url") == "http://reef_colorimeter.local:80")
        if shots:
            card.screenshot(path=str(shots / "card-devices.png"))

        # Form of the dashboard editor
        pg.evaluate("""() => {
            const ed = document.createElement("reef-colorimeter-card-editor");
            ed.setConfig({ type: "custom:reef-colorimeter-card", url: "http://old" });
            ed.hass = hass;
            ed.addEventListener("config-changed", (e) => (window.edited = e.detail.config));
            document.getElementById("slot").replaceChildren(ed);
        }""")
        ed = pg.locator("reef-colorimeter-card-editor")
        check("the editor lists them after the automatic choice", ed.locator("#device option").count() == 3)
        ed.locator("#device").select_option("colo_ab12cd")
        check("the editor stores the device", pg.evaluate("edited") == {"type": "custom:reef-colorimeter-card", "device": "colo_ab12cd"})
        ed.locator("#title").fill("Nano")
        check("and the title", pg.evaluate("edited.title") == "Nano" and pg.evaluate("edited.device") == "colo_ab12cd")
        browser.close()
finally:
    device.terminate()
    files.shutdown()

check("no JavaScript error", not errors)
for e in errors:
    print("   ", e)
sys.exit(0 if all(checks) else 1)
