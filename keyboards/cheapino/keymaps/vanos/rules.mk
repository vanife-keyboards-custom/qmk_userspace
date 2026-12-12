# Copyright 2026 Ivan Melnychuk (@vanife)
# SPDX-License-Identifier: GPL-2.0-or-later
# Based on Miryoku by Manna Harbour — https://github.com/manna-harbour/miryoku

# Wire this keymap to the Miryoku engine (users/manna_harbour_miryoku) without
# duplicating any layout code — same as the BM40/Corne `vanos` keymaps.
# No flash budget concerns: RP2040, 2 MB. The board's single WS2812 (RGBLIGHT)
# stays on; Miryoku's RGB keycodes on the Media layer drive it — but only
# because config.h re-shims them to UG_* (the userspace sends them to RGB Matrix).
USER_NAME = manna_harbour_miryoku

# On-screen viewer (kboards docs/VIEWER.md): VIA lets the viewer read the keymap, raw
# HID carries the live layer/key/mods/Caps Word/host-LED stream from our own module
# modules/vanos/live_view (keymap.json; KeyPeek-compatible wire format). VIA's EEPROM keymap resets to this compiled keymap at every flash.
RAW_ENABLE = yes
VIA_ENABLE = yes
