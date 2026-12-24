<!-- SPDX-License-Identifier: MPL-2.0 -->
# Hello LVGL

<p align="center"><img src="docs/hello-lvgl.webp" alt="Hello LVGL, animated: a counter counted, a dial turned, a wait and a question in NBT Manager's look" width="720"></p>

Screens in NBT Manager's look with the SDK's UI kit
([`nbt/ui/`](https://github.com/NBTFoundry/sdk/blob/main/docs/ui.md), on
[LVGL](https://lvgl.io)): the manager's brand theme (BMW, MINI, Supra), its
language, its controls, the same page on the phone. Build and forms: the
[repository's README](../README.md).

| Screen | Shows |
| --- | --- |
| Home | A menu: a counter, the dial, a wait, a question |
| Dial | A page of the application's own drawing: LVGL widgets in the theme's colours |
| Load something | A wait with its progress and Cancel, then a notice |
| Ask a question | A question with Yes and No |

`src/app.cpp` fills a page from the application's state each frame and acts
on what the driver did; the kit draws only what changed and sleeps until
input comes. `src/main.cpp` is the loop.

## Controls

The kit's, as every application's:

| Action | iDrive controller | Pad (Xbox / DualShock) | Touch | Desktop |
| --- | --- | --- | --- | --- |
| Choose | Turn, tilt | D-pad, stick | Drag | Arrows |
| Open, answer | Push | A / Cross | Tap | Return |
| Back | BACK | B / Circle | Swipe right | Backspace |
| Quit | BACK, long hold | | | Escape |

On the dial page, turning changes the value.

## Texts

`text/<code>.txt` in NBT Manager's languages. `make text` generates
`src/text.*` and the Chinese, Japanese and Korean characters' fonts in `src/fonts`
(the SDK's `tools/ui_text.py`, `tools/make_ui_fonts.py --kit-latin`; Noto
Sans CJK from a distribution's `fonts-noto-cjk`); `make test` fails while
they are stale. The kit's own words (OK, Cancel, Loading) need no catalog.
The status line stays ASCII: NBT Manager shows 24 printable ASCII
characters there.

## Settings

| Setting | Choices | Default |
| --- | --- | --- |
| Debug log | off, on | off |

The look and the language are NBT Manager's, never the application's.

## Layout

| Path | Contents |
| --- | --- |
| `src/main.cpp` | The bridge, the window, the phone page, the loop |
| `src/app.*` | The screens: pages from the state, actions, the dial's drawing |
| `text/`, `src/text.*`, `src/fonts/` | The texts; generated from them (`make text`) |
| `tests/` | Launch, package and notice tests (`test_hello_lvgl.py`) |
| `release/` | The package description (`package.args`; `native.args` for the native form) |
| `docs/` | The animation above (`make anim`) |
