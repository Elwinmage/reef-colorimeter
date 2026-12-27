// End-to-end tests of the engine on the host: a simulated chamber (camera,
// light, plates, cards, vials) stands in for the hardware; everything else is
// the code of the device (station, calibration, measurement, files).
#include <cmath>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write.h"

#include "color.h"
#include "minitest.h"
#include "platform_host.h"
#include "rc_advice.h"
#include "rc_archive.h"
#include "rc_catalog.h"
#include "rc_engine.h"
#include "rc_platform.h"
#include "rc_store.h"

using namespace rc;
using colorcore::RectRoi;

namespace {

constexpr int kW = 800, kH = 600;
const char *const kNo3 = "red-sea-nitrate";
const char *const kNo2 = "red-sea-nitrite";
const char *const kIodine = "colombo-marine-iodine";

struct Srgb {
  float r, g, b;  // 0..255
};

Srgb mix(const Srgb &a, const Srgb &b, float t) {
  return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

// What is in the chamber
struct Scene {
  std::vector<std::pair<RectRoi, Srgb>> rects;  // patches or card swatches
  bool vial = false;
  Srgb vial_colour{255, 255, 255};
  float light[3] = {1, 1, 1};  // drift of the light since the station was set up
};

const RectRoi kWhite{150, 60, 120, 80};
const RectRoi kPatchA{60, 60, 60, 40};
const RectRoi kPatchB{680, 500, 60, 40};
const RectRoi kCard{100, 50, 600, 500};

// A simulated camera: renders the scene with the current exposure, through a
// real JPEG compression
class FakeCamera : public CameraPort {
 public:
  Scene scene;
  Exposure exposure;
  bool automatic = true;
  bool light = false;
  bool fail = false;
  int captures = 0;
  // A reaction that is still going on: the vial takes this colour after `change_after` pictures
  int change_after = -1;
  Srgb later{255, 255, 255};

  bool ready() override { return true; }
  void lock(const Exposure &e) override {
    this->exposure = e;
    this->automatic = false;
  }
  void auto_mode() override { this->automatic = true; }
  void light_on(bool) override { this->light = true; }
  void light_off_later() override {}

  bool capture(int frames, const FrameCallback &per_frame, Jpeg *last) override {
    if (this->fail)
      return false;
    for (int i = 0; i < frames; ++i) {
      if (this->change_after >= 0 && this->captures >= this->change_after) this->scene.vial_colour = this->later;
      std::vector<uint8_t> jpg = this->render_();
      ++this->captures;
      if (per_frame && !decode(jpg.data(), jpg.size(), false, per_frame))
        return false;
      if (last != nullptr && i == frames - 1)
        last->assign(jpg.data(), jpg.size(), kW, kH);
    }
    return true;
  }

 protected:
  uint8_t level_(float srgb, int channel) const {
    // White plate: 60 % of full scale at exposure 300, gain 0
    const float k = this->automatic ? 1.0f : (this->exposure.aec / 300.0f) * std::pow(2.0f, this->exposure.gain / 8.0f);
    const float lin = colorcore::srgb_to_linear(srgb / 255.0f) * 0.6f * k * (this->light ? this->scene.light[channel] : 0.02f);
    return static_cast<uint8_t>(std::lround(255.0f * colorcore::linear_to_srgb(std::min(lin, 1.0f))));
  }

  std::vector<uint8_t> render_() const {
    std::vector<uint8_t> px(static_cast<size_t>(kW) * kH * 3);
    auto put = [&](int x, int y, const Srgb &c) {
      uint8_t *p = &px[(static_cast<size_t>(y) * kW + x) * 3];
      p[0] = this->level_(c.r, 0);
      p[1] = this->level_(c.g, 1);
      p[2] = this->level_(c.b, 2);
    };
    const Srgb white{255, 255, 255};
    for (int y = 0; y < kH; ++y)
      for (int x = 0; x < kW; ++x)
        put(x, y, white);
    for (const auto &r : this->scene.rects) {
      for (int y = static_cast<int>(r.first.y); y < r.first.y + r.first.h; ++y)
        for (int x = static_cast<int>(r.first.x); x < r.first.x + r.first.w; ++x)
          put(x, y, r.second);
    }
    if (this->scene.vial) {
      for (int y = 200; y < 400; ++y)
        for (int x = 300; x < 500; ++x)
          if ((x - 400) * (x - 400) + (y - 300) * (y - 300) <= 90 * 90)
            put(x, y, this->scene.vial_colour);
    }
    std::vector<uint8_t> jpg;
    stbi_write_jpg_to_func(
        [](void *ctx, void *data, int size) {
          auto *out = static_cast<std::vector<uint8_t> *>(ctx);
          out->insert(out->end(), static_cast<uint8_t *>(data), static_cast<uint8_t *>(data) + size);
        },
        &jpg, kW, kH, 3, px.data(), 92);
    return jpg;
  }
};

// Colours of the printed charts: nitrite and nitrate share the same pinks
Srgb chart_colour(const std::string &test, float t) {
  if (test == kIodine)
    return mix({250, 240, 200}, {215, 110, 30}, t);
  return mix({250, 232, 240}, {150, 40, 110}, t);
}

RectRoi area_px(const ChartArea &a) {
  return {kCard.x + (a.x - a.w / 2) * kCard.w, kCard.y + (a.y - a.h / 2) * kCard.h, a.w * kCard.w, a.h * kCard.h};
}

struct Bench {
  FakeCamera cam;
  Catalog catalog;
  Settings settings;
  Engine engine{&cam, &catalog, &settings};
  std::vector<std::string> ready;
  int results = 0;

  Bench() {
    for (const auto &n : store::list_files("", ""))
      store::remove_file(n);
    host::now_epoch = 1800000000;
    archive::set_root("");
    this->catalog.begin();
    this->engine.begin();
    this->engine.set_ready_tests([this]() { return this->ready; });
    this->engine.set_on_result([this](JsonObjectConst, JsonObject sent) {
      ++this->results;
      sent["done"] = true;
    });
  }

  void plate(bool with_vial = false, Srgb vial = {255, 255, 255}) {
    this->cam.scene.rects = {{kPatchA, {128, 128, 128}}, {kPatchB, {190, 190, 190}}};
    this->cam.scene.vial = with_vial;
    this->cam.scene.vial_colour = vial;
  }

  void card(const TestDef &def) {
    this->cam.scene.rects.clear();
    this->cam.scene.vial = false;
    for (size_t i = 0; i < def.swatches.size(); ++i) {
      const Srgb c = chart_colour(def.id, static_cast<float>(i) / (def.swatches.size() - 1));
      for (const auto &a : def.swatches[i].areas)
        this->cam.scene.rects.push_back({area_px(a), c});
    }
  }

  bool setup_station(std::string &error) {
    this->plate();
    JsonDocument in, out;
    store::rect_to_json(in.to<JsonObject>(), kWhite);
    if (!this->engine.auto_expose(in.as<JsonObjectConst>(), out.to<JsonObject>(), error))
      return false;
    JsonDocument st;
    st["vial"]["cx"] = 400;
    st["vial"]["cy"] = 300;
    st["vial"]["r"] = 90;
    store::rect_to_json(st["white"].to<JsonObject>(), kWhite);
    JsonObject a = st["patches"].add<JsonObject>();
    a["name"] = "A";
    store::rect_to_json(a, kPatchA);
    JsonObject b = st["patches"].add<JsonObject>();
    b["name"] = "B";
    store::rect_to_json(b, kPatchB);
    st["frame_w"] = kW;
    st["frame_h"] = kH;
    JsonDocument saved;
    return this->engine.save_station(st.as<JsonObjectConst>(), saved.to<JsonObject>(), error);
  }

  bool calibrate(const std::string &test, std::string &error) {
    const TestDef *def = this->catalog.find(test);
    if (def == nullptr) {
      error = "not in the catalog";
      return false;
    }
    JsonDocument out;
    this->card(*def);
    if (!this->engine.cal_capture_card(test, out.to<JsonObject>(), error))
      return false;
    JsonDocument in;
    for (const auto &s : def->swatches) {
      JsonObject sw = in["swatches"].add<JsonObject>();
      sw["value"] = s.value;
      for (const auto &a : s.areas) {
        // The user never places a rectangle exactly: a few pixels inside
        RectRoi r = area_px(a);
        r.x += 3, r.y += 3, r.w -= 6, r.h -= 6;
        store::rect_to_json(sw["areas"].add<JsonObject>(), r);
      }
    }
    if (!this->engine.cal_save_card(test, in.as<JsonObjectConst>(), out.to<JsonObject>(), error))
      return false;
    this->plate();
    return this->engine.cal_capture_plate(test, out.to<JsonObject>(), error);
  }

  // Colour of a vial whose value sits between two swatches of a chart
  Srgb vial_for(const std::string &test, int swatch, float t) const {
    const TestDef *def = this->catalog.find(test);
    const float n = static_cast<float>(def->swatches.size() - 1);
    return mix(chart_colour(test, swatch / n), chart_colour(test, (swatch + 1) / n), t);
  }
};

// Numbers are written as text with fixed decimals: read back as the page does
JsonDocument reread(const JsonDocument &doc) {
  std::string text;
  serializeJson(doc, text);
  JsonDocument out;
  deserializeJson(out, text);
  return out;
}

float value_of(const JsonDocument &doc) { return reread(doc)["value"].as<float>(); }

}  // namespace

TEST(engine_station_exposure_and_calibration) {
  Bench b;
  std::string error;
  JsonDocument out;
  // Nothing is possible before the station is set up
  CHECK(!b.engine.measure("auto", out.to<JsonObject>(), error) && error == "station not set up");
  CHECK(!b.engine.cal_capture_card(kNo3, out.to<JsonObject>(), error));

  CHECK(b.setup_station(error));
  const Station &st = b.engine.station();
  CHECK(st.valid() && st.patches.size() == 2 && st.frame_w == kW);
  // The white zone sits at the target level: 200 +/- 3 on the green channel
  CHECK(st.exposure.aec > 250 && st.exposure.aec < 330 && st.exposure.gain == 0);
  // Kept across a restart
  Engine again(&b.cam, &b.catalog, &b.settings);
  again.begin();
  CHECK(again.station().valid() && again.station().exposure.aec == st.exposure.aec);

  CHECK(b.catalog.tests().size() >= 3);
  CHECK(!b.engine.measure(kNo3, out.to<JsonObject>(), error) && error.find("not calibrated") != std::string::npos);
  CHECK(b.calibrate(kNo3, error));
  Calibration cal;
  CHECK(store::load_calibration(kNo3, cal) && cal.complete);
  CHECK(cal.swatches.size() == b.catalog.find(kNo3)->swatches.size());
  CHECK(cal.vial_patches.size() == 2 && cal.min_step > 2.0f);
  CHECK(store::calibrated_tests() == std::vector<std::string>{kNo3});
  // A calibration without the plate photo is not usable yet
  JsonDocument tmp;
  b.card(*b.catalog.find(kIodine));
  CHECK(b.engine.cal_capture_card(kIodine, tmp.to<JsonObject>(), error));
  CHECK(store::calibrated_tests().size() == 1);
  CHECK(!b.engine.cal_capture_plate(kIodine, tmp.to<JsonObject>(), error) && error == "read the card first");
  // Unknown or unsafe test ids never reach a file name
  CHECK(!b.engine.cal_capture_card("../station", tmp.to<JsonObject>(), error));
  CHECK(store::delete_calibration(kNo3) && store::calibrated_tests().empty());
}

TEST(engine_forgets_the_exposure) {
  Bench b;
  std::string error;
  JsonDocument out;
  CHECK(b.setup_station(error) && b.engine.station().valid());
  const float r = b.engine.station().vial.r;
  CHECK(b.engine.clear_exposure(error));
  CHECK(!b.engine.station().valid() && !b.engine.station().exposure.set);
  CHECK(b.engine.station().vial.r == r);  // the marks stay
  CHECK(!b.engine.measure("auto", out.to<JsonObject>(), error) && error == "station not set up");
  CHECK(b.setup_station(error) && b.engine.station().valid());
}

TEST(engine_measures_a_vial_and_corrects_the_light) {
  Bench b;
  std::string error;
  CHECK(b.setup_station(error));
  CHECK(b.calibrate(kNo3, error));
  const TestDef *def = b.catalog.find(kNo3);
  const float v2 = def->swatches[2].value, v3 = def->swatches[3].value;

  // On a swatch, and halfway between two
  JsonDocument on;
  b.plate(true, b.vial_for(kNo3, 2, 0.0f));
  CHECK(b.engine.measure(kNo3, on.to<JsonObject>(), error));
  CHECK(std::fabs(value_of(on) - v2) < 0.08f * (v3 - v2));
  CHECK(on["status"] == "ok" && on["chosen_by"] == "fixed" && on["sent"]["done"] == true);
  CHECK(on["time"] == 1800000000u && on["parameter"] == def->parameter);

  JsonDocument mid;
  b.plate(true, b.vial_for(kNo3, 2, 0.5f));
  CHECK(b.engine.measure(kNo3, mid.to<JsonObject>(), error));
  CHECK(std::fabs(value_of(mid) - (v2 + v3) / 2) < 0.15f * (v3 - v2));
  CHECK(mid["status"] == "ok");

  // The light turned warmer and weaker: without the patches the value would
  // move; with them it stays
  JsonDocument drift;
  b.cam.scene.light[0] = 0.97f, b.cam.scene.light[1] = 0.90f, b.cam.scene.light[2] = 0.82f;
  CHECK(b.engine.measure(kNo3, drift.to<JsonObject>(), error));
  CHECK(drift["drift"]["patches"] == 2);
  CHECK(reread(drift)["drift"]["mean_before"].as<float>() > 2.0f);
  CHECK(reread(drift)["drift"]["mean_after"].as<float>() < 1.0f);
  CHECK(std::fabs(value_of(drift) - value_of(mid)) < 0.1f * (v3 - v2));

  // A light that changed too much: no value is trusted
  JsonDocument far;
  b.cam.scene.light[0] = 1.0f, b.cam.scene.light[1] = 0.55f, b.cam.scene.light[2] = 0.35f;
  CHECK(b.engine.measure(kNo3, far.to<JsonObject>(), error));
  CHECK(far["status"] == "error");
  b.cam.scene.light[0] = b.cam.scene.light[1] = b.cam.scene.light[2] = 1.0f;

  // A blue vial is not on a nitrate chart
  JsonDocument blue;
  b.plate(true, {40, 80, 220});
  CHECK(b.engine.measure(kNo3, blue.to<JsonObject>(), error));
  CHECK(blue["status"] == "error");

  // Camera failure: an error, not a value
  b.cam.fail = true;
  JsonDocument none;
  CHECK(!b.engine.measure(kNo3, none.to<JsonObject>(), error) && error == "camera capture failed");
  b.cam.fail = false;

  // Results and debug traces are kept, the newest first, with a limit
  JsonDocument list;
  store::results(list.to<JsonArray>());
  CHECK(list.size() == 5 && list[0]["status"] == "error" && list[4]["status"] == "ok");
  b.settings.debug_keep = 3;
  for (int i = 0; i < 4; ++i) {
    JsonDocument d;
    CHECK(b.engine.measure(kNo3, d.to<JsonObject>(), error));
  }
  CHECK(store::list_files("dbg_", ".json").size() == 3 && store::list_files("dbg_", ".jpg").size() == 3);
  CHECK(b.results == 9);
}

TEST(engine_recognises_the_test_or_narrows_the_choice) {
  Bench b;
  std::string error;
  CHECK(b.setup_station(error));
  CHECK(b.calibrate(kNo3, error));
  CHECK(b.calibrate(kNo2, error));
  CHECK(b.calibrate(kIodine, error));
  CHECK(store::calibrated_tests().size() == 3);

  // Orange: iodine, found by its colour alone
  JsonDocument iodine;
  b.plate(true, b.vial_for(kIodine, 1, 0.5f));
  CHECK(b.engine.measure("auto", iodine.to<JsonObject>(), error));
  CHECK(iodine["test"] == kIodine && iodine["chosen_by"] == "colour" && iodine["status"] == "ok");
  CHECK(!b.engine.pending());

  // Light purple: nitrite or nitrate. Nothing tells which: the user chooses.
  b.plate(true, b.vial_for(kNo3, 1, 0.5f));
  JsonDocument ask;
  const int before = b.results;
  CHECK(b.engine.measure("auto", ask.to<JsonObject>(), error));
  CHECK(ask["choose"] == true && b.engine.pending() && b.results == before);
  int possible = 0;
  for (JsonObjectConst c : ask["candidates"].as<JsonArrayConst>()) {
    possible += c["possible"].as<bool>();
    CHECK(c["possible"].as<bool>() == (c["test"] != kIodine));
  }
  CHECK(possible == 2);
  JsonDocument chosen;
  CHECK(!b.engine.choose(kIodine, chosen.to<JsonObject>(), error));  // not one of the possible tests
  CHECK(b.engine.choose(kNo2, chosen.to<JsonObject>(), error));
  CHECK(chosen["test"] == kNo2 && chosen["chosen_by"] == "user" && b.results == before + 1);
  CHECK(!b.engine.pending());
  CHECK(!b.engine.choose(kNo2, chosen.to<JsonObject>(), error));

  // Same vial, but the nitrate reaction timer has just finished: it is nitrate
  b.ready = {kNo3};
  JsonDocument timer;
  CHECK(b.engine.measure("auto", timer.to<JsonObject>(), error));
  CHECK(timer["test"] == kNo3 && timer["chosen_by"] == "timer" && !b.engine.pending());
  // Both vials wait: back to the user; dropping the measurement sends nothing
  b.ready = {kNo3, kNo2};
  JsonDocument both;
  const int sent = b.results;
  CHECK(b.engine.measure("auto", both.to<JsonObject>(), error) && both["choose"] == true);
  b.engine.discard();
  CHECK(!b.engine.pending() && b.results == sent);

  // A colour that fits no chart: the closest is reported as an error
  b.plate(true, {40, 80, 220});
  JsonDocument blue;
  CHECK(b.engine.measure("auto", blue.to<JsonObject>(), error));
  CHECK(blue["status"] == "error" && blue["chosen_by"] == "closest");
}

TEST(engine_samples_areas_and_vial_points) {
  Bench b;
  std::string error;
  CHECK(b.setup_station(error));
  CHECK(b.calibrate(kNo3, error));

  // Colours of areas drawn on the last picture and on the stored card photo
  JsonDocument rois, out;
  store::rect_to_json(rois.add<JsonObject>(), kPatchA);
  JsonObject circle = rois.add<JsonObject>();
  circle["type"] = "circle";
  circle["cx"] = 400, circle["cy"] = 300, circle["r"] = 90;
  b.plate(true, {200, 60, 60});
  CHECK(b.engine.snapshot(error));
  CHECK(b.engine.sample("last", rois.as<JsonArrayConst>(), false, out.to<JsonArray>(), error));
  CHECK(out.size() == 2 && out[0]["ok"] == true && out[1]["ok"] == true);
  const std::string grey = out[0]["colour"]["hex"], red = out[1]["colour"]["hex"];
  CHECK(grey.size() == 7 && grey.substr(1, 2) == grey.substr(3, 2));  // neutral
  CHECK(red != grey);
  JsonDocument card;
  CHECK(b.engine.sample(std::string("card:") + kNo3, rois.as<JsonArrayConst>(), false, card.to<JsonArray>(), error));
  CHECK(!b.engine.sample("elsewhere:x", rois.as<JsonArrayConst>(), false, card.to<JsonArray>(), error));

  // Vials of known value take over the printed card
  const TestDef *def = b.catalog.find(kNo3);
  JsonDocument p;
  b.plate(true, {252, 240, 246});
  CHECK(b.engine.cal_add_vial_point(kNo3, 0, p.to<JsonObject>(), error));
  b.plate(true, {170, 60, 125});
  CHECK(b.engine.cal_add_vial_point(kNo3, def->swatches.back().value, p.to<JsonObject>(), error));
  Calibration cal;
  CHECK(store::load_calibration(kNo3, cal) && cal.vial_points.size() == 2);
  CHECK(std::string(cal.scale_source()) == "vial");
  JsonDocument m;
  b.plate(true, mix({252, 240, 246}, {170, 60, 125}, 0.5f));
  CHECK(b.engine.measure(kNo3, m.to<JsonObject>(), error));
  CHECK(m["scale_source"] == "vial");
  CHECK(std::fabs(value_of(m) - def->swatches.back().value / 2) < 0.15f * def->swatches.back().value);
  CHECK(b.engine.cal_clear_vial_points(kNo3, error));
  CHECK(store::load_calibration(kNo3, cal) && cal.vial_points.empty());
}

TEST(settings_and_catalog) {
  Bench b;
  Settings s;
  JsonDocument in;
  in["aquarium"] = "Reef 300";
  in["frames"] = 99;
  in["wait_s"][kNo2] = 300;
  in["wait_s"]["../x"] = 5;
  in["thresholds"]["residual_max"] = 12;
  store::settings_from_json(s, in.as<JsonObjectConst>());
  CHECK(s.aquarium == "Reef 300" && s.frames == 10 && s.wait_s.size() == 1 && s.wait_s[kNo2] == 300);
  CHECK(s.thresholds.residual_max == 12.0f && s.auto_send);
  CHECK(store::save_settings(s));
  Settings again;
  CHECK(store::load_settings(again) && again.aquarium == "Reef 300" && again.wait_s[kNo2] == 300);
  // Giving a test back to the catalog
  JsonDocument back;
  back["wait_s"][kNo2] = 0;
  store::settings_from_json(again, back.as<JsonObjectConst>());
  CHECK(again.wait_s.empty() && again.aquarium == "Reef 300");

  // Menu settings: tests left out of the list, idle time before sleeping
  CHECK(again.hidden_tests.empty() && again.sleep_after_s == -1);
  JsonDocument menu;
  menu["hidden_tests"].add(kNo2);
  menu["hidden_tests"].add(kNo2);
  menu["hidden_tests"].add("../x");
  menu["sleep_after_s"] = 600;
  store::settings_from_json(again, menu.as<JsonObjectConst>());
  CHECK(again.hidden_tests == std::vector<std::string>{kNo2} && again.sleep_after_s == 600);
  CHECK(store::save_settings(again));
  Settings third;
  CHECK(store::load_settings(third) && third.hidden_tests.size() == 1 && third.sleep_after_s == 600);
  // A change without the list keeps it; an empty list clears it
  JsonDocument other;
  other["frames"] = 2;
  store::settings_from_json(third, other.as<JsonObjectConst>());
  CHECK(third.hidden_tests.size() == 1);
  other["hidden_tests"].to<JsonArray>();
  store::settings_from_json(third, other.as<JsonObjectConst>());
  CHECK(third.hidden_tests.empty());

  // Built-in snapshot: tests with a chart, short labels for the screen
  const TestDef *no3 = b.catalog.find(kNo3);
  CHECK(no3 != nullptr && no3->label == "NO3" && no3->swatches.size() >= 2);
  CHECK(b.catalog.version() == "builtin" && b.catalog.find("nope") == nullptr);
  // No network here: the built-in catalog stays
  std::string report;
  CHECK(!b.catalog.sync(s, report) && b.catalog.tests().size() >= 3);
  CHECK(sha256_hex(reinterpret_cast<const uint8_t *>("abc"), 3) ==
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  CHECK(sha256_hex(nullptr, 0) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

TEST(engine_tells_an_empty_chamber_and_an_unfinished_reaction) {
  Bench b;
  std::string error;
  CHECK(b.setup_station(error));
  CHECK(b.calibrate(kNo3, error));
  CHECK(b.engine.station().empty_set && b.engine.station().empty_patches.size() == 2);

  // The sled was closed without a vial: no value, a clear message
  JsonDocument none;
  b.plate(false);
  CHECK(!b.engine.measure(kNo3, none.to<JsonObject>(), error) && error == "no vial in the chamber");
  CHECK(!b.engine.measure("auto", none.to<JsonObject>(), error) && error == "no vial in the chamber");
  CHECK(b.results == 0);
  // Still empty under a light that drifted: the patches cancel the drift
  b.cam.scene.light[0] = 0.95f, b.cam.scene.light[1] = 0.90f, b.cam.scene.light[2] = 0.84f;
  CHECK(!b.engine.measure(kNo3, none.to<JsonObject>(), error) && error == "no vial in the chamber");
  b.cam.scene.light[0] = b.cam.scene.light[1] = b.cam.scene.light[2] = 1.0f;
  // The palest vial of the chart is a vial
  JsonDocument pale;
  b.plate(true, b.vial_for(kNo3, 0, 0.0f));
  CHECK(b.engine.measure(kNo3, pale.to<JsonObject>(), error) && pale["status"] != "error");
  // The check can be switched off
  b.settings.empty_de = 0;
  b.plate(false);
  JsonDocument off;
  CHECK(b.engine.measure(kNo3, off.to<JsonObject>(), error));
  b.settings.empty_de = 3.0f;

  // Second reading 30 s later: a stable colour stays ok
  b.settings.stability_s = 30;
  b.plate(true, b.vial_for(kNo3, 2, 0.5f));
  const uint64_t before = host::now_ms;
  JsonDocument stable;
  CHECK(b.engine.measure(kNo3, stable.to<JsonObject>(), error));
  CHECK(host::now_ms - before >= 30000);
  CHECK(stable["status"] == "ok" && stable["stability"]["stable"] == true && stable["stability"]["wait_s"] == 30);
  // The colour is still deepening: the value is the second reading, with a warning
  b.cam.change_after = b.cam.captures + b.settings.frames;
  b.cam.later = b.vial_for(kNo3, 3, 0.5f);
  JsonDocument moving;
  CHECK(b.engine.measure(kNo3, moving.to<JsonObject>(), error));
  CHECK(moving["status"] == "warning" && moving["stability"]["stable"] == false);
  bool told = false;
  for (JsonVariantConst r : moving["reasons"].as<JsonArrayConst>()) told |= r == "colour_still_changing";
  CHECK(told);
  CHECK(value_of(moving) > value_of(stable));
  b.cam.change_after = -1;

  // Saving the station again forgets the empty plate until the next calibration
  CHECK(b.setup_station(error) && !b.engine.station().empty_set);
}

TEST(archive_on_a_memory_card) {
  Bench b;
  std::string error;
  CHECK(b.setup_station(error));

  // No card: nothing is kept, nothing fails
  CHECK(b.calibrate(kNo3, error));
  JsonDocument m0;
  b.plate(true, b.vial_for(kNo3, 2, 0.0f));
  CHECK(b.engine.measure(kNo3, m0.to<JsonObject>(), error) && m0["archive_seq"].isNull());
  CHECK(!archive::available() && archive::tests().empty());

  // With a card: each calibration keeps its two photos and its file
  const std::string card = platform::storage_root() + "/card";
  archive::set_root(card + "/reef-colorimeter");
  CHECK(archive::available());
  CHECK(b.calibrate(kNo3, error));
  CHECK(b.calibrate(kIodine, error));
  CHECK(b.calibrate(kNo3, error));  // done again later: both are kept
  JsonDocument cals;
  archive::list_calibrations(kNo3, cals.to<JsonArray>());
  CHECK(cals.size() == 2 && cals[0]["seq"] == 2 && cals[1]["seq"] == 1 && cals[0]["swatches"].as<int>() >= 2);
  for (const char *name : {"card.jpg", "plate.jpg", "calibration.json"}) {
    size_t len = 0;
    uint8_t *data = store::read_at(archive::calibration_file(kNo3, 2, name), len);
    CHECK(data != nullptr && len > 100);
    platform::big_free(data);
  }

  // The last three measurements of each test are kept, with photo and trace
  b.settings.archive_keep = 3;
  for (int i = 0; i < 5; ++i) {
    JsonDocument d;
    b.plate(true, b.vial_for(kNo3, i % 3, 0.0f));
    CHECK(b.engine.measure(kNo3, d.to<JsonObject>(), error) && d["archive_seq"] == i + 1);
  }
  JsonDocument one;
  b.plate(true, b.vial_for(kIodine, 1, 0.0f));
  CHECK(b.engine.measure(kIodine, one.to<JsonObject>(), error) && one["archive_seq"] == 1);
  JsonDocument list;
  archive::list_measurements(kNo3, list.to<JsonArray>());
  CHECK(list.size() == 3 && list[0]["seq"] == 5 && list[2]["seq"] == 3 && list[0]["status"] == "ok");
  CHECK(reread(list)[0]["value"].as<float>() == value_of(reread(list)[0].as<JsonObjectConst>()));
  size_t len = 0;
  uint8_t *photo = store::read_at(archive::measurement_photo(kNo3, 5), len);
  CHECK(photo != nullptr && len > 1000);
  platform::big_free(photo);
  CHECK(store::read_at(archive::measurement_photo(kNo3, 2), len) == nullptr);
  CHECK(store::read_at(archive::measurement_trace(kNo3, 2), len) == nullptr);
  JsonDocument trace;
  CHECK(store::load_json_at(archive::measurement_trace(kNo3, 4), trace) && trace["archive_seq"] == 4 && trace["test"] == kNo3);
  JsonDocument iodine;
  archive::list_measurements(kIodine, iodine.to<JsonArray>());
  CHECK(iodine.size() == 1);
  CHECK(archive::tests() == (std::vector<std::string>{kIodine, kNo3}));
  // Names that are not test ids never reach the card
  CHECK(archive::add_measurement("../x", Jpeg(), one.as<JsonObjectConst>(), 3) == 0);
  // The index was lost: it is rebuilt from the files
  store::remove_file("card/reef-colorimeter/measurements/red-sea-nitrate/index.json");
  JsonDocument d6;
  CHECK(b.engine.measure(kNo3, d6.to<JsonObject>(), error) && d6["archive_seq"] == 6);
  archive::set_root("");
}

// ---------------------------------------------------------------- trend and proposed doses

TEST(engine_tells_the_value_before) {
  Bench b;
  std::string error;
  CHECK(b.setup_station(error));
  CHECK(b.calibrate(kNo3, error));
  const TestDef *def = b.catalog.find(kNo3);

  // First value of the parameter: nothing to compare with
  JsonDocument first;
  b.plate(true, b.vial_for(kNo3, 2, 0.0f));
  CHECK(b.engine.measure(kNo3, first.to<JsonObject>(), error));
  CHECK(first["previous"].isNull());

  // A value that cannot be trusted is not one to compare with later
  JsonDocument bad;
  b.plate(true, {40, 80, 220});
  CHECK(b.engine.measure(kNo3, bad.to<JsonObject>(), error));
  CHECK(bad["status"] == "error" && bad["previous"].isNull());

  // The next one comes with the last good value and its date
  JsonDocument second;
  b.plate(true, b.vial_for(kNo3, 3, 0.0f));
  CHECK(b.engine.measure(kNo3, second.to<JsonObject>(), error));
  const JsonDocument again = reread(second);
  CHECK(std::fabs(again["previous"]["value"].as<float>() - value_of(first)) < 1e-3f);
  CHECK(again["previous"]["time"] == 1800000000u);
  float before = 0;
  uint32_t when = 0;
  CHECK(store::last_value(def->parameter, before, when));
  CHECK(std::fabs(before - value_of(second)) < 1e-3f);
  CHECK(!store::last_value("kh", before, when));

  // The trend the device tells by itself
  const Trend up = local_trend(value_of(second), value_of(first), 1800000000u, 2);
  CHECK(up.known && up.direction == "up" && up.source == "device" && up.delta > 0);
  CHECK(local_trend(8.2f, 8.2f, 0, 2).direction == "stable");
  CHECK(local_trend(8.204f, 8.2f, 0, 2).direction == "stable");  // the same once shown
  CHECK(local_trend(49.0f, 60.0f, 0, 1).direction == "down");
}

TEST(texts_of_values_and_dates) {
  CHECK(trimmed(2.5f, 2) == "2.5" && trimmed(20.0f, 2) == "20" && trimmed(0.35f, 2) == "0.35");
  CHECK(trimmed(-0.001f, 2) == "0" && trimmed(60.0f, 0) == "60" && trimmed(100.0f, 1) == "100");
  CHECK(format_delta(-10.0f, 1) == "-10" && format_delta(0.3f, 2) == "+0.3" && format_delta(0.0f, 2) == "=");
  CHECK(format_delta(0.004f, 2) == "=" && format_delta(-0.4f, 2) == "-0.4");
  CHECK(shown_decimals(430.0f) == 0 && shown_decimals(50.0f) == 1 && shown_decimals(8.2f) == 2);
  // Dates as reeftank writes them
  CHECK(iso_to_epoch("2026-12-06T18:30:47+00:00") == 1796581847u);
  CHECK(iso_to_epoch("2026-12-06T19:30:47+01:00") == 1796581847u);
  CHECK(iso_to_epoch("2026-12-06T13:00:47.123456-05:30") == 1796581847u);
  CHECK(iso_to_epoch("2026-12-06T18:30:47Z") == 1796581847u && iso_to_epoch("2026-12-06 18:30:47") == 1796581847u);
  CHECK(iso_to_epoch("1970-01-01T00:00:01+00:00") == 1u && iso_to_epoch("2000-02-29T00:00:00+00:00") == 951782400u);
  CHECK(iso_to_epoch("") == 0 && iso_to_epoch(nullptr) == 0 && iso_to_epoch("yesterday at noon!!") == 0);
  CHECK(iso_to_epoch("2026-13-06T18:30:47+00:00") == 0 && iso_to_epoch("2026-12-06T18:30:47+xx:00") == 0);
  // Names on the small screen: its font has plain letters only
  CHECK(screen_text("ReefDose 4 #1") == "ReefDose 4 #1" && screen_text("").empty());
  CHECK(screen_text("Doseur r\xC3\xA9" "cif \xC3\x80 c\xC3\xB4t\xC3\xA9") == "Doseur recif A cote");
  CHECK(screen_text("B\xC5\x93uf \xE2\x82\xAC 5\xC2\xA0mL\ttab") == "Boeuf ? 5 mL tab");
  CHECK(screen_text("cut \xC3") == "cut ?" && screen_text("\xF0\x9F\x90\x9F fish") == "? fish");
}

namespace {

// The answer of reeftank.water_test as Home Assistant gives it to the device
// (taken from a run of the three integrations: iodine 60 -> 50 ppb, a
// ReefDose head at 2.1 mL a day)
const char *const kReport = R"json({"response": {
  "aquarium": "a1b2", "name": "Reefer 425", "parameter": "i", "unit": "ppb",
  "value": 50.0, "at": "2026-12-13T18:30:47+00:00",
  "previous": {"value": 60.0, "at": "2026-12-06T18:30:47+00:00"},
  "delta": -10.0, "trend": "down", "latest": true,
  "advice": [{"id": "redsea:rs-entry:1:2.100-2.500", "source": "redsea", "status": "proposal",
              "device": "ReefDose 4", "head": 1, "name": "Iodine (Trace-Colors A)", "unit": "mL/d",
              "current": 2.1, "proposed": 2.5, "limited": true}]}})json";

JsonDocument parse(const char *text) {
  JsonDocument doc;
  CHECK(deserializeJson(doc, text) == DeserializationError::Ok);
  return doc;
}

}  // namespace

TEST(advice_reads_the_answer_of_home_assistant) {
  const JsonDocument doc = parse(kReport);
  Advice advice;
  Trend trend;
  // Not an answer about this parameter, or not an answer at all: nothing changes
  CHECK(!advice.set_report(doc["response"], "kh", trend) && !trend.known && advice.empty());
  CHECK(!advice.set_report(doc["nothing"], "i", trend) && advice.empty());
  const JsonDocument old = parse(R"({"response": {"recorded": true}})");
  CHECK(!advice.set_report(old["response"], "i", trend) && advice.empty());

  CHECK(advice.set_report(doc["response"], "i", trend));
  CHECK(trend.known && trend.previous == 60.0f && trend.delta == -10.0f && trend.direction == "down");
  CHECK(trend.source == "ha" && trend.previous_time == 1796581847u);
  CHECK(advice.parameter() == "i" && advice.items().size() == 1);
  const DoseAdvice &a = advice.items()[0];
  CHECK(a.id == "redsea:rs-entry:1:2.100-2.500" && a.status == "proposal" && a.open());
  CHECK(a.who() == "ReefDose 4 #1" && a.name == "Iodine (Trace-Colors A)" && a.unit == "mL/d");
  CHECK(std::fabs(a.current - 2.1f) < 1e-6f && std::fabs(a.proposed - 2.5f) < 1e-6f && a.limited);
  CHECK(advice.open().size() == 1 && advice.find(a.id) == &a && advice.find("other") == nullptr);

  // What the page and the card get
  JsonDocument out;
  advice.to_json(out.to<JsonArray>());
  const JsonDocument shown = reread(out);
  CHECK(shown[0]["id"] == a.id && shown[0]["device"] == "ReefDose 4" && shown[0]["head"] == 1);
  CHECK(std::fabs(shown[0]["current"].as<float>() - 2.1f) < 1e-4f && shown[0]["outcome"] == "");
  CHECK(std::fabs(shown[0]["proposed"].as<float>() - 2.5f) < 1e-4f && shown[0]["limited"] == true);
  JsonDocument t;
  trend.to_json(t.to<JsonObject>());
  const JsonDocument told = reread(t);
  CHECK(told["previous"] == 60 && told["delta"] == -10 && told["direction"] == "down" && told["source"] == "ha");
  CHECK(told["previous_time"] == 1796581847u);
}

TEST(advice_yes_no_and_what_the_pump_answers) {
  const JsonDocument doc = parse(kReport);
  const std::string id = "redsea:rs-entry:1:2.100-2.500";
  Trend trend;

  // No: nothing to send, the proposal is closed here (pending in Home Assistant)
  Advice advice;
  CHECK(advice.set_report(doc["response"], "i", trend));
  CHECK(!advice.decline("other") && advice.decline(id) && !advice.decline(id));
  CHECK(advice.items()[0].outcome == "declined" && advice.open().empty());
  // ...and can be accepted after all
  CHECK(advice.begin_apply(id) && advice.items()[0].outcome == "applying");
  CHECK(!advice.begin_apply(id) && !advice.decline(id));  // one answer at a time

  // Yes: the pump took the dose
  const JsonDocument applied = parse(R"({"response": {"advice": "x", "applied": true, "status": "applied",
                                        "dose": 2.5, "message": null}})");
  advice.applied(id, true, "", applied["response"]);
  CHECK(advice.items()[0].outcome == "applied" && advice.items()[0].message.empty());
  CHECK(!advice.begin_apply(id));  // done once
  advice.applied(id, true, "", applied["response"]);  // a second answer changes nothing
  CHECK(advice.items()[0].outcome == "applied");

  // The proposal was no longer the pending one
  CHECK(advice.set_report(doc["response"], "i", trend) && advice.begin_apply(id));
  const JsonDocument stale = parse(R"({"response": {"applied": false, "status": "stale", "dose": null}})");
  advice.applied(id, true, "", stale["response"]);
  CHECK(advice.items()[0].outcome == "stale" && !advice.begin_apply(id));

  // The pump could not be reached: said, and it can be tried again
  CHECK(advice.set_report(doc["response"], "i", trend) && advice.begin_apply(id));
  const JsonDocument failed = parse(R"({"response": {"applied": false, "status": "failed", "message": "offline"}})");
  advice.applied(id, true, "", failed["response"]);
  CHECK(advice.items()[0].outcome == "failed" && advice.items()[0].message == "offline");
  CHECK(advice.begin_apply(id));
  // Home Assistant refused the call, or never answered
  advice.applied(id, false, "Action reeftank.dose_apply not found", doc["nothing"]);
  CHECK(advice.items()[0].outcome == "failed" && advice.items()[0].message == "Action reeftank.dose_apply not found");
  CHECK(advice.begin_apply(id));
  advice.apply_lost(id, "no answer from Home Assistant");
  CHECK(advice.items()[0].outcome == "failed" && advice.items()[0].message == "no answer from Home Assistant");
  advice.apply_lost("other", "x");
  advice.applied("other", true, "", applied["response"]);

  // A newer value: what was said about the one before is gone
  advice.clear();
  CHECK(advice.empty() && advice.find(id) == nullptr && advice.parameter().empty());
}

TEST(advice_confirmed_suspect_and_bad_entries) {
  const JsonDocument doc = parse(R"json({
    "parameter": "kh", "value": 8.0, "previous": null, "delta": null, "trend": null, "latest": true,
    "advice": [
      {"id": "a", "status": "confirmed", "source": "aquamedic", "device": "Reefdoser EVO 5", "head": 1,
       "name": null, "current": 20.0, "proposed": 20.0, "limited": false},
      {"id": "b", "status": "suspect", "source": "redsea", "device": "ReefDose 4", "head": 2,
       "current": 12.5, "proposed": null},
      {"id": "", "status": "proposal", "current": 1, "proposed": 2},
      {"id": "c", "status": "whatever", "current": 1, "proposed": 2},
      {"id": "d", "status": "proposal", "current": 1},
      "not an object",
      {"id": "e", "status": "proposal", "source": "redsea", "device": "", "current": 3, "proposed": 3.5},
      {"id": "f", "status": "proposal", "current": 1, "proposed": 2},
      {"id": "g", "status": "proposal", "current": 1, "proposed": 2}]})json");
  Advice advice;
  Trend trend;
  CHECK(advice.set_report(doc.as<JsonObjectConst>(), "kh", trend));
  CHECK(!trend.known);  // the first test of the chemistry
  // The unusable ones are dropped, and no more than a screen can ask about
  CHECK(advice.items().size() == Advice::kMax);
  CHECK(advice.items()[0].status == "confirmed" && !advice.items()[0].open() && advice.items()[0].name.empty());
  CHECK(advice.items()[0].unit == "mL/d" && advice.items()[0].who() == "Reefdoser EVO 5 #1");
  CHECK(advice.items()[1].status == "suspect" && advice.items()[1].current == 12.5f);
  CHECK(advice.items()[2].id == "e" && advice.items()[2].who() == "redsea" && advice.items()[3].id == "f");
  CHECK(advice.open().size() == 2);
  // Nothing to say yes or no to
  CHECK(!advice.begin_apply("a") && !advice.decline("a") && !advice.begin_apply("b") && !advice.decline("b"));
  JsonDocument out;
  advice.to_json(out.to<JsonArray>());
  const JsonDocument shown = reread(out);
  CHECK(shown[1]["proposed"].isNull() && shown[1]["status"] == "suspect" && shown[0]["proposed"] == 20);

  // A trend that says nothing known is read as stable
  const JsonDocument odd = parse(R"({"previous": {"value": 8.0, "at": "?"}, "delta": 0.1, "trend": "sideways",
                                    "advice": []})");
  CHECK(advice.set_report(odd.as<JsonObjectConst>(), "kh", trend));
  CHECK(trend.known && trend.direction == "stable" && trend.previous_time == 0 && advice.empty());
}

int main() { return minitest::run_all(); }
