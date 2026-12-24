// SPDX-License-Identifier: MPL-2.0
/* Hello LVGL: an NBT Manager application whose screens are drawn by the NBT
 * App SDK's UI kit (nbt/ui/, LVGL 9) in the manager's look: its brand theme,
 * its language, its controls. The iDrive controller, the touch screen, a USB
 * gamepad, the desktop keyboard and the phone app all end as the same few
 * actions (sdk/docs/ui.md). src/app.cpp holds the screens. */
#include <stdio.h>

#include "app.hpp"
#include "nbt/app/clock.hpp"
#include "nbt/app/companion.hpp"
#include "nbt/app/lifecycle.hpp"
#include "nbt/app/log.hpp"
#include "nbt/ui/phone.hpp"
#include "nbt/ui/window.hpp"

/* src/fonts (make text): the Chinese, Japanese and Korean characters of text/, on
 * the kit's Latin fonts. */
extern "C" const nbt_ui_font_set hello_lvgl_fonts;

namespace {

/* A health check draws every screen once, off screen, so the check covers
 * them; their digests go to the log. */
void draw_all(nbt::ui::Window& window, uint64_t now) {
  hello_lvgl::App app;
  const char* const names[] = {"home", "question", "wait", "dial"};
  for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
    app.home();
    if (i == 1) app.ask();
    if (i == 2) app.load(now);
    if (i == 3) app.open_dial();
    nbt::ui::Page page;
    app.fill(page, now);
    window.show(page, now);
    nbt::app::log_info("page %s %08x", names[i], window.frame().digest());
  }
}

}  // namespace

int main(int argc, char** argv) {
  /* 1. The bridge: NBT Manager's descriptors, the launch mode, the settings,
   * the language and the theme. */
  nbt::app::log_init("hello-lvgl");
  nbt::app::Lifecycle lifecycle;
  const int started = lifecycle.init(argc, argv);
  if (started != 0) return started;
  nbt::app::log_install_crash_handlers();
  hello_lvgl::Config config = hello_lvgl::read_config(lifecycle.settings());
  nbt::app::log_set_debug(config.debug_log);

  /* 2. The window on a user launch; a health check (after an install or an
   * update) only draws, off screen, at the panel's size. */
  nbt::app::log_stage("window");
  nbt::ui::Window window;
  const nbt::ui::WindowConfig look = {"Hello LVGL", 0, 0, false, &hello_lvgl_fonts, 0};
  if (!window.open(lifecycle, look)) return 1;
  if (!window.has_window()) draw_all(window, nbt::app::monotonic_ms());
  nbt::app::log_info("ready, %dx%d, caps %s", window.width(), window.height(), lifecycle.bridge_caps());
  if (!lifecycle.send_ready()) return 1;
  nbt::app::log_stage("running");

  /* The same page on the phone, when NBT Manager grants `companion`. */
  nbt::app::Companion companion;
  if (companion.init()) nbt::app::log_info("phone page on");
  nbt::ui::PhonePage phone(companion);

  /* 3. The loop: input, the heartbeat with the status line and the settings,
   * the page drawn where it changed, then sleep until input comes. */
  hello_lvgl::App app;
  nbt::ui::Page page;
  while (!lifecycle.stopping()) {
    const uint64_t now = nbt::app::monotonic_ms();
    window.poll(now);
    app.fill(page, now);
    for (nbt::ui::NavEvent event; window.next(now, &event);) {
      const nbt::ui::Action action = window.handle(page, event);
      if (!app.act(page, action, now)) {
        nbt::app::log_info("BACK held: closing");
        lifecycle.request_stop();
      }
      app.fill(page, now);
    }
    for (nbt::ui::Action action; companion.available() && phone.next(page, &action);) {
      (void)app.act(page, action, now);
      app.fill(page, now);
    }

    char status[32];
    app.status(status, sizeof(status));
    bool changed = false;
    lifecycle.tick(now, status, &changed);
    if (changed) {
      config = hello_lvgl::read_config(lifecycle.settings());
      nbt::app::log_set_debug(config.debug_log);
      nbt::app::log_info("settings changed: debug log %s", config.debug_log ? "on" : "off");
    }
    (void)lifecycle.consume_show_requested(); /* always on screen: nothing to bring forward */

    window.show(page, now);
    if (companion.available()) (void)phone.show(page, app.screen() == hello_lvgl::App::kDial);
    const unsigned due = app.due_ms(now);
    window.wait(due ? due : 1000);
  }

  /* 4. A clean end: status 0 when asked to stop. */
  nbt::app::log_stage("closing");
  window.close();
  lifecycle.close_fds();
  return 0;
}
