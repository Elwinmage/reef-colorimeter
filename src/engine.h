// What the device does: preview, station setup, calibration of a test,
// measurement. Each operation fills a JSON object for the web API (and the
// debug trace for measurements).
#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

#include "camera.h"
#include "store.h"

namespace engine {

void begin();
bool busy();
const Station &station();

// Live picture (locked exposure once the station is set up)
bool snapshot(String &error);
const Jpeg &last_frame();

// Colours of areas, on the last picture or on a stored photo
// source: "last", "card:<test>" or "plate:<test>"
// rois: [{"type":"rect","x","y","w","h"} | {"type":"circle","cx","cy","r","inner"}]
bool sample(const String &source, JsonArrayConst rois, bool refine, JsonArray out, String &error);

// Station
bool save_station(JsonObjectConst in, JsonObject out, String &error);
bool auto_expose(JsonObjectConst white, JsonObject out, String &error);

// Calibration of a test, in three steps:
//  1. card plate in the chamber: photograph the card
//  2. user places the swatches (and patches) on the photo: colours read
//  3. vial plate back in (empty): reference patches read, calibration complete
bool cal_capture_card(const String &test, JsonObject out, String &error);
bool cal_save_card(const String &test, JsonObjectConst in, JsonObject out, String &error);
bool cal_capture_plate(const String &test, JsonObject out, String &error);
// Optional: a vial of known value (fresh reagent in RO water = 0, a standard...)
bool cal_add_vial_point(const String &test, float value, JsonObject out, String &error);
bool cal_clear_vial_points(const String &test, String &error);

// Measurement: test id, or "auto" to recognise the test from the colour.
// send: record it in Home Assistant when the settings allow it.
bool measure(const String &test, bool send, JsonObject out, String &error);

}  // namespace engine
