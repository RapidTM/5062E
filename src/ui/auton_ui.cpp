#include "ui/auton_ui.hpp"
#include "comp.hpp"
#include "generated/actions.h"
#include "generated/screens.h"
#include "ui/logic/auton_selector.hpp"
#include <string>

namespace {
std::size_t preview_routine = 0; // Accessed only from the LVGL/UI task.
bool previous_attempt_locked = false;
bool initialized =
    false; // Safeguard to prevent execution before ui initialization

void refresh() {
  const auto table = auton_selector::routines();
  if (!initialized || table.count == 0)
    return; // End if before initialization or table is empty

  const auto confirmed = auton_selector::selected();
  if (preview_routine >= table.count)
    preview_routine = 0; // Reset preview index if invalid
  if (confirmed >= table.count)
    return; // End if confirmed index is invalid

  const bool locked = robot::notClearedToMove();

  // Edit ui for the preview and confirmation
  lv_label_set_text(objects.auton_description,
                    table.data[preview_routine].description);
  lv_label_set_text(objects.auton_selected, table.data[confirmed].name);
  lv_label_set_text(objects.auton_status,
                    locked ? "Locked - competition enabled"
                    : preview_routine == confirmed ? "Confirmed - ready"
                                                   : "Unconfirmed selection");
  if (locked)
    lv_obj_add_state(objects.auton_routine, LV_STATE_DISABLED);
  else
    lv_obj_remove_state(objects.auton_routine, LV_STATE_DISABLED);
  if (locked || preview_routine == confirmed)
    lv_obj_add_state(objects.auton_confirm_button, LV_STATE_DISABLED);
  else
    lv_obj_remove_state(objects.auton_confirm_button, LV_STATE_DISABLED);
  previous_attempt_locked = locked;
}
} // namespace

namespace auton_ui {
void init() {
  if (!objects.auton_routine || !objects.auton_description ||
      !objects.auton_selected || !objects.auton_status ||
      !objects.auton_confirm_button)
    return; // End if objects don't exist

  const auto table = auton_selector::routines();
  if (table.count == 0)
    return;
  std::string options;
  for (std::size_t i = 0; i < table.count; ++i) {
    if (i)
      options += '\n';
    options += table.data[i].name;
  }
  lv_obj_set_style_color_filter_opa(objects.auton_confirm_button, LV_OPA_0,
                                    LV_STATE_DISABLED);
  lv_dropdown_set_options(objects.auton_routine,
                          options.c_str()); // LVGL copies options.
  preview_routine = auton_selector::selected();
  lv_dropdown_set_selected(objects.auton_routine, preview_routine);
  initialized = true;
  refresh();
}

void tick() {
  if (!initialized)
    return;
  const bool locked = robot::notClearedToMove();
  if (locked == previous_attempt_locked)
    return;
  if (locked) {
    lv_dropdown_close(objects.auton_routine);
    preview_routine = auton_selector::selected();
    lv_dropdown_set_selected(objects.auton_routine, preview_routine);
  }
  refresh();
}

void updateTabviewTheme() {
  lv_obj_t *bar = lv_tabview_get_tab_bar(objects.tabview);

  const lv_color_t accent =
      lv_color_hex(theme_colors[active_theme_index][COLOR_ID_PRIM]);

  for (uint32_t i = 0; i < lv_obj_get_child_count(bar); i++) {
    lv_obj_t *btn = lv_obj_get_child(bar, i);

    lv_obj_set_style_bg_color(btn, accent, LV_STATE_CHECKED);
  }
}
} // namespace auton_ui

extern "C" {
void action_auton_routine_changed(lv_event_t *) {
  if (!initialized)
    return;
  if (robot::notClearedToMove()) {
    preview_routine = auton_selector::selected();
    lv_dropdown_set_selected(objects.auton_routine, preview_routine);
  } else {
    preview_routine = lv_dropdown_get_selected(objects.auton_routine);
  }
  refresh();
}

void action_auton_confirm(lv_event_t *) {
  if (!initialized)
    return;
  if (!auton_selector::confirm(preview_routine)) {
    preview_routine = auton_selector::selected();
    lv_dropdown_set_selected(objects.auton_routine, preview_routine);
  }
  refresh();
}

void action_auton_color_changed(lv_event_t *e) {
  change_color_theme(active_theme_index == THEME_ID_RED ? THEME_ID_BLUE
                                                        : THEME_ID_RED);

  auton_ui::updateTabviewTheme();
  lv_obj_report_style_change(nullptr);
}

void action_auton_side_changed(lv_event_t *) {}
}
