#include <cmath>
// Host tests of the analysis core: g++ only, run by `make -C test/host`.
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <vector>

#include "analysis.h"
#include "color.h"
#include "drift.h"
#include "image.h"
#include "minitest.h"
#include "relay.h"
#include "scale.h"
#include "timers.h"
#include "ui.h"
#include "zipread.h"

using namespace colorcore;

namespace {

// Synthetic picture, filled with one colour, with helpers to paint areas
struct Picture {
  int w, h;
  bool bgr = false;
  std::vector<uint8_t> px;
  Picture(int w_, int h_, uint8_t r, uint8_t g, uint8_t b, bool bgr_ = false) : w(w_), h(h_), bgr(bgr_) {
    px.resize(static_cast<size_t>(w) * h * 3);
    fill(0, 0, w, h, r, g, b);
  }
  void set(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    uint8_t *p = &px[(static_cast<size_t>(y) * w + x) * 3];
    if (bgr) {
      p[0] = b, p[1] = g, p[2] = r;
    } else {
      p[0] = r, p[1] = g, p[2] = b;
    }
  }
  void fill(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b) {
    for (int y = y0; y < y1; ++y)
      for (int x = x0; x < x1; ++x) set(x, y, r, g, b);
  }
  void noise(int amplitude, unsigned seed = 1) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> d(-amplitude, amplitude);
    for (auto &v : px) v = static_cast<uint8_t>(std::clamp(v + d(rng), 0, 255));
  }
  ImageView view() const {
    ImageView v;
    v.data = px.data();
    v.width = w;
    v.height = h;
    v.bgr = bgr;
    return v;
  }
};

Rgb lin8(int r, int g, int b) { return srgb_to_linear(Rgb{r / 255.0f, g / 255.0f, b / 255.0f}); }

Rgb mul(const Rgb &c, float gr, float gg, float gb) { return {c.r * gr, c.g * gg, c.b * gb}; }

// Pink scale, values 0 2 5 10 20 50 (shape of a nitrate card)
std::vector<Swatch> nitrate_chart() {
  const int rgb[6][3] = {{236, 232, 228}, {226, 206, 216}, {214, 176, 200}, {196, 128, 178}, {176, 92, 156}, {146, 40, 112}};
  const float values[6] = {0, 2, 5, 10, 20, 50};
  std::vector<Swatch> s;
  for (int i = 0; i < 6; ++i) s.push_back({values[i], linear_to_lab(lin8(rgb[i][0], rgb[i][1], rgb[i][2]))});
  return s;
}

// Orange to almost white scale (shape of an iodine card)
std::vector<Swatch> iodine_chart() {
  const int rgb[6][3] = {{214, 120, 60}, {222, 160, 40}, {226, 176, 60}, {230, 204, 100}, {226, 214, 196}, {238, 234, 226}};
  std::vector<Swatch> s;
  for (int i = 0; i < 6; ++i) s.push_back({20.0f * i, linear_to_lab(lin8(rgb[i][0], rgb[i][1], rgb[i][2]))});
  return s;
}

}  // namespace

// ---------------------------------------------------------------- colour

TEST(delta_e2000_matches_sharma_reference_pairs) {
  struct Pair {
    Lab a, b;
    float de;
  };
  // Sharma, Wu, Dalal (2005), table 1
  const Pair pairs[] = {
      {{50, 2.6772f, -79.7751f}, {50, 0, -82.7485f}, 2.0425f},
      {{50, 3.1571f, -77.2803f}, {50, 0, -82.7485f}, 2.8615f},
      {{50, 2.8361f, -74.0200f}, {50, 0, -82.7485f}, 3.4412f},
      {{50, 0, 0}, {50, -1, 2}, 2.3669f},
      {{50, -1, 2}, {50, 0, 0}, 2.3669f},
      {{50, 2.5f, 0}, {73, 25, -18}, 27.1492f},
      {{50, 2.5f, 0}, {61, -5, 29}, 22.8977f},
      {{50, 2.5f, 0}, {56, -27, -3}, 31.9030f},
      {{50, 2.5f, 0}, {58, 24, 15}, 19.4535f},
      {{50, 2.5f, 0}, {50, 3.1736f, 0.5854f}, 1.0000f},
  };
  for (const auto &p : pairs) CHECK_NEAR(delta_e2000(p.a, p.b), p.de, 2e-4);
  CHECK_NEAR(delta_e2000({60, 10, 10}, {60, 10, 10}), 0.0, 1e-6);
}

TEST(lab_of_srgb_primaries_and_white) {
  const Lab white = linear_to_lab({1, 1, 1});
  CHECK_NEAR(white.L, 100.0, 0.01);
  CHECK_NEAR(white.a, 0.0, 0.01);
  CHECK_NEAR(white.b, 0.0, 0.01);
  const Lab red = linear_to_lab({1, 0, 0});
  CHECK_NEAR(red.L, 53.24, 0.02);
  CHECK_NEAR(red.a, 80.09, 0.05);
  CHECK_NEAR(red.b, 67.20, 0.05);
  // Round trip
  const Rgb c{0.2f, 0.45f, 0.7f};
  const Rgb back = lab_to_linear(linear_to_lab(c));
  CHECK_NEAR(back.r, c.r, 1e-4);
  CHECK_NEAR(back.g, c.g, 1e-4);
  CHECK_NEAR(back.b, c.b, 1e-4);
  CHECK_NEAR(srgb_to_linear(linear_to_srgb(0.3f)), 0.3, 1e-6);
  CHECK(to_hex(lin8(255, 128, 0)) == "#ff8000");
}

// ---------------------------------------------------------------- sampling

TEST(sample_rect_robust_to_noise_and_glints) {
  for (bool bgr : {false, true}) {
    Picture pic(200, 100, 200, 100, 50, bgr);
    pic.noise(6);
    // Specular glints and a dust speck inside the area
    pic.fill(20, 20, 26, 26, 255, 255, 255);
    pic.fill(40, 40, 43, 43, 0, 0, 0);
    const RoiStats st = sample_rect(pic.view(), {10, 10, 60, 60});
    CHECK(st.ok);
    CHECK(st.rejected >= 36 + 9);
    const Rgb ref = lin8(200, 100, 50);
    CHECK(delta_e2000(linear_to_lab(st.linear), linear_to_lab(ref)) < 0.6f);
    CHECK(st.spread < 0.08f);
  }
}

TEST(sample_rect_of_the_whole_picture) {
  // Sizes that do not divide by the step of the grid: the buffer must fit
  for (const int w : {800, 799, 641, 143}) {
    Picture pic(w, 601, 180, 90, 60);
    const RoiStats st = sample_rect(pic.view(), {0, 0, static_cast<float>(w), 601});
    CHECK(st.ok && st.total > 1000 && st.rejected == 0);
    CHECK(st.linear.r > st.linear.g && st.linear.g > st.linear.b);
  }
}

TEST(sample_circle_keeps_the_inner_disc) {
  Picture pic(200, 200, 255, 255, 255);
  // Ring of the vial wall, darker, around a pink liquid
  for (int y = 0; y < 200; ++y)
    for (int x = 0; x < 200; ++x) {
      const float d = std::hypot(x - 100.0f, y - 100.0f);
      if (d < 70) pic.set(x, y, 200, 120, 170);
      if (d >= 60 && d < 70) pic.set(x, y, 90, 60, 80);
    }
  const RoiStats st = sample_circle(pic.view(), {100, 100, 70}, 0.6f);
  CHECK(st.ok);
  CHECK(delta_e2000(linear_to_lab(st.linear), linear_to_lab(lin8(200, 120, 170))) < 0.1f);
  // Out of the picture: nothing to read
  CHECK(!sample_circle(pic.view(), {-500, -500, 10}).ok);
}

TEST(refine_rect_moves_into_the_uniform_swatch) {
  Picture pic(200, 120, 240, 240, 240);
  pic.fill(80, 30, 150, 90, 180, 60, 120);  // swatch
  pic.noise(3);
  // Centre on the swatch, a third of the area over the background
  const RectRoi start{70, 40, 30, 30};
  const RectRoi got = refine_rect(pic.view(), start, 30, 2);
  CHECK(got.x >= 80 && got.x + got.w <= 150);
  CHECK(got.y >= 30 && got.y + got.h <= 90);
  CHECK_NEAR(got.w, 30, 0);
  // Already inside: stays (nearly) where it is
  const RectRoi inside = refine_rect(pic.view(), {100, 45, 30, 30}, 10, 2);
  CHECK(std::fabs(inside.x - 100) <= 10 && std::fabs(inside.y - 45) <= 10);
  CHECK(inside.x >= 80 && inside.x + inside.w <= 150);
  RectRoi off{190, 110, 50, 50};
  CHECK(clamp_rect(pic.view(), off));
  CHECK_NEAR(off.w, 10, 0);
  RectRoi gone{500, 500, 5, 5};
  CHECK(!clamp_rect(pic.view(), gone));
}

// ---------------------------------------------------------------- drift

TEST(fit_diagonal_recovers_channel_gains) {
  const std::vector<Rgb> ref = {lin8(128, 128, 128), lin8(200, 60, 60)};
  std::vector<Rgb> now;
  for (const auto &c : ref) now.push_back(mul(c, 0.8f, 0.9f, 1.2f));
  const FitResult fit = fit_correction(now, ref);
  CHECK(fit.ok);
  CHECK(fit.correction.model == Correction::kDiagonal);
  CHECK_NEAR(fit.correction.m[0][0], 1 / 0.8, 1e-4);
  CHECK_NEAR(fit.correction.m[1][1], 1 / 0.9, 1e-4);
  CHECK_NEAR(fit.correction.m[2][2], 1 / 1.2, 1e-4);
  const DriftReport d = evaluate_drift(now, ref, fit.correction);
  CHECK(d.mean_before > 3.0f);
  CHECK(d.max_after < 0.05f);
}

TEST(fit_matrix_with_four_distinct_patches) {
  const std::vector<Rgb> ref = {lin8(220, 220, 220), lin8(200, 40, 40), lin8(40, 160, 60), lin8(40, 70, 200),
                                lin8(230, 200, 40)};
  // Cross-talk between channels: a gain per channel cannot explain it
  auto mix = [](const Rgb &c) {
    return Rgb{0.85f * c.r + 0.10f * c.g, 0.05f * c.r + 0.90f * c.g + 0.05f * c.b, 0.10f * c.g + 0.95f * c.b};
  };
  std::vector<Rgb> now;
  for (const auto &c : ref) now.push_back(mix(c));
  const FitResult fit = fit_correction(now, ref);
  CHECK(fit.ok);
  CHECK(fit.correction.model == Correction::kMatrix);
  CHECK(evaluate_drift(now, ref, fit.correction).max_after < 0.05f);
  // The diagonal model alone would leave a visible error
  const FitResult diag = fit_correction(std::vector<Rgb>(now.begin(), now.begin() + 3),
                                        std::vector<Rgb>(ref.begin(), ref.begin() + 3));
  CHECK(diag.correction.model == Correction::kDiagonal);
  CHECK(evaluate_drift(now, ref, diag.correction).max_after > 1.0f);
}

TEST(fit_refuses_implausible_gains) {
  const std::vector<Rgb> ref = {lin8(128, 128, 128)};
  const std::vector<Rgb> now = {mul(ref[0], 0.1f, 0.1f, 0.1f)};  // light almost off or patch hidden
  const FitResult fit = fit_correction(now, ref);
  CHECK(!fit.ok);
  CHECK(fit.correction.model == Correction::kIdentity);
  CHECK(fit_correction({}, {}).ok);
}

// ---------------------------------------------------------------- scale

TEST(read_scale_on_swatches_and_between) {
  const auto chart = nitrate_chart();
  for (const auto &s : chart) {
    const ScaleReading r = read_scale(chart, s.lab);
    CHECK(r.ok);
    CHECK_NEAR(r.value, s.value, 1e-3);
    CHECK_NEAR(r.residual, 0, 1e-3);
  }
  // Halfway between 5 and 10 in Lab -> 7.5
  const Lab a = chart[2].lab, b = chart[3].lab;
  const Lab mid{(a.L + b.L) / 2, (a.a + b.a) / 2, (a.b + b.b) / 2};
  const ScaleReading r = read_scale(chart, mid);
  CHECK_NEAR(r.value, 7.5, 1e-3);
  CHECK(r.segment == 2);
  CHECK(!r.below_range && !r.above_range && !r.ambiguous);
  CHECK(r.value_per_de > 0);
  CHECK(min_step_de(chart) > 3.0f);
}

TEST(read_scale_flags_out_of_range) {
  const auto chart = nitrate_chart();
  // Whiter than the 0 swatch, darker than the 50 swatch
  const ScaleReading low = read_scale(chart, linear_to_lab(lin8(250, 250, 248)));
  CHECK(low.below_range);
  CHECK_NEAR(low.value, 0, 1e-6);
  const ScaleReading high = read_scale(chart, linear_to_lab(lin8(120, 20, 90)));
  CHECK(high.above_range);
  CHECK_NEAR(high.value, 50, 1e-6);
  CHECK(!read_scale({chart[0]}, chart[0].lab).ok);
}

TEST(read_scale_flags_a_chart_folding_back) {
  // 0 and 30 have nearly the same colour: a colour close to both is ambiguous
  std::vector<Swatch> fold = {{0, {80, 10, 0}}, {10, {60, 40, 0}}, {20, {50, 60, 0}}, {30, {79.5f, 10.5f, 0}}};
  const ScaleReading r = read_scale(fold, {80, 10.2f, 0});
  CHECK(r.ambiguous);
}

TEST(identify_picks_the_chart_of_the_colour) {
  const auto no3 = nitrate_chart();
  const auto iodine = iodine_chart();
  const std::vector<ChartCandidate> charts = {{"red-sea-nitrate", &no3}, {"colombo-marine-iodine", &iodine}};
  const IdentifyResult pink = identify(charts, linear_to_lab(lin8(200, 150, 190)));
  CHECK(pink.best == 0 && pink.confident);
  const IdentifyResult orange = identify(charts, linear_to_lab(lin8(224, 168, 50)));
  CHECK(orange.best == 1 && orange.confident);
  // Two charts with the same hue (nitrite and nitrate): found, not confident
  auto no2 = nitrate_chart();
  for (auto &s : no2) s.value /= 50.0f;
  const std::vector<ChartCandidate> twins = {{"no3", &no3}, {"no2", &no2}};
  const IdentifyResult twin = identify(twins, no3[3].lab);
  CHECK(twin.best >= 0 && !twin.confident);
  // Blue: no chart fits
  CHECK(identify(charts, linear_to_lab(lin8(40, 80, 220))).best == -1);
}

// ---------------------------------------------------------------- pipeline

TEST(measure_corrects_a_light_drift) {
  const auto chart = nitrate_chart();
  // Calibration time: patches seen under light A
  const std::vector<Rgb> patches_ref = {lin8(128, 128, 128), lin8(60, 140, 200), lin8(220, 200, 60)};
  // True vial colour (under light A) for 7.5 ppm
  const Lab a = chart[2].lab, b = chart[3].lab;
  const Rgb vial_a = lab_to_linear({(a.L + b.L) / 2, (a.a + b.a) / 2, (a.b + b.b) / 2});
  // Now: light B is dimmer and bluer
  const float gr = 0.85f, gg = 0.9f, gb = 1.08f;
  MeasureInput in;
  in.vial = mul(vial_a, gr, gg, gb);
  for (const auto &p : patches_ref) in.patches_now.push_back(mul(p, gr, gg, gb));
  in.patches_ref = patches_ref;
  in.swatches = &chart;

  const MeasureResult res = measure(in);
  CHECK_NEAR(res.reading.value, 7.5, 0.05);
  CHECK(res.drift.mean_before > 3.0f);  // visible drift...
  CHECK(res.drift.mean_after < 0.1f);   // ...fully explained
  CHECK(res.status == Status::kWarning);
  CHECK(res.reasons.size() == 1 && res.reasons[0] == "drift_high");

  // Without the correction, the reading would be wrong
  MeasureInput raw = in;
  raw.patches_now.clear();
  raw.patches_ref.clear();
  const MeasureResult uncorrected = measure(raw);
  CHECK(std::fabs(uncorrected.reading.value - 7.5f) > 0.5f);
  CHECK(uncorrected.reasons[0] == "no_patches");
}

TEST(measure_errors) {
  const auto chart = nitrate_chart();
  MeasureInput in;
  in.swatches = &chart;
  in.patches_ref = {lin8(128, 128, 128)};
  in.patches_now = {lin8(20, 20, 20)};  // light off
  in.vial = lab_to_linear(chart[1].lab);
  const MeasureResult dark = measure(in);
  CHECK(dark.status == Status::kError);
  CHECK(dark.reasons[0] == "drift_too_high");

  in.patches_now = in.patches_ref;
  in.vial = lin8(40, 80, 220);  // blue: wrong test
  const MeasureResult blue = measure(in);
  CHECK(blue.status == Status::kError);
  CHECK(blue.reasons[0] == "far_off_chart");

  in.vial = lab_to_linear(chart[1].lab);
  in.vial_spread = 0.2f;
  const MeasureResult bubbles = measure(in);
  CHECK(bubbles.status == Status::kWarning);
  CHECK(bubbles.reasons[0] == "not_uniform");

  MeasureInput none;
  CHECK(measure(none).reasons[0] == "bad_chart");
  CHECK(std::string(status_name(Status::kOk)) == "ok");
}

TEST(narrow_tests_to_the_possible_charts) {
  const auto no3 = nitrate_chart();
  auto no2 = nitrate_chart();  // same hue, other values: nitrite
  for (auto &s : no2) s.value /= 50.0f;
  const auto iodine = iodine_chart();
  const std::vector<std::string> ids = {"no3", "no2", "iodine"};
  auto read_all = [&](const Rgb &vial) {
    std::vector<MeasureResult> r;
    MeasureInput in;
    in.vial = vial;
    const std::vector<Swatch> *charts[] = {&no3, &no2, &iodine};
    for (const auto *chart : charts) {
      in.swatches = chart;
      r.push_back(measure(in));
    }
    return r;
  };

  // Light purple: nitrite or nitrate, not iodine
  const Narrowed pink = narrow_tests(read_all(lin8(214, 176, 200)), 2.0f, 10.0f);
  CHECK(pink.candidates.size() == 2);
  CHECK(std::find(pink.candidates.begin(), pink.candidates.end(), 2) == pink.candidates.end());
  // Nothing else known: the user chooses
  CHECK(resolve_candidates(pink.candidates, ids, {}) == -1);
  // The nitrate timer has finished: nitrate
  CHECK(resolve_candidates(pink.candidates, ids, {"no3"}) == 0);
  // The iodine vial waits too, but the colour is not iodine
  CHECK(resolve_candidates(pink.candidates, ids, {"iodine", "no2"}) == 1);
  // Both pink vials wait: the user chooses
  CHECK(resolve_candidates(pink.candidates, ids, {"no3", "no2"}) == -1);

  // Orange: iodine alone
  const Narrowed orange = narrow_tests(read_all(lin8(224, 168, 50)), 2.0f, 10.0f);
  CHECK(orange.candidates.size() == 1 && orange.candidates[0] == 2);
  CHECK(resolve_candidates(orange.candidates, ids, {"no3"}) == 2);

  // Blue fits nothing: no candidate, but the closest chart is known
  const Narrowed blue = narrow_tests(read_all(lin8(40, 80, 220)), 2.0f, 10.0f);
  CHECK(blue.candidates.empty() && blue.best >= 0);
  CHECK(resolve_candidates(blue.candidates, ids, {"no3"}) == -1);
  CHECK(narrow_tests({}, 2.0f, 10.0f).best == -1);
}

// ---------------------------------------------------------------- timers

TEST(timers_run_in_parallel_first_finished_first) {
  TimerQueue q;
  q.set_reminder(60, 2);
  uint64_t t = 1000;
  q.start("iodine", 20 * 60, t);  // prepared first, 20 min
  t += 60 * 1000;
  q.start("no3", 9 * 60, t);      // prepared a minute later, 9 min
  CHECK(q.remaining_s("iodine", t) == 19 * 60);
  CHECK(q.remaining_s("no3", t) == 9 * 60);
  CHECK(q.remaining_s("no2", t) == -1);
  CHECK(q.running().front().test == "no3");  // next to finish
  CHECK(q.tick(t).empty());

  t += 9 * 60 * 1000;  // nitrate is ready, iodine has 10 min left
  auto ev = q.tick(t);
  CHECK(ev.size() == 1 && ev[0].kind == TimerEvent::kFinished && ev[0].test == "no3");
  CHECK(q.is_ready("no3") && q.is_running("iodine"));
  CHECK(q.ready() == std::vector<std::string>{"no3"});
  CHECK(q.remaining_s("no3", t) == 0);
  CHECK(q.tick(t + 1000).empty());

  // Not read: reminded every minute, twice
  ev = q.tick(t + 60 * 1000);
  CHECK(ev.size() == 1 && ev[0].kind == TimerEvent::kReminder);
  ev = q.tick(t + 120 * 1000);
  CHECK(ev.size() == 1 && ev[0].kind == TimerEvent::kReminder);
  CHECK(q.tick(t + 180 * 1000).empty());

  // Read: the timer goes away; iodine finishes later
  CHECK(q.cancel("no3"));
  CHECK(!q.cancel("no3"));
  t += 10 * 60 * 1000;
  ev = q.tick(t);
  CHECK(ev.size() == 1 && ev[0].test == "iodine");

  // Two timers ending between two ticks: announced in the order they ended
  TimerQueue q2;
  q2.start("b", 20, 0);
  q2.start("a", 10, 0);
  ev = q2.tick(60 * 1000);
  CHECK(ev.size() == 2 && ev[0].test == "a" && ev[1].test == "b");
  CHECK(q2.ready() == (std::vector<std::string>{"a", "b"}));
  // Restarting replaces
  q2.start("a", 30, 60 * 1000);
  CHECK(q2.is_running("a") && q2.all().size() == 2);

  CHECK(format_duration(545) == "9:05");
  CHECK(format_duration(3720) == "1:02:00");
  CHECK(format_duration(-3) == "0:00");
}

// ---------------------------------------------------------------- buttons and screen

namespace {
UiTest ui_test(const char *id, const char *label, const char *name, uint32_t wait_s, const char *brand = "") {
  UiTest t;
  t.id = id;
  t.label = label;
  t.name = name;
  t.wait_s = wait_s;
  t.brand = brand;
  return t;
}

std::vector<UiTest> ui_tests() {
  return {ui_test("red-sea-nitrate", "NO3", "Red Sea Nitrate", 540, "Red Sea"),
          ui_test("red-sea-nitrite", "NO2", "Red Sea Nitrite", 0, "Red Sea"),
          ui_test("colombo-marine-iodine", "I", "Colombo Iodine", 1200, "Colombo")};
}
}  // namespace

TEST(ui_one_button_cycle_timer_and_measure) {
  TimerQueue q;
  Ui ui;
  ui.set_timers(&q);
  ui.set_tests(ui_tests());
  uint64_t t = 0;
  CHECK(ui.selected() == "auto");
  CHECK(ui.screen(t).big == "AUTO" && ui.screen(t).header == "TEST 1/4");
  // A timer needs a test
  CHECK(ui.input(UiInput::kTimer, t).kind == UiAction::kNone);

  // Short click: next test. Timer input: start its reaction time.
  ui.input(UiInput::kNext, t);
  CHECK(ui.selected() == "red-sea-nitrate" && ui.screen(t).big == "NO3");
  UiAction a = ui.input(UiInput::kTimer, t);
  CHECK(a.kind == UiAction::kStartTimer && a.test == "red-sea-nitrate");
  q.start(a.test, 540, t);
  CHECK(ui.screen(t).line == "9:00 left");
  // Again: cancels it
  CHECK(ui.input(UiInput::kTimer, t).kind == UiAction::kCancelTimer);
  // No reaction time known for nitrite: nothing starts
  ui.input(UiInput::kNext, t);
  CHECK(ui.selected() == "red-sea-nitrite");
  CHECK(ui.input(UiInput::kTimer, t).kind == UiAction::kNone);
  // Wraps around, both ways
  ui.input(UiInput::kNext, t);
  ui.input(UiInput::kNext, t);
  CHECK(ui.selected() == "auto");
  ui.input(UiInput::kPrevious, t);
  CHECK(ui.selected() == "colombo-marine-iodine");

  // Long press: measure the selected test; buttons wait for the result
  a = ui.input(UiInput::kOk, t);
  CHECK(a.kind == UiAction::kMeasure && a.test == "colombo-marine-iodine");
  ui.on_measure_started();
  CHECK(ui.state() == UiState::kMeasuring);
  CHECK(ui.input(UiInput::kOk, t).kind == UiAction::kNone);
  ui.on_result({"I", "60", "ppb", "ok", "sent", ""}, t);
  CHECK(ui.screen(t).big == "60" && ui.screen(t).line == "ppb sent" && ui.screen(t).header == "I ok");
  // The same on a 128x32 screen: two short lines beside the value
  CHECK(ui.screen(t).side1 == "I ppb" && ui.screen(t).side2 == "ok sent");
  // Any button acknowledges; the selection is kept
  CHECK(ui.input(UiInput::kNext, t).kind == UiAction::kNone);
  CHECK(ui.state() == UiState::kIdle && ui.selected() == "colombo-marine-iodine");
  // A result left alone goes away
  ui.on_result({"I", "60", "ppb", "ok", "", ""}, t);
  ui.tick(t + 119 * 1000);
  CHECK(ui.state() == UiState::kResult);
  ui.tick(t + 121 * 1000);
  CHECK(ui.state() == UiState::kIdle);
  // Back: automatic choice again
  ui.input(UiInput::kBack, t);
  CHECK(ui.selected() == "auto");
}

TEST(ui_timers_lead_to_the_vial_to_read) {
  TimerQueue q;
  Ui ui;
  ui.set_timers(&q);
  ui.set_tests(ui_tests());
  uint64_t t = 0;
  q.start("colombo-marine-iodine", 1200, t);
  q.start("red-sea-nitrate", 540, t);
  CHECK(ui.screen(t).footer == "NO3 9:00 +1");
  CHECK(!ui.screen(t).alert);

  t = 540 * 1000;
  for (const auto &ev : q.tick(t)) {
    if (ev.kind == TimerEvent::kFinished) ui.on_timer_finished(ev.test);
  }
  // The nitrate vial is the one to read: selected, the screen says so
  CHECK(ui.selected() == "red-sea-nitrate");
  UiScreen s = ui.screen(t);
  CHECK(s.alert && s.footer == "READY NO3" && s.line == "ready: OK to read");
  CHECK(s.side1 == "ready: OK" && s.side2 == "READY NO3");
  UiAction a = ui.input(UiInput::kOk, t);
  CHECK(a.kind == UiAction::kMeasure && a.test == "red-sea-nitrate");
  q.cancel("red-sea-nitrate");  // read
  ui.on_measure_started();
  ui.on_result({"NO3", "7.4", "ppm", "ok", "", ""}, t);
  CHECK(ui.screen(t).footer == "I 11:00");

  // Iodine finishes while the nitrate result is shown: the screen moves on
  t = 1200 * 1000;
  for (const auto &ev : q.tick(t)) ui.on_timer_finished(ev.test);
  CHECK(ui.state() == UiState::kIdle && ui.selected() == "colombo-marine-iodine");
  // Back on a waiting vial: dismisses it
  a = ui.input(UiInput::kBack, t);
  CHECK(a.kind == UiAction::kCancelTimer && a.test == "colombo-marine-iodine");

  // A vial that already waits keeps the selection when another finishes
  TimerQueue q2;
  Ui ui2;
  ui2.set_timers(&q2);
  ui2.set_tests(ui_tests());
  q2.start("red-sea-nitrate", 10, 0);
  q2.start("colombo-marine-iodine", 20, 0);
  for (const auto &ev : q2.tick(10 * 1000)) ui2.on_timer_finished(ev.test);
  for (const auto &ev : q2.tick(20 * 1000)) ui2.on_timer_finished(ev.test);
  CHECK(ui2.selected() == "red-sea-nitrate");
  CHECK(ui2.screen(20 * 1000).footer == "READY NO3 +1");
}

TEST(ui_choose_among_possible_tests) {
  Ui ui;
  ui.set_tests(ui_tests());
  ui.input(UiInput::kOk, 0);
  ui.on_measure_started();
  // Light purple: nitrate or nitrite
  ui.on_choose({"red-sea-nitrate", "red-sea-nitrite"});
  CHECK(ui.state() == UiState::kChoose);
  CHECK(ui.screen(0).header == "WHICH TEST?" && ui.screen(0).big == "NO3");
  // The buttons only go through the possible tests
  ui.input(UiInput::kNext, 0);
  CHECK(ui.selected() == "red-sea-nitrite");
  ui.input(UiInput::kNext, 0);
  CHECK(ui.selected() == "red-sea-nitrate");
  ui.input(UiInput::kPrevious, 0);
  UiAction a = ui.input(UiInput::kOk, 0);
  CHECK(a.kind == UiAction::kChoose && a.test == "red-sea-nitrite");
  ui.on_result({"NO2", "0.1", "ppm", "ok", "", ""}, 0);
  CHECK(ui.state() == UiState::kResult);

  // Back: the measurement is dropped
  ui.input(UiInput::kOk, 0);
  ui.on_choose({"red-sea-nitrate", "red-sea-nitrite"});
  a = ui.input(UiInput::kBack, 0);
  CHECK(a.kind == UiAction::kDiscard && ui.state() == UiState::kIdle && ui.selected() == "auto");

  // Messages (errors) are shown like a result
  ui.on_message("station not set up", 0);
  CHECK(ui.screen(0).line == "station not set up" && ui.screen(0).big == "--");
  // A test removed from the list is no longer selected
  ui.select("colombo-marine-iodine");
  ui.set_tests({ui_tests()[0]});
  CHECK(ui.selected() == "auto");
  CHECK(!ui.select("unknown") && ui.select("red-sea-nitrate"));
}

TEST(ui_shows_the_trend_and_asks_before_a_dose_is_applied) {
  TimerQueue q;
  Ui ui;
  ui.set_timers(&q);
  ui.set_tests(ui_tests());
  uint64_t t = 0;
  ui.select("colombo-marine-iodine");
  ui.on_measure_started();
  // The device remembers the value before: the trend is there at once
  UiResult r{"I", "50.0", "ppb", "ok", "sent", "-10 (60)"};
  ui.on_result(r, t);
  UiScreen s = ui.screen(t);
  CHECK(s.header == "I ok sent" && s.big == "50.0" && s.line == "ppb -10 (60)" && s.footer.empty());
  CHECK(s.side1 == "I ppb" && s.side2 == "-10 (60)");

  // Home Assistant answers: one pump proposes a dose
  ui.on_trend("-10 (60)");
  ui.on_doses({{"redsea:e:1:2.100-2.500", "ReefDose 4 #1", "2.1", "2.5", "mL/d"}}, "OK: dose 2.1>2.5", "OK:2.1>2.5");
  s = ui.screen(t);
  CHECK(ui.state() == UiState::kResult && s.footer == "OK: dose 2.1>2.5" && s.side2 == "OK:2.1>2.5");
  CHECK(s.line == "ppb -10 (60)");

  // OK opens the question, nothing is applied yet
  UiAction a = ui.input(UiInput::kOk, t);
  CHECK(a.kind == UiAction::kNone && ui.state() == UiState::kConfirm);
  s = ui.screen(t);
  CHECK(s.header == "ReefDose 4 #1" && s.big == "2.5" && s.line == "2.1 > 2.5 mL/d" && s.footer == "OK = apply");
  CHECK(s.side1 == "2.1>2.5 mL/d" && s.side2 == "OK = apply");
  // OK again: yes
  a = ui.input(UiInput::kOk, t);
  CHECK(a.kind == UiAction::kApplyDose && a.test == "redsea:e:1:2.100-2.500");
  CHECK(ui.state() == UiState::kIdle && ui.doses().empty());
  // The firmware tells what happened
  ui.on_notice("DOSE", "2.5", "mL/d applied", t);
  s = ui.screen(t);
  CHECK(ui.state() == UiState::kResult && s.header == "DOSE" && s.big == "2.5" && s.line == "mL/d applied");
  CHECK(ui.input(UiInput::kOk, t).kind == UiAction::kNone && ui.state() == UiState::kIdle);

  // Any other button on the question: no
  for (UiInput no : {UiInput::kNext, UiInput::kPrevious, UiInput::kTimer, UiInput::kBack}) {
    ui.on_result(r, t);
    ui.on_doses({{"id1", "Reefdoser EVO 5 #2", "20", "22", "mL/d"}}, "OK: dose 20>22", "OK:20>22");
    ui.input(UiInput::kOk, t);
    CHECK(ui.state() == UiState::kConfirm);
    a = ui.input(no, t);
    CHECK(a.kind == UiAction::kDeclineDose && a.test == "id1" && ui.state() == UiState::kIdle);
  }

  // Any other button on the result: acknowledged, nothing answered
  ui.on_result(r, t);
  ui.on_doses({{"id1", "Doser #1", "20", "22", "mL/d"}}, "OK: dose 20>22", "OK:20>22");
  CHECK(ui.input(UiInput::kNext, t).kind == UiAction::kNone && ui.state() == UiState::kIdle);
  // OK then measures again, as always when nothing is asked
  CHECK(ui.input(UiInput::kOk, t).kind == UiAction::kMeasure);

  // A question left alone is a no: back to the tests, nothing applied
  ui.on_result(r, t);
  ui.on_doses({{"id1", "Doser #1", "20", "22", "mL/d"}}, "OK: dose 20>22", "OK:20>22");
  ui.input(UiInput::kOk, t + 100 * 1000);
  ui.tick(t + 219 * 1000);
  CHECK(ui.state() == UiState::kConfirm);
  ui.tick(t + 221 * 1000);
  CHECK(ui.state() == UiState::kIdle);

  // Two pumps on the same chemistry: one question after the other
  ui.on_result(r, t);
  ui.on_doses({{"a", "Doser A #1", "2", "3", "mL/d"}, {"b", "Doser B #4", "10", "9", "mL/d"}}, "OK: 2 doses",
              "OK: 2 doses");
  CHECK(ui.screen(t).footer == "OK: 2 doses");
  ui.input(UiInput::kOk, t);
  CHECK(ui.screen(t).header == "Doser A #1");
  a = ui.input(UiInput::kBack, t);
  CHECK(a.kind == UiAction::kDeclineDose && a.test == "a" && ui.state() == UiState::kConfirm);
  CHECK(ui.screen(t).header == "Doser B #4" && ui.screen(t).big == "9");
  a = ui.input(UiInput::kOk, t);
  CHECK(a.kind == UiAction::kApplyDose && a.test == "b" && ui.state() == UiState::kIdle);

  // A notice with a proposal still waiting keeps the way to it
  ui.on_result(r, t);
  ui.on_doses({{"b", "Doser B #4", "10", "9", "mL/d"}}, "OK: dose 10>9", "OK:10>9");
  ui.on_notice("DOSE", "3", "mL/d applied", t);
  CHECK(ui.screen(t).footer == "OK: dose 10>9");
  ui.input(UiInput::kOk, t);
  CHECK(ui.state() == UiState::kConfirm && ui.screen(t).header == "Doser B #4");
  // The firmware withdraws it (a newer value): the question closes
  ui.on_doses({}, "", "");
  CHECK(ui.state() == UiState::kIdle);

  // Nothing to answer: the result says what the pump makes of the value
  ui.on_result(r, t);
  ui.on_doses({}, "dose 2.1 confirmed", "dose ok");
  CHECK(ui.screen(t).footer == "dose 2.1 confirmed" && ui.screen(t).side2 == "dose ok");
  CHECK(ui.input(UiInput::kOk, t).kind == UiAction::kNone && ui.state() == UiState::kIdle);

  // Another vial: the question about the value before is closed
  ui.on_result(r, t);
  ui.on_doses({{"id1", "Doser #1", "20", "22", "mL/d"}}, "OK: dose 20>22", "OK:20>22");
  ui.on_measure_started();
  CHECK(ui.doses().empty());
  ui.on_message("camera capture failed", t);
  CHECK(ui.screen(t).header == "!" && ui.screen(t).big == "--" && ui.screen(t).footer.empty());
  CHECK(ui.input(UiInput::kOk, t).kind == UiAction::kNone && ui.state() == UiState::kIdle);

  // Without a trend the result reads as before
  ui.on_result({"NO3", "7.40", "ppm", "warning", "queued", ""}, t);
  s = ui.screen(t);
  CHECK(s.header == "NO3 warning" && s.line == "ppm queued" && s.side2 == "warning queued");
}

// ---------------------------------------------------------------- zip

// Text of every line of the menu page shown
static std::vector<std::string> menu_texts(const Ui &ui, uint64_t t) {
  std::vector<std::string> out;
  for (const auto &l : ui.screen(t).menu)
    out.push_back(l.text);
  return out;
}

// Moves the cursor to the line with this text, then OK
static UiAction menu_pick(Ui &ui, const std::string &text, uint64_t t) {
  for (int i = 0; i < 40 && ui.screen(t).big != text; ++i)
    ui.input(UiInput::kNext, t);
  return ui.input(UiInput::kOk, t);
}

TEST(ui_menu_pages_and_measure) {
  TimerQueue q;
  Ui ui;
  ui.set_timers(&q);
  ui.set_tests(ui_tests());
  ui.set_menu(true);
  UiInfo info;
  info.queued = 2;
  info.can_power_off = true;
  info.ip = "192.168.1.50";
  ui.set_info(info);
  uint64_t t = 0;

  // MENU comes after the tests, and is never "the test selected"
  ui.input(UiInput::kPrevious, t);
  CHECK(ui.on_menu_entry() && ui.selected() == "auto");
  CHECK(ui.screen(t).header == "MENU" && ui.screen(t).big == "MENU");
  // Back to the tests: "TEST n/N" does not count the menu
  ui.input(UiInput::kNext, t);
  CHECK(ui.selected() == "auto" && ui.screen(t).header == "TEST 1/4");
  ui.input(UiInput::kPrevious, t);
  // A timer on the menu entry starts nothing
  CHECK(ui.input(UiInput::kTimer, t).kind == UiAction::kNone);

  CHECK(ui.input(UiInput::kOk, t).kind == UiAction::kNone);
  CHECK(ui.state() == UiState::kMenu);
  CHECK(menu_texts(ui, t) ==
        (std::vector<std::string>{"Measure", "Timers", "Results", "Settings", "Power off", "< Close"}));
  CHECK(ui.screen(t).menu[2].value == "2");  // values waiting
  CHECK(ui.screen(t).cursor == 0 && ui.screen(t).footer == "1/6");
  // The title carries the version of the firmware, only on the first page
  CHECK(ui.screen(t).header == "MENU");
  info.version = "1.2.3";
  ui.set_info(info);
  CHECK(ui.screen(t).header == "MENU v1.2.3");
  info.version.clear();
  ui.set_info(info);

  // Few tests: one line each, with their brand
  menu_pick(ui, "Measure", t);
  CHECK(ui.screen(t).header == "MEASURE");
  CHECK(menu_texts(ui, t) ==
        (std::vector<std::string>{"Auto", "Red Sea NO3", "Red Sea NO2", "Colombo I", "< Back"}));
  UiAction a = menu_pick(ui, "Red Sea NO2", t);
  CHECK(a.kind == UiAction::kMeasure && a.test == "red-sea-nitrite");
  CHECK(ui.state() == UiState::kIdle && ui.selected() == "red-sea-nitrite");

  // Long press goes up one level, then out
  ui.input(UiInput::kNext, t);
  ui.input(UiInput::kNext, t);
  CHECK(ui.on_menu_entry());
  ui.input(UiInput::kOk, t);
  menu_pick(ui, "Settings", t);
  CHECK(ui.screen(t).header == "SETTINGS");
  ui.input(UiInput::kTimer, t);
  CHECK(ui.screen(t).header == "MENU");
  ui.input(UiInput::kTimer, t);
  CHECK(ui.state() == UiState::kIdle);

  // Left alone, the menu closes
  ui.input(UiInput::kOk, t);
  CHECK(ui.state() == UiState::kMenu);
  ui.tick(t + 59 * 1000);
  CHECK(ui.state() == UiState::kMenu);
  ui.tick(t + 61 * 1000);
  CHECK(ui.state() == UiState::kIdle);
}

TEST(ui_menu_settings) {
  TimerQueue q;
  Ui ui;
  ui.set_timers(&q);
  ui.set_tests(ui_tests());
  ui.set_menu(true);
  UiInfo info;
  info.can_power_off = true;
  info.sleep_after_s = 300;
  info.ip = "192.168.1.50";
  ui.set_info(info);
  uint64_t t = 0;
  ui.input(UiInput::kPrevious, t);
  ui.input(UiInput::kOk, t);
  menu_pick(ui, "Settings", t);
  CHECK(menu_texts(ui, t) == (std::vector<std::string>{"My tests", "Calibration", "Sound", "Sleep after", "Network",
                                                       "System", "< Back"}));
  CHECK(ui.screen(t).menu[0].value == "3/3" && ui.screen(t).menu[3].value == "5 min");

  // My tests: out of the list, out of the buttons
  menu_pick(ui, "My tests", t);
  CHECK(ui.screen(t).menu[0].value == "[x]");
  UiAction a = menu_pick(ui, "Red Sea NO3", t);
  CHECK(a.kind == UiAction::kSetShown && a.test == "red-sea-nitrate" && a.value == 0);
  CHECK(ui.screen(t).menu[0].value == "[ ]");
  ui.input(UiInput::kBack, t);  // hold: out of the menu
  CHECK(ui.state() == UiState::kIdle && ui.on_menu_entry());
  ui.input(UiInput::kNext, t);
  ui.input(UiInput::kNext, t);
  CHECK(ui.selected() == "red-sea-nitrite");
  CHECK(!ui.select("colombo-marine-iodine") || ui.selected() == "colombo-marine-iodine");

  // Sound, sleep
  ui.input(UiInput::kPrevious, t);
  ui.input(UiInput::kPrevious, t);
  ui.input(UiInput::kPrevious, t);
  CHECK(ui.on_menu_entry());
  ui.input(UiInput::kOk, t);
  menu_pick(ui, "Settings", t);
  a = menu_pick(ui, "Sound", t);
  CHECK(a.kind == UiAction::kSetSound && a.value == 0 && ui.screen(t).line == "Off");
  menu_pick(ui, "Sleep after", t);
  CHECK(ui.screen(t).header == "SLEEP AFTER");
  a = menu_pick(ui, "10 min", t);
  CHECK(a.kind == UiAction::kSetSleep && a.value == 600);
  CHECK(ui.screen(t).header == "SETTINGS" && ui.screen(t).line == "10 min");

  // Calibration: done on the page, the screen tells where
  menu_pick(ui, "Calibration", t);
  menu_pick(ui, "Colombo I", t);
  CHECK(ui.state() == UiState::kResult && ui.screen(t).header == "CALIBRATE");
  CHECK(ui.screen(t).line == "on 192.168.1.50");
  ui.input(UiInput::kOk, t);
  CHECK(ui.state() == UiState::kMenu && ui.screen(t).header == "CALIBRATION");

  // Network: information only
  ui.input(UiInput::kTimer, t);
  menu_pick(ui, "Network", t);
  CHECK(ui.screen(t).menu[0].text == "IP" && ui.screen(t).menu[0].value == "192.168.1.50");
  CHECK(!ui.screen(t).menu[0].active);
  CHECK(ui.input(UiInput::kOk, t).kind == UiAction::kNone && ui.state() == UiState::kMenu);
}

TEST(ui_menu_timers_results_power) {
  TimerQueue q;
  Ui ui;
  ui.set_timers(&q);
  ui.set_tests(ui_tests());
  ui.set_menu(true);
  UiInfo info;
  info.can_power_off = true;
  info.queued = 1;
  ui.set_info(info);
  uint64_t t = 0;
  ui.input(UiInput::kPrevious, t);
  ui.input(UiInput::kOk, t);

  // Only tests with a reaction time can start one
  menu_pick(ui, "Timers", t);
  CHECK(menu_texts(ui, t) == (std::vector<std::string>{"Start...", "< Back"}));
  menu_pick(ui, "Start...", t);
  CHECK(menu_texts(ui, t) == (std::vector<std::string>{"Red Sea NO3", "Colombo I", "< Back"}));
  CHECK(ui.screen(t).menu[0].value == "9:00");
  UiAction a = menu_pick(ui, "Colombo I", t);
  CHECK(a.kind == UiAction::kStartTimer && a.test == "colombo-marine-iodine");
  CHECK(ui.state() == UiState::kIdle && ui.selected() == "colombo-marine-iodine");
  q.start(a.test, 1200, t);

  // A running timer: OK on it cancels it
  for (int i = 0; i < 3 && !ui.on_menu_entry(); ++i)
    ui.input(UiInput::kNext, t);
  CHECK(ui.on_menu_entry());
  ui.input(UiInput::kOk, t);
  CHECK(ui.screen(t).menu[1].value == "1");
  menu_pick(ui, "Timers", t);
  t += 60 * 1000;
  CHECK(ui.screen(t).menu[0].text == "I" && ui.screen(t).menu[0].value == "19:00");
  a = ui.input(UiInput::kOk, t);
  CHECK(a.kind == UiAction::kCancelTimer && a.test == "colombo-marine-iodine");
  q.cancel(a.test);
  ui.input(UiInput::kTimer, t);

  // Results: send what waits
  menu_pick(ui, "Results", t);
  a = menu_pick(ui, "Send waiting", t);
  CHECK(a.kind == UiAction::kSendQueue);
  ui.input(UiInput::kTimer, t);

  // Power off asks first, "No" is under the cursor
  menu_pick(ui, "Power off", t);
  CHECK(ui.screen(t).header == "POWER OFF?" && ui.screen(t).big == "No");
  CHECK(ui.input(UiInput::kOk, t).kind == UiAction::kNone && ui.screen(t).header == "MENU");
  menu_pick(ui, "Power off", t);
  a = menu_pick(ui, "Yes", t);
  CHECK(a.kind == UiAction::kPowerOff && ui.state() == UiState::kIdle);

  // No way to sleep wired: no power off
  info.can_power_off = false;
  ui.set_info(info);
  ui.input(UiInput::kOk, t);  // still on the menu entry
  CHECK(menu_texts(ui, t) == (std::vector<std::string>{"Measure", "Timers", "Results", "Settings", "< Close"}));
}

TEST(ui_battery_level) {
  // Ends, order, and no jump
  CHECK(battery_percent(0) == 0 && battery_percent(3.35f) == 0 && battery_percent(NAN) == 0);
  CHECK(battery_percent(4.17f) == 100 && battery_percent(4.7f) == 100);
  CHECK(battery_percent(3.80f) == 45);
  int last = 0;
  for (float v = 3.3f; v < 4.25f; v += 0.005f) {
    const int p = battery_percent(v);
    CHECK(p >= last && p - last <= 3);
    last = p;
  }

  TimerQueue q;
  Ui ui;
  ui.set_timers(&q);
  ui.set_tests(ui_tests());
  ui.set_menu(true);
  UiInfo info;
  info.version = "1";
  auto system = [&]() {
    ui.set_info(info);
    uint64_t t = 0;
    while (ui.state() == UiState::kMenu)
      ui.input(UiInput::kBack, t);
    for (int i = 0; i < 9 && !ui.on_menu_entry(); ++i)
      ui.input(UiInput::kNext, t);
    ui.input(UiInput::kOk, t);
    menu_pick(ui, "Settings", t);
    menu_pick(ui, "System", t);
    return ui.screen(t).menu;
  };
  CHECK(system()[1].text == "Restart");  // not measured: no line
  info.battery = 80;
  info.battery_v = 3.99f;
  CHECK(system()[1].text == "Battery" && system()[1].value == "3.99V 80%" && !system()[1].active);
  info.usb = true;
  CHECK(system()[1].value == "on USB");
}

TEST(ui_menu_groups_many_tests_by_brand) {
  TimerQueue q;
  Ui ui;
  ui.set_timers(&q);
  std::vector<UiTest> tests = ui_tests();
  tests.push_back(ui_test("red-sea-phosphate", "PO4", "Red Sea Phosphate", 0, "Red Sea"));
  tests.push_back(ui_test("red-sea-kh", "KH", "Red Sea KH", 0, "Red Sea"));
  tests.push_back(ui_test("salifert-ca", "Ca", "Salifert Calcium", 0, "Salifert"));
  tests.push_back(ui_test("salifert-mg", "Mg", "Salifert Magnesium", 0, "Salifert"));
  tests.back().calibrated = false;  // not measurable, still in the calibration list
  tests[0].last = "7.4 ppm";
  tests[0].last_at = 1000000;
  ui.set_tests(tests);
  ui.set_menu(true);
  UiInfo info;
  info.now = 1000000 + 3 * 86400;
  ui.set_info(info);
  uint64_t t = 0;
  ui.input(UiInput::kPrevious, t);
  ui.input(UiInput::kOk, t);

  menu_pick(ui, "Measure", t);
  CHECK(menu_texts(ui, t) == (std::vector<std::string>{"Auto", "Red Sea", "Colombo", "Salifert", "< Back"}));
  CHECK(ui.screen(t).menu[1].value == "4" && ui.screen(t).menu[3].value == "1");
  menu_pick(ui, "Red Sea", t);
  CHECK(ui.screen(t).header == "Red Sea");
  CHECK(menu_texts(ui, t) == (std::vector<std::string>{"NO3", "NO2", "PO4", "KH", "< Back"}));
  UiAction a = menu_pick(ui, "PO4", t);
  CHECK(a.kind == UiAction::kMeasure && a.test == "red-sea-phosphate");

  ui.input(UiInput::kNext, t);
  while (!ui.on_menu_entry())
    ui.input(UiInput::kNext, t);
  ui.input(UiInput::kOk, t);
  menu_pick(ui, "Settings", t);
  menu_pick(ui, "Calibration", t);
  menu_pick(ui, "Salifert", t);
  CHECK(ui.screen(t).menu[0].value == "ok" && ui.screen(t).menu[1].value == "--");
  ui.input(UiInput::kBack, t);

  // Last values, with their age
  ui.input(UiInput::kOk, t);
  menu_pick(ui, "Results", t);
  menu_pick(ui, "Last values", t);
  CHECK(menu_texts(ui, t) == (std::vector<std::string>{"NO3", "< Back"}));
  CHECK(ui.screen(t).menu[0].value == "7.4 ppm 3d");
  CHECK(format_age(1000, 1000 + 90 * 86400) == "3mo" && format_age(0, 5).empty());
}

TEST(zip_reads_catalog_entries) {
  for (const char *name : {"water_test.red-sea-nitrate.zip", "water_test.colombo-marine-kh.zip"}) {
    std::ifstream f(std::string(DATA_DIR) + "/" + name, std::ios::binary);
    const std::vector<uint8_t> zip((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    CHECK(!zip.empty());
    ZipFile entry;
    CHECK(zip_find(zip.data(), zip.size(), "water_test.json", entry));
    std::string json;
    CHECK(zip_extract(zip.data(), zip.size(), entry, json));
    CHECK(json.find("\"tests\"") != std::string::npos);
    const bool has_chart = json.find("\"chart\"") != std::string::npos;
    CHECK(has_chart == (std::string(name).find("nitrate") != std::string::npos));
    CHECK(!zip_find(zip.data(), zip.size(), "missing.json", entry));
    // Truncated archive
    CHECK(!zip_find(zip.data(), zip.size() / 2, "water_test.json", entry));
    // Too big for the caller
    ZipFile big;
    zip_find(zip.data(), zip.size(), "water_test.json", big);
    CHECK(!zip_extract(zip.data(), zip.size(), big, json, 10));
  }
}

TEST(relay_path_and_base64) {
  const RelayPath p = parse_path("/api/calibration/vial_point?test=red-sea-nitrate&value=2.5&x=a%20b%2Fc+d&empty=&on");
  CHECK(p.url == "/api/calibration/vial_point");
  CHECK(p.param("test") == "red-sea-nitrate");
  CHECK(p.param("value") == "2.5");
  CHECK(p.param("x") == "a b/c d");
  CHECK(p.param("empty").empty() && p.param("on").empty() && p.param("tes").empty());
  CHECK(parse_path("/").url == "/" && parse_path("/").param("test").empty());
  CHECK(parse_path("/a?b=%zz%4").param("b") == "%zz%4");
  const auto b64 = [](const std::string &s) { return base64(reinterpret_cast<const uint8_t *>(s.data()), s.size()); };
  CHECK(b64("").empty());
  CHECK(b64("f") == "Zg==" && b64("fo") == "Zm8=" && b64("foo") == "Zm9v" && b64("foobar") == "Zm9vYmFy");
  CHECK(b64("\xff\xfe\xfd") == "//79");
}

TEST(ui_lists_stop_at_their_ends_with_the_knob) {
  Ui ui;
  ui.set_menu(true);
  ui.set_tests(ui_tests());
  // Home: from Auto to MENU
  const std::string first = ui.screen(0).header;
  ui.input(UiInput::kPrevious, 0, true);
  CHECK(ui.screen(0).header == first);
  for (int i = 0; i < 30; ++i)
    ui.input(UiInput::kNext, 0, true);
  ui.input(UiInput::kOk, 0);
  CHECK(ui.state() == UiState::kMenu);
  // Menu
  const int last = static_cast<int>(ui.screen(0).menu.size()) - 1;
  CHECK(last > 1);
  ui.input(UiInput::kPrevious, 0, true);
  CHECK(ui.screen(0).cursor == 0);
  for (int i = 0; i < 30; ++i)
    ui.input(UiInput::kNext, 0, true);
  CHECK(ui.screen(0).cursor == last);
  ui.input(UiInput::kPrevious, 0, true);
  CHECK(ui.screen(0).cursor == last - 1);
  // Buttons: starts again
  ui.input(UiInput::kNext, 0);
  ui.input(UiInput::kNext, 0);
  CHECK(ui.screen(0).cursor == 0);
}

int main() { return minitest::run_all(); }
