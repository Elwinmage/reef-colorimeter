// What the device does: preview, station setup, calibration of a test,
// measurement. Each operation fills a JSON object for the page (and the
// debug trace for measurements). One operation at a time: the caller holds
// the engine lock.
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "rc_catalog.h"
#include "rc_json.h"
#include "rc_store.h"
#include "rc_types.h"

namespace rc {

class Engine {
 public:
  Engine(CameraPort *camera, Catalog *catalog, Settings *settings)
      : camera_(camera), catalog_(catalog), settings_(settings) {}

  void begin();
  const Station &station() const { return this->station_; }
  const Jpeg &last_frame() const { return this->last_; }

  // Tells which tests have a vial waiting (reaction timer finished), first
  // finished first: used to choose between tests of the same colour
  void set_ready_tests(std::function<std::vector<std::string>()> fn) { this->ready_tests_ = std::move(fn); }
  // Called with every final result; fills `sent` (where the value went)
  void set_on_result(std::function<void(JsonObjectConst result, JsonObject sent)> fn) {
    this->on_result_ = std::move(fn);
  }

  // Live picture (locked exposure once the station is set up)
  bool snapshot(std::string &error);

  // Colours of areas, on the last picture or on a stored photo
  // source: "last", "card:<test>" or "plate:<test>"
  // rois: [{"type":"rect","x","y","w","h"} | {"type":"circle","cx","cy","r","inner"}]
  bool sample(const std::string &source, JsonArrayConst rois, bool refine, JsonArray out, std::string &error);

  // Station
  bool save_station(JsonObjectConst in, JsonObject out, std::string &error);
  bool auto_expose(JsonObjectConst white, JsonObject out, std::string &error);
  // Forgets the locked exposure: automatic again until the next auto_expose
  bool clear_exposure(std::string &error);

  // Calibration of a test, in three steps:
  //  1. card plate in the chamber: photograph the card
  //  2. the user places the swatches (and patches) on the photo: colours read
  //  3. vial plate back in (empty): reference patches read, calibration complete
  bool cal_capture_card(const std::string &test, JsonObject out, std::string &error);
  bool cal_save_card(const std::string &test, JsonObjectConst in, JsonObject out, std::string &error);
  bool cal_capture_plate(const std::string &test, JsonObject out, std::string &error);
  // Optional: a vial of known value (fresh reagent in RO water = 0, a standard...)
  bool cal_add_vial_point(const std::string &test, float value, JsonObject out, std::string &error);
  bool cal_clear_vial_points(const std::string &test, std::string &error);

  // Measurement: a test id, or "auto" to recognise the test from the colour.
  // When the colour fits several tests and nothing tells them apart, the
  // result has "choose": true and the list of the possible tests; the
  // measurement waits for choose() or discard().
  bool measure(const std::string &test, JsonObject out, std::string &error);
  bool choose(const std::string &test, JsonObject out, std::string &error);
  void discard();
  bool pending() const { return this->pending_ != nullptr; }

 protected:
  struct Acc;
  struct StationReading;
  struct Pending;

  bool read_station_(StationReading &sr, Jpeg *photo, std::string &error);
  bool frame_matches_(int w, int h, std::string &error) const;
  bool looks_empty_(const StationReading &sr) const;
  void pair_patches_(const StationReading &sr, const Calibration &c, std::vector<colorcore::Rgb> &now,
                     std::vector<colorcore::Rgb> &ref, std::vector<std::string> *names) const;
  bool load_jpeg_file_(const std::string &name, const FrameCallback &fn, std::string &error);
  void candidates_json_(const Pending &p, JsonArray out) const;
  void finalize_(Pending &p, int index, const char *how, JsonObject out);
  int wait_s_(const std::string &test) const;

  CameraPort *camera_;
  Catalog *catalog_;
  Settings *settings_;
  Station station_;
  Jpeg last_;
  std::shared_ptr<Pending> pending_;
  std::function<std::vector<std::string>()> ready_tests_;
  std::function<void(JsonObjectConst, JsonObject)> on_result_;
};

}  // namespace rc
