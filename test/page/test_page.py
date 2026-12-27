#!/usr/bin/env python3
"""Drives the page of the device in a headless browser, against the pretend
device (tools/mock_device.py): station, calibration of the three tests,
reaction timers, a measurement where the colour fits two tests, settings,
the dose a pump proposes from a value (yes, no, and what the pump answers),
debug. Fails on any JavaScript error.

    pip install playwright pillow && playwright install chromium
    python3 test/page/test_page.py [directory for screenshots]
"""

import subprocess
import sys
import time
from pathlib import Path

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parent.parent.parent
PORT = 8765
URL = f"http://127.0.0.1:{PORT}"
shots = Path(sys.argv[1]) if len(sys.argv) > 1 else None

server = subprocess.Popen([sys.executable, str(ROOT / "tools" / "mock_device.py"), str(PORT)], stdout=subprocess.DEVNULL)
errors = []
checks = []


def check(what, ok):
    checks.append((what, bool(ok)))
    print(("ok   " if ok else "FAIL ") + what)


def shot(page, name, full=True):
    if shots:
        shots.mkdir(parents=True, exist_ok=True)
        page.screenshot(path=str(shots / f"{name}.png"), full_page=full)


try:
    time.sleep(1.0)
    with sync_playwright() as p:
        browser = p.chromium.launch()
        pg = browser.new_page(viewport={"width": 430, "height": 900}, locale="en-GB")
        pg.on("pageerror", lambda e: errors.append(str(e)))
        pg.on("console", lambda m: errors.append(m.text) if m.type == "error" else None)
        pg.goto(URL + "/")
        pg.wait_for_timeout(800)
        check("no calibrated test at first", "No calibrated test" in pg.inner_text("#t_list"))

        # Station
        pg.click("[data-tab=station]")
        pg.wait_for_timeout(800)
        pg.click("#s_save")
        pg.wait_for_timeout(800)
        check("station saved, colours of the areas shown", pg.locator("#s_samples tr").count() >= 2)
        shot(pg, "page-station")

        # The saved exposure can be cleared, then set again
        check("the saved exposure is shown", "aec 289" in pg.inner_text("#s_exposure_text"))
        pg.once("dialog", lambda d: d.accept())
        pg.click("#s_clear")
        pg.wait_for_timeout(1000)
        check("exposure cleared", not pg.is_visible("#s_exposure") and "cleared" in pg.inner_text("#s_msg"))
        pg.click("#s_expose")
        pg.wait_for_timeout(1000)
        check("and set again", pg.is_visible("#s_exposure"))
        pg.click("#s_save")
        pg.wait_for_timeout(500)

        # Calibration of the three tests
        for test in ("red-sea-nitrate", "red-sea-nitrite", "colombo-marine-iodine"):
            pg.click("[data-tab=calib]")
            pg.wait_for_timeout(500)
            pg.click(f"button[data-test={test}]")
            pg.wait_for_timeout(500)
            pg.click("#c_card")
            pg.wait_for_timeout(1000)
            pg.click("#c_read")
            pg.wait_for_timeout(1000)
            if test == "red-sea-nitrate":
                shot(pg, "page-calibration")
            pg.click("#c_plate")
            pg.wait_for_timeout(600)
        pg.click("[data-tab=measure]")
        pg.wait_for_timeout(800)
        check("three calibrated tests listed with their timers", pg.locator("#t_list tr").count() == 3)

        # Two reactions in parallel: the timers count down, nothing is ready
        pg.click("button[data-start=colombo-marine-iodine]")
        pg.wait_for_timeout(400)
        pg.click("button[data-start=red-sea-nitrate]")
        pg.wait_for_timeout(1500)
        text = pg.inner_text("#t_list")
        check("both timers are running", text.count(":") >= 2 and "ready" not in text.lower())
        shot(pg, "page-timers")

        # The colour fits nitrate and nitrite, no vial is ready: the page asks
        pg.click("#m_go")
        pg.wait_for_timeout(1200)
        check("the page asks which test it is", pg.is_visible("#m_choose") and pg.locator("#m_choices button").count() == 3)
        shot(pg, "page-choose")
        pg.click("#m_choices button[data-test=red-sea-nitrite]")
        pg.wait_for_timeout(1200)
        check("the chosen test gives the result", pg.is_visible("#m_result") and "NO2" in pg.inner_text("#m_test_name"))
        check("the question is gone", not pg.is_visible("#m_choose"))

        # The nitrate reaction finishes: its vial is ready, and the same colour is now nitrate
        pg.request.post(URL + "/mock/finish?test=red-sea-nitrate")
        pg.wait_for_timeout(3500)
        check("nitrate is shown ready", "ready" in pg.inner_text("#t_list").lower())
        pg.click("#m_go")
        pg.wait_for_timeout(1200)
        check("recognised thanks to its timer", "NO3" in pg.inner_text("#m_test_name") and "timer" in pg.inner_text("#m_test_name"))
        check("its timer is over, iodine still runs", pg.locator("#t_list button[data-cancel]").count() == 1)
        check("history has two results", pg.locator("#m_history tr").count() == 3)
        shot(pg, "page-measure")

        # Settings: an own reaction time for nitrite, then back to the catalog
        pg.click("[data-tab=settings]")
        pg.wait_for_timeout(800)
        pg.fill("[data-waitfor=red-sea-nitrite]", "300")
        pg.fill("#aquarium", "Reef 300")
        pg.fill("#stability_s", "30")
        pg.select_option("#auto_measure", "2")
        # Nitrite out of the list of the device; no deep sleep wired: no sleep setting
        check("no sleep setting without deep sleep", not pg.is_visible("#sleep_row"))
        pg.uncheck("[data-shown=red-sea-nitrite]")
        pg.click("#cfg_save")
        pg.wait_for_timeout(900)
        check("settings saved", "Saved" in pg.inner_text("#cfg_msg") or "saved" in pg.inner_text("#cfg_msg").lower())
        check("own reaction time kept", pg.input_value("[data-waitfor=red-sea-nitrite]") == "300")
        check("checks kept", pg.input_value("#stability_s") == "30" and pg.input_value("#auto_measure") == "2")
        check("nitrite left out of the device", not pg.is_checked("[data-shown=red-sea-nitrite]")
              and pg.is_checked("[data-shown=red-sea-nitrate]"))
        pg.click("[data-input=next]")
        pg.wait_for_timeout(600)
        check("the buttons of the page move the selection", "NO" in pg.inner_text("#scr") or "I" in pg.inner_text("#scr"))
        shot(pg, "page-settings")

        # Without Home Assistant, a value that should be sent waits
        pg.click("[data-tab=measure]")
        pg.wait_for_timeout(600)
        pg.select_option("#m_test", "colombo-marine-iodine")
        pg.click("#m_go")
        pg.wait_for_timeout(1500)
        check("value kept for Home Assistant", "waiting" in pg.inner_text("#m_sent").lower() and pg.is_visible("#q_row"))
        check("nothing said about a dose without Home Assistant", not pg.is_visible("#m_advice"))

        # Home Assistant is back: the next value comes with its trend and the dose a pump proposes
        yes, no = "#m_advice button[data-apply='1']", "#m_advice button[data-apply='']"
        pg.request.post(URL + "/mock/set", data={"ha": True})
        pg.click("#m_go")
        pg.wait_for_timeout(2500)
        text = pg.inner_text("#m_advice")
        check("the trend against the value before", pg.is_visible("#m_advice") and "▼" in text and "falling" in text and "ppb" in text)
        check("the pump, its dose and the one proposed", "ReefDose 4" in text and "#1" in text and "2.1" in text and "2.5" in text)
        check("yes or no is asked", pg.locator(yes).count() == 1 and pg.locator(no).count() == 1)
        shot(pg, "page-dose")
        # No: nothing is changed, and the proposal can still be accepted
        pg.click(no)
        pg.wait_for_timeout(900)
        check("no: left pending", "pending" in pg.inner_text("#m_advice") and pg.locator(no).count() == 0 and pg.locator(yes).count() == 1)
        pg.click(yes)
        pg.wait_for_timeout(3200)
        check("yes after all: applied on the pump", "applied on the pump" in pg.inner_text("#m_advice") and pg.locator(yes).count() == 0)
        shot(pg, "page-dose-applied")

        # A newer test meanwhile: the proposal shown is refused, nothing is applied
        pg.request.post(URL + "/mock/set", data={"apply_outcome": "stale"})
        pg.click("#m_go")
        pg.wait_for_timeout(2500)
        check("the next proposal starts from the dose just applied", "2.5" in pg.inner_text("#m_advice") and "3" in pg.inner_text("#m_advice .doses"))
        pg.click(yes)
        pg.wait_for_timeout(3200)
        check("outdated proposal: said, not applied", "outdated" in pg.inner_text("#m_advice") and pg.locator(yes).count() == 0)

        # The pump does not answer: said, and it can be tried again
        pg.request.post(URL + "/mock/set", data={"apply_outcome": "failed"})
        pg.click("#m_go")
        pg.wait_for_timeout(2500)
        pg.click(yes)
        pg.wait_for_timeout(3200)
        text = pg.inner_text("#m_advice")
        check("failure said with its reason, retry offered", "not applied" in text and "offline" in text and pg.locator(yes).count() == 1)
        pg.request.post(URL + "/mock/set", data={"apply_outcome": "applied"})
        pg.click(yes)
        pg.wait_for_timeout(3200)
        check("second try applied", "applied on the pump" in pg.inner_text("#m_advice"))

        # A value that does not fit the history: test again, nothing to apply
        pg.request.post(URL + "/mock/set", data={"dose_status": "suspect"})
        pg.click("#m_go")
        pg.wait_for_timeout(2500)
        text = pg.inner_text("#m_advice")
        check("suspect value: test again, no dose to accept", "test again" in text and pg.locator(yes).count() == 0 and pg.locator(no).count() == 0)
        # On target: the current dose is confirmed
        pg.request.post(URL + "/mock/set", data={"dose_status": "confirmed"})
        pg.click("#m_go")
        pg.wait_for_timeout(2500)
        check("dose confirmed, nothing to accept", "confirmed" in pg.inner_text("#m_advice") and pg.locator(yes).count() == 0)
        pg.request.post(URL + "/mock/set", data={"dose_status": ""})

        # A chemistry no pump doses: the trend alone
        pg.select_option("#m_test", "red-sea-nitrite")
        pg.click("#m_go")
        pg.wait_for_timeout(2500)
        text = pg.inner_text("#m_advice")
        check("no pump on this chemistry: the trend alone", "falling" in text and "ReefDose" not in text and pg.locator(yes).count() == 0)

        pg.click("[data-tab=debug]")
        pg.wait_for_timeout(600)
        pg.click("#d_list button")
        pg.wait_for_timeout(600)
        check("debug trace opens", "chosen_by" in pg.inner_text("#d_json"))

        # Memory card: the last measurements of each test and its calibrations
        check("the card is shown with its free space", "MB" in pg.inner_text("#a_state"))
        pg.select_option("#a_test", "red-sea-nitrate")
        pg.wait_for_timeout(600)
        check("measurements and calibrations kept for nitrate", pg.locator("#a_list tr").count() == 1 and pg.locator("#a_cals tr").count() == 1)
        pg.click("#a_list button")
        pg.wait_for_timeout(600)
        check("an archived measurement opens", "archive_seq" in pg.inner_text("#d_json") and "red-sea-nitrate #1" in pg.inner_text("#d_title"))
        shot(pg, "page-card")
        browser.close()
finally:
    server.terminate()

check("no JavaScript error", not errors)
for e in errors:
    print("   ", e)
sys.exit(0 if all(ok for _, ok in checks) else 1)
