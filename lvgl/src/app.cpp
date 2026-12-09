// SPDX-License-Identifier: MPL-2.0
#include "app.hpp"

#include <stdio.h>
#include <string.h>

#include "lvgl.h"
#include "nbt/app/log.hpp"
#include "nbt/ui/draw.hpp"
#include "nbt/ui/kit_text.hpp"
#include "nbt/ui/renderer.hpp"
#include "text.hpp"

namespace hello_lvgl {

namespace {

using nbt::ui::kit::word;

/* The dial page's own drawing, made of LVGL widgets in the theme's colours:
 * an arc filled to the value, the value in the middle. The kit calls it
 * when the page changed (Custom::key), inside the box `where` gives. */
int draw_dial(void* context, const nbt::ui::DrawContext& where) {
  const App& app = *static_cast<const App*>(context);
  const int32_t height = where.bottom - where.top;
  const int32_t side = height - nbt::ui::draw::px(8);
  lv_obj_t* arc = lv_arc_create(where.screen);
  if (!arc) return -1;
  lv_obj_remove_style_all(arc);  // the kit's look, not LVGL's theme
  lv_obj_set_size(arc, side, side);
  lv_obj_set_pos(arc, (where.left + where.right - side) / 2, where.top);
  lv_arc_set_bg_angles(arc, 135, 45);
  lv_arc_set_range(arc, 0, 100);
  lv_arc_set_value(arc, app.dial());
  const lv_part_t parts[] = {LV_PART_MAIN, LV_PART_INDICATOR};
  for (size_t i = 0; i < 2; ++i) {
    lv_obj_set_style_arc_width(arc, nbt::ui::draw::px(10), parts[i]);
    lv_obj_set_style_arc_color(arc, lv_color_hex(i ? where.colors.accent : where.colors.track),
                               parts[i]);
    lv_obj_set_style_arc_opa(arc, LV_OPA_COVER, parts[i]);
    lv_obj_set_style_arc_rounded(arc, true, parts[i]);
  }
  char value[8];
  snprintf(value, sizeof(value), "%d", app.dial());
  lv_obj_t* label = lv_label_create(arc);
  if (!label) return -1;
  lv_label_set_text(label, value);
  lv_obj_set_style_text_font(label, where.fonts.code, 0);
  lv_obj_set_style_text_color(label, lv_color_hex(where.colors.foreground), 0);
  lv_obj_center(label);
  return 0;
}

}  // namespace

Config read_config(const nbt::app::Settings& settings) {
  Config config;
  config.debug_log = !strcmp(settings.get("debug_log", "off"), "on");
  return config;
}

App::App()
    : screen_(kHome), dialog_(kNoDialog), counter_(0), dial_(kStartValue), load_start_(0),
      notice_until_(0), notice_(NULL) {
  focus_[kHome] = focus_[kDial] = 0;
  drawing_.draw = &draw_dial;
  drawing_.hit = NULL;
  drawing_.context = this;
  drawing_.key = 0;
}

void App::load(uint64_t now_ms) {
  box_ = nbt::ui::Dialog();
  box_.focus = 0;
  dialog_ = kWait;
  load_start_ = now_ms;
}

void App::notice(const char* text, uint64_t now_ms) {
  notice_ = text;
  notice_until_ = now_ms + 2000;
}

void App::fill(nbt::ui::Page& page, uint64_t now_ms) {
  page = nbt::ui::Page();
  if (dialog_ == kWait && now_ms - load_start_ >= kLoadMs) {
    dialog_ = kNoDialog;
    notice(tr(T_LOADED), now_ms);
    nbt::app::log_info("loaded");
  }
  page.toast = notice_ && now_ms < notice_until_ ? notice_ : NULL;
  snprintf(counter_text_, sizeof(counter_text_), "%d", counter_);
  snprintf(dial_text_, sizeof(dial_text_), "%d", dial_);
  if (screen_ == kHome) {
    page.title = tr(T_TITLE);
    menu_.clear();
    menu_.add(tr(T_COUNTER), nbt::ui::kItemEntry, counter_text_);
    menu_.add(tr(T_DIAL), nbt::ui::kItemEntry, dial_text_);
    menu_.add(tr(T_LOAD));
    menu_.add(tr(T_ASK));
    page.items = &menu_;
    page.focus = focus_[kHome];
    page.hint = word(nbt::ui::kit::K_HOLD_BACK_HINT);
  } else {
    page.title = tr(T_DIAL);
    nbt::ui::textf(line_, sizeof(line_), tr(T_VALUE), dial_text_);
    page.add_line(line_);
    drawing_.key = static_cast<uint32_t>(dial_);
    page.custom = &drawing_;
    page.hint = tr(T_DIAL_HINT);
  }
  if (dialog_ == kQuestion) {
    box_.title = tr(T_RESET_QUESTION);
    box_.text = tr(T_RESET_TEXT);
    box_.items[0] = word(nbt::ui::kit::K_YES);
    box_.items[1] = word(nbt::ui::kit::K_NO);
    box_.item_count = 2;
    page.dialog = &box_;
  } else if (dialog_ == kWait) {
    const uint64_t spent = now_ms - load_start_;
    char step[8], steps[8];
    snprintf(step, sizeof(step), "%u", static_cast<unsigned>(spent * kLoadSteps / kLoadMs + 1));
    snprintf(steps, sizeof(steps), "%d", kLoadSteps);
    nbt::ui::textf(step_, sizeof(step_), tr(T_STEP), step, steps);
    box_.title = word(nbt::ui::kit::K_LOADING);
    box_.text = step_;
    box_.progress = static_cast<int>(spent * 100 / kLoadMs);
    box_.items[0] = word(nbt::ui::kit::K_CANCEL);
    box_.item_count = 1;
    page.dialog = &box_;
  }
}

bool App::act(const nbt::ui::Page& page, const nbt::ui::Action& action, uint64_t now_ms) {
  focus_[screen_] = page.focus;
  switch (action.kind) {
    case nbt::ui::Action::kQuit:
      return false;
    case nbt::ui::Action::kChoose:
      if (screen_ != kHome) break;
      if (action.index == kItemCounter) {
        ++counter_;
        nbt::app::log_info("counter %d", counter_);
      } else if (action.index == kItemDial) {
        screen_ = kDial;
      } else if (action.index == kItemLoad) {
        load(now_ms);
      } else if (action.index == kItemAsk) {
        box_ = nbt::ui::Dialog();
        box_.focus = 1;  // No: the answer that changes nothing first
        dialog_ = kQuestion;
      }
      break;
    case nbt::ui::Action::kAnswer:
      if (dialog_ == kQuestion && action.index == 0) {
        counter_ = 0;
        notice(tr(T_RESET_DONE), now_ms);
        nbt::app::log_info("reset");
      } else if (dialog_ == kWait) {
        nbt::app::log_info("load cancelled");
      }
      dialog_ = kNoDialog;
      break;
    case nbt::ui::Action::kDismiss:
      if (dialog_ == kWait) nbt::app::log_info("load cancelled");
      dialog_ = kNoDialog;
      break;
    case nbt::ui::Action::kBack:
      screen_ = kHome;
      break;
    case nbt::ui::Action::kOther: {
      // The dial page has nothing to focus: every turn and tilt is the dial's.
      if (screen_ != kDial) break;
      const nbt::ui::NavKey key = action.event.key;
      const int step = key == nbt::ui::kNavNext || key == nbt::ui::kNavRight || key == nbt::ui::kNavUp ? 1
                       : key == nbt::ui::kNavPrev || key == nbt::ui::kNavLeft || key == nbt::ui::kNavDown ? -1
                                                                                                  : 0;
      const int value = dial_ + step;
      if (step && value >= 0 && value <= 100) {
        dial_ = value;
        nbt::app::log_debug("dial %d", dial_);
      }
      break;
    }
    default:
      break;
  }
  return true;
}

unsigned App::due_ms(uint64_t now_ms) const {
  if (dialog_ == kWait) return 100;  // the bar moves on
  if (notice_ && now_ms < notice_until_) return static_cast<unsigned>(notice_until_ - now_ms);
  return 0;
}

void App::status(char* out, size_t size) const {
  snprintf(out, size, "Counter %d", counter_);  // ASCII: not a catalog text
}

}  // namespace hello_lvgl
