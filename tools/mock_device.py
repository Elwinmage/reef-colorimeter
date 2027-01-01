#!/usr/bin/env python3
"""A pretend reef colorimeter: the page of the device and its API, without
the device.

    python3 tools/mock_device.py [port]        then open http://127.0.0.1:8765/

For working on the page (esphome/components/reef_colorimeter/index.html) and
on the Lovelace card, and for the browser tests (test/page). Pictures are
drawn, values are made up; the answers have the shape of the real ones
(rc_web.cpp). Nitrate and nitrite are given the same colours on purpose, so
that the automatic recognition has to ask.

With Home Assistant "connected" (POST /mock/set {"ha": true}) and an aquarium
set, a value comes back with its trend and the dose of the pretend dosing
pumps (DOSERS below): the page and the card ask yes or no, as with the real
reeftank integration.
"""

import io
import json
import math
import re
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
COMPONENT = ROOT / "esphome" / "components" / "reef_colorimeter"
W, H = 800, 600
CARD = (100, 50, 600, 500)  # where a calibration card sits in the picture

_snapshot = (COMPONENT / "rc_builtin_catalog.h").read_text()
CATALOG = json.loads(re.search(r'R"json\((.*)\)json"', _snapshot, re.S).group(1))


def chart_colour(test, t):
    a, b = ((250, 240, 200), (215, 110, 30)) if "iodine" in test else ((250, 232, 240), (150, 40, 110))
    return tuple(round(a[i] + (b[i] - a[i]) * t) for i in range(3))


def plate(vial=None):
    im = Image.new("RGB", (W, H), (226, 224, 218))
    d = ImageDraw.Draw(im)
    d.rectangle([60, 60, 120, 100], fill=(128, 128, 128))
    d.rectangle([680, 500, 740, 540], fill=(190, 190, 190))
    d.ellipse([W / 2 - 90, H / 2 - 90, W / 2 + 90, H / 2 + 90], outline=(150, 150, 150), width=3, fill=vial or (232, 230, 225))
    return im


def card(test):
    im = Image.new("RGB", (W, H), (226, 224, 218))
    d = ImageDraw.Draw(im)
    x0, y0, cw, ch = CARD
    d.rectangle([x0, y0, x0 + cw, y0 + ch], fill=(250, 250, 250), outline=(120, 120, 120))
    swatches = CATALOG[test]["tests"][0]["chart"]["swatches"]
    for i, s in enumerate(swatches):
        for a in s["areas"]:
            x, y = x0 + (a["x"] - a["w"] / 2) * cw, y0 + (a["y"] - a["h"] / 2) * ch
            d.rectangle([x, y, x + a["w"] * cw, y + a["h"] * ch], fill=chart_colour(test, i / (len(swatches) - 1)))
    return im


def jpeg(im):
    b = io.BytesIO()
    im.save(b, "JPEG", quality=90)
    return b.getvalue()


def lin(c):
    c /= 255
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def sample(im, r):
    if r.get("type") == "circle":
        k = r["r"] * r.get("inner", 0.6) * 0.7
        r = {"x": r["cx"] - k, "y": r["cy"] - k, "w": 2 * k, "h": 2 * k}
    x0, y0 = int(r["x"]), int(r["y"])
    px = list(im.crop((x0, y0, max(int(r["x"] + r["w"]), x0 + 1), max(int(r["y"] + r["h"]), y0 + 1))).getdata())
    m = [sum(p[i] for p in px) / len(px) for i in range(3)]
    lum = [0.2126 * p[0] + 0.7152 * p[1] + 0.0722 * p[2] for p in px]
    mean = sum(lum) / len(lum)
    sd = math.sqrt(sum((v - mean) ** 2 for v in lum) / len(lum))
    return {"type": "rect", **r, "ok": True, "rgb": [lin(c) for c in m], "spread": sd / max(mean, 1), "count": len(px),
            "rejected": 0, "colour": {"hex": "#%02x%02x%02x" % tuple(int(c) for c in m), "lab": [0, 0, 0]}}


S = {
    "last": plate(),
    "station": {"frame_w": W, "frame_h": H, "exposure": {"aec": 289, "gain": 0, "set": True},
                "vial": {"cx": W / 2, "cy": H / 2, "r": 90, "inner": 0.6}, "white": {"x": 150, "y": 60, "w": 120, "h": 80},
                "patches": [{"name": "A", "roi": {"x": 65, "y": 65, "w": 50, "h": 30}}], "updated": 0},
    "cal": {}, "results": [], "debug": [], "timers": {}, "candidates": [], "pending": None, "queue": 0, "can_power_off": False, "station_ok": True, "battery": None, "usb": False,
    "selected": "auto", "result": None, "ha": False, "light": False,
    "settings": {"aquarium": "", "auto_send": True, "send_warnings": False, "frames": 3, "swap_rb": False,
                 "light_level": 1.0, "warmup_ms": 3000, "hold_s": 60, "identify_margin": 2.0,
                 "thresholds": {"residual_warn": 4, "residual_max": 10, "drift_warn": 3, "drift_max": 10, "fit_max": 3,
                                "spread_warn": 0.08},
                 "reminder_s": 60, "reminder_count": 5, "sound": True, "wait_s": {},
                 "catalog_manifest_url": "https://github.com/Elwinmage/reeftech-catalog/releases/download/water_tests-latest/manifest.json",
                 "catalog_download_base": "https://github.com/Elwinmage/reeftech-catalog/releases/download/",
                 "catalog_interval_h": 24, "debug_keep": 10, "archive_keep": 20, "stability_s": 0, "stability_de": 1.5,
                 "empty_de": 3.0, "auto_measure": 1, "hidden_tests": [], "sleep_after_s": -1},
    "archive": {}, "cal_archive": {},
    # What the pretend Home Assistant answers about a value
    "advice": [], "asking": False, "ha_note": "",
    # How the next "apply" ends (applied, stale, failed) and what the pumps make of a value
    # ("" follows the trend: lower value, higher dose; "suspect"; "confirmed")
    "apply_outcome": "applied", "dose_status": "",
}

# The dosing pumps of the pretend Home Assistant, by parameter: current dose in mL a day
DOSERS = {
    "i": {"source": "redsea", "device": "ReefDose 4", "head": 1, "name": "Iodine (Trace-Colors A)", "current": 2.1},
    "no3": {"source": "aquamedic", "device": "Reefdoser EVO 5", "head": 2, "name": None, "current": 20.0},
}


def test_def(k):
    v = CATALOG[k]
    t = v["tests"][0]
    c = t["chart"]
    return {"id": k, "brand": v["brand"], "name": v["name"], "label": t["parameter"].upper(), "parameter": t["parameter"],
            "unit": t["unit"], "view": c["view"], "verified": v.get("verified", False),
            "reaction_s": t.get("reaction_time_s", 0), "range": t["range"], "card": c["card"], "swatches": c["swatches"]}


def wait_s(k):
    return S["settings"]["wait_s"].get(k) or test_def(k)["reaction_s"]


def tests():
    out = []
    for k in CATALOG:
        e = test_def(k)
        e["wait_s"] = wait_s(k)
        if k in S["cal"]:
            cal = S["cal"][k]
            e["calibration"] = {"complete": cal["complete"], "created": cal["created"], "min_step": cal["min_step"],
                                "scale_source": "card", "vial_points": len(cal["vial_points"])}
        out.append(e)
    return out


def calibrated(k):
    return k in S["cal"] and S["cal"][k]["complete"]


def timers():
    now = time.time()
    out = []
    for k, t in S["timers"].items():
        left = max(0, round(t["end"] - now))
        out.append({"test": k, "label": test_def(k)["label"], "duration_s": t["duration"], "remaining_s": left, "ready": left == 0})
    return out


def previous_of(parameter):
    """The last usable value kept for a parameter, as the device remembers it."""
    for r in S["results"]:
        if r["parameter"] == parameter and r["status"] in ("ok", "warning"):
            return r
    return None


def trend_of(value, before, source):
    delta = round(value - before["value"], 3)
    return {"previous": before["value"], "previous_time": before["time"], "delta": delta,
            "direction": "up" if delta > 0 else ("down" if delta < 0 else "stable"), "source": source}


def ask_home_assistant(parameter, value, before):
    """The answer of reeftank.water_test: the doses the pumps propose."""
    S["advice"], S["ha_note"] = [], ""
    doser = DOSERS.get(parameter)
    if doser is None:
        return
    status = S["dose_status"] or ("confirmed" if before is None or before["value"] == value else "proposal")
    current = doser["current"]
    # A lower value: more is dosed, at most 20 % more; a higher one: less
    proposed = current if status != "proposal" else round(current * (1.19 if value < before["value"] else 0.9), 1)
    ident = f'{doser["source"]}:mock:{doser["head"]}:{current:.3f}-{proposed:.3f}'
    S["advice"] = [{"id": ident if status != "suspect" else f'{doser["source"]}:mock:{doser["head"]}:-',
                    "source": doser["source"], "device": doser["device"], "head": doser["head"], "name": doser["name"] or "",
                    "unit": "mL/d", "status": status, "current": current,
                    "proposed": None if status == "suspect" else proposed,
                    "limited": status == "proposal" and value < before["value"], "outcome": ""}]


def settle_advice():
    """A dose being applied gets its answer a moment later."""
    for a in S["advice"]:
        if a["outcome"] == "applying" and time.time() >= a.get("due", 0):
            a["outcome"] = S["apply_outcome"]
            if a["outcome"] == "applied":
                DOSERS[S["result"]["parameter"]]["current"] = a["proposed"]
            elif a["outcome"] == "failed":
                a["message"] = "the pump is offline"


def answer_advice(ident, apply):
    for a in S["advice"]:
        if a["id"] != ident:
            continue
        if not apply:
            if a["status"] == "proposal" and not a["outcome"]:
                a["outcome"] = "declined"
        elif a["status"] == "proposal" and a["outcome"] in ("", "declined", "failed"):
            a["outcome"], a["due"] = "applying", time.time() + 1.0
            a.pop("message", None)
        return True
    return False


def state():
    settle_advice()
    ts = timers()
    ready = [t for t in ts if t["ready"]]
    running = sorted((t for t in ts if not t["ready"]), key=lambda t: t["remaining_s"])
    footer = ("READY " + ready[0]["label"]) if ready else (
        f'{running[0]["label"]} {running[0]["remaining_s"] // 60}:{running[0]["remaining_s"] % 60:02d}' if running else "")
    name = "choose" if S["candidates"] else ("ready" if ready else "idle")
    sel = S["selected"]
    return {
        "state": name, "revision": int(time.time()), "version": "mock", "selected": sel, "busy": False,
        "station": S["station_ok"], "ha": S["ha"], "can_power_off": S["can_power_off"],
        **({"usb": S["usb"], **({} if S["usb"] else {"battery": S["battery"]})} if S["battery"] is not None else {}),
        "aquarium": S["settings"]["aquarium"], "queue": S["queue"], "clock": int(time.time()),
        "tests": [{"id": k, "label": test_def(k)["label"], "name": f'{CATALOG[k]["brand"]} {CATALOG[k]["name"]}',
                   "unit": test_def(k)["unit"], "wait_s": wait_s(k), "calibrated": calibrated(k)} for k in CATALOG],
        "timers": ts, "candidates": S["candidates"],
        **({"result": {**S["result"], "asking": S["asking"], **({"ha_note": S["ha_note"]} if S["ha_note"] else {})}}
           if S["result"] else {}),
        "advice": [{k: v for k, v in a.items() if k != "due"} for a in S["advice"]],
        "screen": {"header": "WHICH TEST?" if S["candidates"] else "TEST", "big": "AUTO" if sel == "auto" else test_def(sel)["label"],
                   "line": "by colour" if sel == "auto" else CATALOG[sel]["name"], "footer": footer, "alert": bool(ready)},
    }


def result(k, how):
    d = test_def(k)
    sw = d["swatches"]
    value = round((sw[1]["value"] + sw[2]["value"]) / 2, 3)
    wanted = S["settings"]["auto_send"] and bool(S["settings"]["aquarium"])
    queued, sent = wanted and not S["ha"], wanted and S["ha"]
    # Each new value of a parameter is a little lower than the one before
    before = previous_of(d["parameter"])
    if before is not None:
        value = round(before["value"] - (sw[2]["value"] - sw[1]["value"]) / 4, 3)
    r = {"time": int(time.time()), "time_valid": True, "mode": "fixed" if how == "fixed" else "auto", "chosen_by": how,
         "test": k, "brand": d["brand"], "name": d["name"], "label": d["label"], "parameter": d["parameter"], "unit": d["unit"],
         "value": value, "status": "ok", "reasons": [], "scale_source": "card",
         "reading": {"residual": 0.8, "segment": 1, "t": 0.5, "value_per_de": 0.2, "nearest_value": sw[1]["value"],
                     "nearest_de": 3.1, "below_range": False, "above_range": False, "ambiguous": False, "min_step": 6.2},
         "vial": {"seen": {"hex": "#e0a6c4"}, "corrected": {"hex": "#e1a8c5"}, "spread": 0.012, "pixels": 9000, "clipped": 0, "read": 9000},
         "drift": {"patches": 1, "mean_before": 0.6, "max_before": 0.6, "mean_after": 0.1, "max_after": 0.1, "model": "gains",
                   "detail": [{"name": "A", "now": "#808080", "ref": "#7f7f7f", "de": 0.6}]},
         "candidates": [{"test": c, "value": 1, "residual": 0.8, "status": "ok", "possible": True} for c in S["cal"] if calibrated(c)],
         "exposure": {"aec": 289, "gain": 0}, "frames": 3,
         "sent": ({"done": True, "queued": False} if sent else
                  {"done": False, "queued": queued, "why": "Home Assistant not connected: kept for later" if queued else "no aquarium set"})}
    if before is not None:
        r["previous"] = {"value": before["value"], "time": before["time"]}
    S["queue"] += queued
    S["timers"].pop(k, None)
    S["candidates"], S["pending"] = [], None
    S["result"] = {k2: r[k2] for k2 in ("test", "label", "name", "parameter", "value", "unit", "status", "chosen_by", "time")}
    S["result"].update(age_s=0, sent=bool(sent), queued=bool(queued))
    # The trend: from the values kept here, from Home Assistant's history once it answered
    if before is not None:
        S["result"]["trend"] = trend_of(value, before, "ha" if sent else "device")
    S["advice"], S["ha_note"] = [], ""
    if sent:
        ask_home_assistant(d["parameter"], value, before)
    S["results"].insert(0, {**{k2: r[k2] for k2 in ("time", "test", "name", "label", "parameter", "unit", "value", "status")},
                            "sent": bool(sent), "queued": bool(queued)})
    r["debug_seq"] = len(S["debug"]) + 1
    S["debug"].append(r)
    kept = S["archive"].setdefault(k, [])
    r["archive_seq"] = (kept[0]["archive_seq"] + 1) if kept else 1
    kept.insert(0, dict(r))
    del kept[S["settings"]["archive_keep"]:]
    S["last"] = plate((224, 166, 196))
    return r


def measure(test):
    if test and test != "auto":
        if not calibrated(test):
            return 409, {"error": f"test {test} is not calibrated"}
        return 200, result(test, "fixed")
    done = [k for k in S["cal"] if calibrated(k)]
    if not done:
        return 409, {"error": "no calibrated test"}
    pink = [k for k in done if "iodine" not in k]
    if len(pink) < 2:
        return 200, result(done[0], "colour")
    ready = [t["test"] for t in timers() if t["ready"] and t["test"] in pink]
    if len(ready) == 1:
        return 200, result(ready[0], "timer")
    S["candidates"] = [{"test": k, "label": test_def(k)["label"], "value": 1.0, "unit": test_def(k)["unit"]} for k in pink]
    S["pending"] = pink
    return 200, {"choose": True, "time": int(time.time()),
                 "candidates": [{"test": k, "name": CATALOG[k]["name"], "value": 1, "residual": 0.8, "status": "ok", "possible": k in pink} for k in done]}


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def send(self, code, obj=None, raw=None, ctype="application/json"):
        data = raw if raw is not None else json.dumps({} if obj is None else obj).encode()
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Access-Control-Allow-Origin", "*")  # the card tests load from another port
        self.send_header("Access-Control-Allow-Headers", "Content-Type")
        self.end_headers()
        self.wfile.write(data)

    def do_OPTIONS(self):
        self.send(200)

    def do_GET(self):
        u = urlparse(self.path)
        q = {k: v[0] for k, v in parse_qs(u.query).items()}
        p = u.path
        if p == "/":
            return self.send(200, raw=(COMPONENT / "index.html").read_bytes(), ctype="text/html")
        if p == "/api/status":
            return self.send(200, {**state(), "device_name": "Reef colorimeter (mock)", "firmware": "mock", "sensor": "OV2640",
                                   "camera_ok": True, "uptime_s": 1, "time": int(time.time()), "light": S["light"],
                                   "network": {"connected": True, "ip": "192.168.1.50", "rssi": -52, "portal": False, "ssid": "home"},
                                   "memory": {"heap_free": 150000, "psram_free": 7000000, "fs_used": 300000, "fs_total": 1900000},
                                   "catalog": {"version": "builtin", "tests": len(CATALOG), "last_sync": 0},
                                   "card_info": {"wired": True, "present": True, "total_mb": 29000, "free_mb": 28950}})
        if p == "/api/state":
            return self.send(200, state())
        if p == "/api/config":
            return self.send(200, S["settings"])
        if p == "/api/tests":
            return self.send(200, {"tests": tests(), "catalog_version": "builtin"})
        if p == "/api/station":
            return self.send(200, S["station"])
        if p == "/api/results":
            return self.send(200, {"results": S["results"]})
        if p == "/api/debug":
            return self.send(200, {"traces": [{"seq": i + 1, **{k: r[k] for k in ("time", "test", "status", "value", "unit")}}
                                              for i, r in reversed(list(enumerate(S["debug"])))]})
        if p == "/api/archive":
            test = q.get("test")
            if not test:
                return self.send(200, {"available": True, "tests": sorted(set(S["archive"]) | set(S["cal_archive"]))})
            return self.send(200, {"available": True,
                                   "measurements": [{"seq": r["archive_seq"], **{k: r[k] for k in ("time", "value", "unit", "status")}}
                                                    for r in S["archive"].get(test, [])],
                                   "calibrations": list(reversed(S["cal_archive"].get(test, [])))})
        if p == "/api/archive/trace":
            for r in S["archive"].get(q.get("test"), []):
                if r["archive_seq"] == int(q["seq"]):
                    return self.send(200, r)
            return self.send(404, {"error": "no trace"})
        if p == "/api/debug/trace":
            return self.send(200, S["debug"][int(q["seq"]) - 1])
        if p == "/api/calibration":
            if q.get("test") not in S["cal"]:
                return self.send(200, {"none": True})
            return self.send(200, {**S["cal"][q["test"]], "has_card_photo": True})
        if p.startswith("/api/photo/"):
            kind = p[11:]
            im = S["last"] if kind in ("last", "debug", "archive") else (card(q["test"]) if kind in ("card", "archive-card") else plate())
            return self.send(200, raw=jpeg(im), ctype="image/jpeg")
        self.send(404, {"error": "unknown request"})

    def do_POST(self):
        u = urlparse(self.path)
        q = {k: v[0] for k, v in parse_qs(u.query).items()}
        p = u.path
        n = int(self.headers.get("Content-Length") or 0)
        body = json.loads(self.rfile.read(n) or b"{}") if n else {}
        test = q.get("test") or body.get("test") or ""
        if p == "/api/time":
            return self.send(200, {"time": int(time.time())})
        if p == "/api/config":
            waits = body.pop("wait_s", {})
            S["settings"].update(body)
            for k, v in waits.items():
                S["settings"]["wait_s"].pop(k, None) if not v else S["settings"]["wait_s"].update({k: v})
            return self.send(200, S["settings"])
        if p == "/api/snapshot":
            S["last"] = plate()
            return self.send(200)
        if p == "/api/sample":
            im = card(body["source"][5:]) if body.get("source", "").startswith("card:") else S["last"]
            return self.send(200, {"samples": [sample(im, r) for r in body["rois"]]})
        if p == "/api/station":
            S["station"].update({k: body[k] for k in ("vial", "white") if k in body})
            S["station"]["patches"] = [{"name": x["name"], "roi": {k: x[k] for k in "xywh"}} for x in body.get("patches", [])]
            S["station_ok"] = True
            return self.send(200, {**S["station"], "calibrations_to_redo": []})
        if p == "/api/station/expose/clear":
            S["station"]["exposure"] = {"aec": 0, "gain": 0, "set": False}
            S["station_ok"] = False
            return self.send(200)
        if p == "/api/station/expose":
            S["station"]["exposure"] = {"aec": 289, "gain": 0, "set": True}
            return self.send(200, {"aec": 289, "gain": 0, "log": "aec 289 gain 0 -> 200.4", "recalibrate": False})
        if p == "/api/calibration/card":
            if test not in CATALOG:
                return self.send(409, {"error": "unknown test " + test})
            S["last"] = card(test)
            return self.send(200, {"width": W, "height": H, "photo": "/api/photo/card?test=" + test})
        if p == "/api/calibration/swatches":
            im = card(test)
            sw = []
            for s in body["swatches"]:
                got = [sample(im, a) for a in s["areas"]]
                sw.append({"value": s["value"], "areas": s["areas"], "rgb": got[0]["rgb"], "spread": got[0]["spread"]})
            cal = {"test_id": test, **{k: test_def(test)[k] for k in ("brand", "name", "parameter", "unit")},
                   "created": int(time.time()), "exposure": S["station"]["exposure"], "frame_w": W, "frame_h": H, "swatches": sw,
                   "card_patches": [], "vial_patches": [], "vial_points": [], "complete": False, "min_step": 6.2,
                   "ui": body.get("ui")}
            S["cal"][test] = cal
            return self.send(200, {"calibration": cal, "min_step": 6.2})
        if p == "/api/calibration/plate":
            if test not in S["cal"]:
                return self.send(409, {"error": "read the card first"})
            S["cal"][test]["complete"] = True
            kept = S["cal_archive"].setdefault(test, [])
            kept.append({"seq": len(kept) + 1, "created": int(time.time()), "swatches": len(S["cal"][test]["swatches"]), "min_step": 6.2})
            S["last"] = plate()
            return self.send(200, {"calibration": S["cal"][test], "empty_vial_area": {"hex": "#e8e6e1"}})
        if p == "/api/calibration/vial_point":
            S["cal"][test]["vial_points"].append({"value": float(q.get("value", 0)), "rgb": [0.5, 0.2, 0.3], "at": int(time.time())})
            return self.send(200, {"calibration": S["cal"][test], "card_reading": q.get("value"), "card_residual": 1.2})
        if p == "/api/calibration/vial_points/clear":
            S["cal"][test]["vial_points"] = []
            return self.send(200)
        if p == "/api/calibration/delete":
            S["cal"].pop(test, None)
            return self.send(200)
        if p == "/api/measure":
            return self.send(*measure(test))
        if p == "/api/choose":
            if not S["pending"] or test not in S["pending"]:
                return self.send(409, {"error": "no measurement is waiting for a choice"})
            return self.send(200, result(test, "user"))
        if p == "/api/discard":
            S["candidates"], S["pending"] = [], None
            return self.send(200)
        if p == "/api/timer/start":
            secs = body.get("seconds") or wait_s(test)
            if not secs:
                return self.send(200, state())
            S["timers"][test] = {"end": time.time() + secs, "duration": secs}
            return self.send(200, state())
        if p == "/api/timer/cancel":
            S["timers"].pop(test, None)
            return self.send(200, state())
        if p == "/api/select":
            S["selected"] = test or "auto"
            return self.send(200)
        if p == "/api/input":
            ids = ["auto"] + [k for k in CATALOG if calibrated(k)]
            step = {"next": 1, "previous": -1}.get(body.get("input"), 0)
            S["selected"] = ids[(ids.index(S["selected"]) + step) % len(ids)] if S["selected"] in ids else "auto"
            return self.send(200)
        if p == "/api/advice":
            if not answer_advice(body.get("id", ""), bool(body.get("apply"))):
                return self.send(409, {"error": "this proposal is no longer the current one"})
            return self.send(200, state())
        if p == "/api/advice/refresh":
            r = S["result"]
            if r and S["ha"]:
                older = [x for x in S["results"][1:] if x["parameter"] == r["parameter"]]
                ask_home_assistant(r["parameter"], r["value"], older[0] if older else None)
            return self.send(200, state())
        if p == "/api/queue/send":
            S["queue"] = 0
            return self.send(200, {"queue": 0})
        if p == "/api/debug/clear":
            S["debug"].clear()
            return self.send(200)
        if p == "/api/catalog/sync":
            return self.send(200, {"ok": True, "report": "catalog mock: 0 downloaded, 3 unchanged, 0 failed, 0 removed"})
        if p == "/api/light":
            S["light"] = q.get("on") == "1" or bool(body.get("on"))
            return self.send(200, {"light": S["light"]})
        if p == "/api/restart":
            return self.send(200)
        # Test hooks, not part of the device: fast-forward the timers, change what the mock pretends
        if p == "/mock/finish":
            for k, t in S["timers"].items():
                if not test or k == test:
                    t["end"] = time.time() - 1
            return self.send(200, state())
        if p == "/mock/set":
            S.update({k: v for k, v in body.items() if k in ("ha", "queue", "can_power_off", "battery", "usb", "station_ok", "apply_outcome", "dose_status")})
            return self.send(200, state())
        self.send(404, {"error": "unknown request"})


if __name__ == "__main__":
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8765
    print(f"Pretend reef colorimeter on http://127.0.0.1:{port}/")
    ThreadingHTTPServer(("127.0.0.1", port), Handler).serve_forever()
