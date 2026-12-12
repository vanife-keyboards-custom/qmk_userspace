// Copyright 2026 Ivan Melnychuk (@vanife)
// SPDX-License-Identifier: GPL-2.0-or-later
// Based on Miryoku by Manna Harbour — https://github.com/manna-harbour/miryoku

// No layers here: the keymap comes from the Miryoku engine
// (users/manna_harbour_miryoku/manna_harbour_miryoku.c, wired via USER_NAME in
// rules.mk). This file exists only to carry the shared CHORDAL_HOLD handedness map,
// which must live in a .c and uses this board's LAYOUT_miryoku from config.h.

#include QMK_KEYBOARD_H
// The encoder push sits in LAYOUT_miryoku's expansion; in the handedness map it must
// be a hand character, not a keycode (see ../manna_harbour_miryoku/config.h).
// ⚠ Restore it right after: QMK compiles the Miryoku keymaps[] in this same
// translation unit, AFTER this file (keymap_introspection.c includes keymap.c,
// then manna_harbour_miryoku.c). A leaked '*' (0x2A) made the push KC_BSPC on
// every layer — verified in the 2026-10-29 builds' keymaps[] dump.
#pragma push_macro("CHEAPINO_ENCODER_PUSH")
#undef CHEAPINO_ENCODER_PUSH
#define CHEAPINO_ENCODER_PUSH '*'
#include "vanos_chordal_hold.h"
#pragma pop_macro("CHEAPINO_ENCODER_PUSH")
#include "vanos_thumb_hold.h"      // thumb tap-hold behaviour (Flow Tap exemption)
#include "vanos_permissive_hold.h" // per-key Permissive Hold (bug 001: word-initial `la`)
#include "vanos_oneshot_shift.h"   // Del•Fun thumb tap → one-shot Shift / Caps Word (vanos_oneshot_layers.h)
#include "vanos_status.h"          // typing-state indicators (one-shot, Caps Word, Media, mods) — switches in config.h
#include "vanos_encoder.h"         // layer-aware knob + push, status LED, pomodoro (owns process_record_user)
// DISABLED ON OS LEVEL — Caps Lock is remapped away by the desktop, so the firmware
// fix has no observable effect on this machine. Hyprland ships `kb_options =
// compose:caps` (~/.local/share/omarchy/default/hypr/input.conf:6), which XKB turns
// into Multi_key: KC_CAPS never reaches an application as Caps Lock. Re-enable this
// include the moment Compose moves off Caps Lock. See docs/UNIFIED-LAYOUT.md §2.
//#include "vanos_caps_lock.h"    // Shift + CapsWord key -> Caps Lock (upstream override is dead)

// On-screen viewer (modules/vanos/live_view): report the saved one-shot Shift switch
// (VANOS_OSSFT_TOGG, kept in EEPROM) so the viewer shows whether the Del•Fun thumb tap
// is one-shot Shift or plain Del.
uint8_t live_view_user_flags(void) {
    return vanos_oneshot_shift_enabled() ? 1 : 0;
}
