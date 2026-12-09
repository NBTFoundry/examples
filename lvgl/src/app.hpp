// SPDX-License-Identifier: MPL-2.0
/* Hello LVGL's screens, in NBT Manager's look with the SDK's UI kit
 * (nbt/ui/, sdk/docs/ui.md): a menu, a page of the application's own
 * drawing made of LVGL widgets, a wait with its progress, a question and a
 * notice. The application's state decides what each page shows: fill()
 * builds the page from it every frame, act() changes it from what the
 * driver did, on the car or on the phone. Replace them with the
 * application's own. */
#ifndef HELLO_LVGL_APP_HPP
#define HELLO_LVGL_APP_HPP

#include <stddef.h>
#include <stdint.h>

#include "nbt/app/settings.hpp"
#include "nbt/ui/nav.hpp"
#include "nbt/ui/page.hpp"

namespace hello_lvgl {

/* The settings of release/package.args as the application uses them. */
struct Config {
  bool debug_log;
};

/* A value the package does not list counts as the setting's default. */
Config read_config(const nbt::app::Settings& settings);

class App {
 public:
  enum Screen { kHome, kDial };
  enum Item { kItemCounter, kItemDial, kItemLoad, kItemAsk, kItems };
  enum { kStartValue = 50, kLoadMs = 3000, kLoadSteps = 3 };

  App();

  /* `page` as the state shows it at `now_ms`. */
  void fill(nbt::ui::Page& page, uint64_t now_ms);
  /* What `action` on `page` (as filled) does. False when it asks to quit. */
  bool act(const nbt::ui::Page& page, const nbt::ui::Action& action, uint64_t now_ms);
  /* How soon the page changes by itself (a wait, a notice ending), in ms; 0:
   * not by itself. */
  unsigned due_ms(uint64_t now_ms) const;

  /* For a health check: each screen and dialog drawn once. */
  void open_dial() { screen_ = kDial; }
  void ask() { dialog_ = kQuestion; }
  void load(uint64_t now_ms);
  void home() { screen_ = kHome; dialog_ = kNoDialog; }

  Screen screen() const { return screen_; }
  int counter() const { return counter_; }
  int dial() const { return dial_; }
  /* The status line NBT Manager and the phone show: at most 24 printable
   * ASCII characters, so in no language of its own. */
  void status(char* out, size_t size) const;

 private:
  App(const App&);
  App& operator=(const App&);

  enum DialogKind { kNoDialog, kQuestion, kWait };
  void notice(const char* text, uint64_t now_ms);

  Screen screen_;
  DialogKind dialog_;
  size_t focus_[2];
  int counter_, dial_;
  uint64_t load_start_, notice_until_;
  const char* notice_;
  nbt::ui::ItemList<kItems> menu_;
  nbt::ui::Dialog box_;
  nbt::ui::Custom drawing_;
  char counter_text_[16], dial_text_[16], line_[64], step_[64];
};

}  // namespace hello_lvgl

#endif  // HELLO_LVGL_APP_HPP
