#include "ui/pid_ui.hpp"
#include "generated/actions.h"
#include "generated/screens.h"
#include "ui/logic/pid_tuner.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
using pid_tuner::Gain;

void setNumber(lv_obj_t *label, double value, int decimals) {
  if (!label)
    return;
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
  lv_label_set_text(label, buffer);
}
void setText(lv_obj_t *label, const char *text) {
  if (label)
    lv_label_set_text(label, text);
}
void adjustAndRefresh(Gain gain, int direction) {
  pid_tuner::adjust(gain, direction);
  pid_ui::refresh();
}

lv_chart_series_t *actual_series = nullptr;
lv_chart_series_t *target_series = nullptr;

std::size_t plotted_samples = 0;

const char *displayed_status = nullptr;

constexpr double chart_scale = 100.0;
} // namespace

namespace pid_ui {
void init() {
  if (objects.pid_controller) {
    lv_dropdown_set_selected(
        objects.pid_controller,
        static_cast<unsigned>(pid_tuner::selectedController()));
  }

  initChart();
  refresh();
}

void refresh() {
  const auto &profile = pid_tuner::edited();
  setNumber(objects.pid_kp_value, profile.gains.kP, 3);
  setNumber(objects.pid_ki_value, profile.gains.kI, 3);
  setNumber(objects.pid_kd_value, profile.gains.kD, 3);
  setNumber(objects.pid_step_value, pid_tuner::increment(), 3);
  switch (pid_tuner::selectedController()) {
  case pid_tuner::Controller::Lateral:
    setText(objects.pid_target_caption, "Target (in)");
    setNumber(objects.pid_target_value, profile.target, 1);
    break;
  case pid_tuner::Controller::Angular:
    setText(objects.pid_target_caption, "Target (deg)");
    setNumber(objects.pid_target_value, profile.target, 1);
    break;
  case pid_tuner::Controller::Lift:
    setText(objects.pid_target_caption, "Target");
    setText(objects.pid_target_value, "N/A");
    break;
  }
  setNumber(objects.pid_timeout_value, profile.timeout_ms, 0);
  displayed_status = pid_tuner::statusText();
  setText(objects.pid_status, displayed_status);
}

void initChart() {
  auto *chart = objects.pid_chart;

  if (!chart)
    return;

  lv_chart_set_type(chart, LV_CHART_TYPE_LINE);

  lv_obj_set_style_size(chart, 0, 0, LV_PART_INDICATOR);

  lv_chart_set_point_count(chart, pid_tuner::response_point_count);

  lv_chart_set_div_line_count(chart, 5, 5);

  // Reuse the existing EEZ series.
  actual_series = lv_chart_get_series_next(chart, nullptr);

  // Create one if EEZ hasn't already done so.
  if (!actual_series) {
    actual_series = lv_chart_add_series(chart, lv_color_hex(0x2196F3),
                                        LV_CHART_AXIS_PRIMARY_Y);
  }

  // Add the target series.
  target_series = lv_chart_add_series(chart, lv_color_hex(0xA1A1AA),
                                      LV_CHART_AXIS_PRIMARY_Y);

  clearChart();
}

void updateChart() {
  if (!objects.pid_chart || !actual_series)
    return;

  const auto response = pid_tuner::response();

  if (response.timeout_ms <= 0 || plotted_samples >= response.count)
    return;

  while (plotted_samples < response.count) {

    const auto &sample = response.samples[plotted_samples];

    uint32_t chart_index = std::min<uint32_t>(
        pid_tuner::response_point_count - 1,
        static_cast<uint32_t>(static_cast<uint64_t>(sample.time_ms) *
                              (pid_tuner::response_point_count - 1) /
                              response.timeout_ms));

    lv_chart_set_value_by_id(objects.pid_chart, actual_series, chart_index,
                             std::lround(sample.actual * chart_scale));

    plotted_samples++;
  }

  lv_chart_refresh(objects.pid_chart);
}

void updateAxes() {
  auto *chart = objects.pid_chart;
  const auto &profile = pid_tuner::edited();

  if (!chart)
    return;

  double target = profile.target;

  double margin = std::max(1.0, std::abs(target) * 0.25);

  double minimum = std::min(0.0, target) - margin;
  double maximum = std::max(0.0, target) + margin;
  double midpoint = (minimum + maximum) / 2.0;

  // Configure chart range.
  lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y,
                     std::lround(minimum * chart_scale),
                     std::lround(maximum * chart_scale));

  // Update Y-axis labels.
  setNumber(objects.pid_chart_y_max, maximum, 1);
  setNumber(objects.pid_chart_y_mid, midpoint, 1);
  setNumber(objects.pid_chart_y_min, minimum, 1);

  // Update Y-axis caption.
  switch (pid_tuner::selectedController()) {
  case pid_tuner::Controller::Lateral:
    setText(objects.pid_chart_y_caption, "Position (in)");
    break;

  case pid_tuner::Controller::Angular:
    setText(objects.pid_chart_y_caption, "Rotation (deg)");
    break;

  case pid_tuner::Controller::Lift:
    setText(objects.pid_chart_y_caption, "Position (deg)");
    break;
  }

  // Update X-axis labels.
  setText(objects.pid_chart_x_start, "0s");

  char buffer[32];

  std::snprintf(buffer, sizeof(buffer), "%.1fs", profile.timeout_ms / 2000.0);
  setText(objects.pid_chart_x_mid, buffer);

  std::snprintf(buffer, sizeof(buffer), "%.1fs", profile.timeout_ms / 1000.0);
  setText(objects.pid_chart_x_end, buffer);
}

void clearChart() {
  auto *chart = objects.pid_chart;

  if (!chart || !actual_series || !target_series)
    return;

  updateAxes();

  lv_chart_set_all_value(chart, actual_series, LV_CHART_POINT_NONE);

  lv_chart_set_all_value(
      chart, target_series,
      pid_tuner::edited().defaults_known
          ? std::lround(pid_tuner::edited().target * chart_scale)
          : LV_CHART_POINT_NONE);

  plotted_samples = 0;

  lv_chart_refresh(chart);
}

void tick() {
  // The driver-control task publishes samples; LVGL only renders them.
  updateChart();
  const char *text = pid_tuner::statusText();
  if (displayed_status != text) {
    setText(objects.pid_status, text);
    displayed_status = text;
  }
}

} // namespace pid_ui

// Native Actions in generated actions.h.
extern "C" {
void action_pid_kp_inc(lv_event_t *) { adjustAndRefresh(Gain::kP, 1); }
void action_pid_kp_dec(lv_event_t *) { adjustAndRefresh(Gain::kP, -1); }
void action_pid_ki_inc(lv_event_t *) { adjustAndRefresh(Gain::kI, 1); }
void action_pid_ki_dec(lv_event_t *) { adjustAndRefresh(Gain::kI, -1); }
void action_pid_kd_inc(lv_event_t *) { adjustAndRefresh(Gain::kD, 1); }
void action_pid_kd_dec(lv_event_t *) { adjustAndRefresh(Gain::kD, -1); }

// For Step, each click cycles to the next value.
void action_pid_increment_changed(lv_event_t *) {
  pid_tuner::cycleIncrement();
  pid_ui::refresh();
}

void action_pid_controller_changed(lv_event_t *) {
  if (!objects.pid_controller)
    return;
  if (pid_tuner::selectController(
          lv_dropdown_get_selected(objects.pid_controller))) {
    pid_ui::clearChart();
  } else {
    // A run owns its controller selection until it finishes.
    lv_dropdown_set_selected(
        objects.pid_controller,
        static_cast<unsigned>(pid_tuner::selectedController()));
  }
  pid_ui::refresh();
}

void action_pid_reset(lv_event_t *) {
  pid_tuner::reset();
  pid_ui::refresh();
}
void action_pid_save(lv_event_t *) {
  pid_tuner::save();
  pid_ui::refresh();
}
void action_pid_stop(lv_event_t *) {
  pid_tuner::requestStop();
  pid_ui::refresh();
}

void action_pid_run(lv_event_t *) {
  if (pid_tuner::requestTest()) {
    pid_ui::clearChart();
  }

  pid_ui::refresh();
}

} // extern "C"
