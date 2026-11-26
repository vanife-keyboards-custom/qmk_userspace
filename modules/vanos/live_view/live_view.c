// Copyright 2026 Ivan Melnychuk (@vanife)
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Live view of the keyboard's state over raw HID, for the kboards viewer (kboards
// docs/VIEWER.md). Our own module, no third-party code: the wire format is a superset
// of KeyPeek's layer-notify module, so the KeyPeek apps keep working with it too.
//
//   host → board  C0 A1        subscribe / keepalive (send ≤ every 3 s)   C0 A0  stop
//   board → host  FF w d… s…   layer state: w = sizeof(layer_state_t), default, layer_state (LE)   [KeyPeek]
//                 F1 r c p     key event: matrix row, col, pressed                             [KeyPeek]
//                 F3 01 …      state (this module; KeyPeek ignores unknown markers):
//                   [2] mods  [3] one-shot mods  [4] locked one-shot mods  [5] weak mods
//                   [6] host LEDs (bit0 Num, bit1 Caps, bit2 Scroll, bit3 Compose, bit4 Kana)
//                   [7] flags (bit0 Caps Word, bit1 one-shot layer active)
//                   [8] w, then default_layer_state and layer_state (LE, w bytes each)
//                   [20] user flags: live_view_user_flags() (keymap-defined; vanos: bit0 one-shot Shift on)
//                 F4 a         action for the viewer app, from the keycodes LV_TOGG (a = 1: show/hide
//                              the viewer) and LV_MODE (a = 2: overlay ⇄ full window). Optional: put
//                              them on a key in the keymap; nothing happens while no viewer listens.
// The state packet is sent on subscribe, on every keepalive (once a second from the viewer)
// and whenever any field changes (polled each scan, at most every LIVE_VIEW_MIN_INTERVAL_MS). A held home-row mod-tap therefore shows as
// "key down, mod not yet active" until QMK decides it is a hold.

#include QMK_KEYBOARD_H
#include "live_view.h"
#include "raw_hid.h"
#include "usb_descriptor.h" // RAW_EPSIZE
#include "timer.h"
#include <string.h>

ASSERT_COMMUNITY_MODULES_MIN_API_VERSION(1, 1, 0);

#ifndef LIVE_VIEW_TIMEOUT_MS
#    define LIVE_VIEW_TIMEOUT_MS 3000
#endif
#ifndef LIVE_VIEW_MIN_INTERVAL_MS
#    define LIVE_VIEW_MIN_INTERVAL_MS 5
#endif

enum { LV_SUBSCRIBE = 0xC0, LV_ON = 0xA1, LV_OFF = 0xA0, LV_LAYER = 0xFF, LV_KEY = 0xF1, LV_STATE = 0xF3, LV_ACTION = 0xF4, LV_VERSION = 1 };

static bool     subscribed = false;
static uint32_t last_ping  = 0;
static uint8_t  last_state[RAW_EPSIZE];
static uint16_t last_sent  = 0;
// Packets are never sent from inside the raw-HID receive handler: there, on the Cheapino
// (RP2040, QMK 0.34), they did not reach the host (seen 2026-11-26 with this module and
// KeyPeek's alike), while VIA's own reply did. The handler only flags; the main loop sends.
static bool pending_layer = false, pending_state = false;

// Keymap-defined state worth showing (settings toggles etc.); 0 unless overridden.
__attribute__((weak)) uint8_t live_view_user_flags(void) {
    return 0;
}

static bool active(void) {
    return subscribed && timer_elapsed32(last_ping) < LIVE_VIEW_TIMEOUT_MS;
}

static void send_layer(layer_state_t state) {
    uint8_t d[RAW_EPSIZE] = {LV_LAYER, sizeof(layer_state_t)};
    memcpy(&d[2], &default_layer_state, sizeof(layer_state_t));
    memcpy(&d[2 + sizeof(layer_state_t)], &state, sizeof(layer_state_t));
    raw_hid_send(d, RAW_EPSIZE);
}

static void build_state(uint8_t *d) {
    memset(d, 0, RAW_EPSIZE);
    d[0] = LV_STATE;
    d[1] = LV_VERSION;
    d[2] = get_mods();
    d[3] = get_oneshot_mods();
    d[4] = get_oneshot_locked_mods();
    d[5] = get_weak_mods();
    d[6] = host_keyboard_led_state().raw;
    uint8_t flags = 0;
#ifdef CAPS_WORD_ENABLE
    if (is_caps_word_on()) flags |= 1;
#endif
#ifndef NO_ACTION_ONESHOT
    if (is_oneshot_layer_active()) flags |= 2;
#endif
    d[7] = flags;
    d[8] = sizeof(layer_state_t);
    memcpy(&d[9], &default_layer_state, sizeof(layer_state_t));
    memcpy(&d[9 + sizeof(layer_state_t)], &layer_state, sizeof(layer_state_t));
    d[20] = live_view_user_flags();
}

static void send_state(bool force) {
    uint8_t d[RAW_EPSIZE];
    build_state(d);
    if (!force && (memcmp(d, last_state, RAW_EPSIZE) == 0 || timer_elapsed(last_sent) < LIVE_VIEW_MIN_INTERVAL_MS)) return;
    memcpy(last_state, d, RAW_EPSIZE);
    last_sent = timer_read();
    raw_hid_send(d, RAW_EPSIZE);
}

bool live_view_handle_command(uint8_t *data, uint8_t length) {
    if (length < 1 || data[0] != LV_SUBSCRIBE) return false;
    bool want = (length < 2) || (data[1] != LV_OFF);
    bool was  = active();
    subscribed = want;
    last_ping  = timer_read32();
    if (want && !was) pending_layer = true;  // KeyPeek-style layer packet on a new subscription
    if (want) pending_state = true;          // every keepalive: one state packet, so a lost one heals within 1 s
    return true;
}

// Raw HID receive has no community-module hook; own the firmware's weak handler
// (as KeyPeek's module does — so the two modules cannot be enabled together).
#if !defined(LIVE_VIEW_DISABLE_RAW_HID_HANDLER)
#    if defined(VIAL_ENABLE)
void raw_hid_receive_kb(uint8_t *data, uint8_t length) {
    if (!live_view_handle_command(data, length)) raw_hid_receive_user(data, length);
}
#    elif defined(VIA_ENABLE)
bool via_command_kb(uint8_t *data, uint8_t length) {
    return live_view_handle_command(data, length);
}
#    endif
#endif

layer_state_t layer_state_set_live_view(layer_state_t state) {
    if (active()) send_layer(state);
    return state;
}

bool process_record_live_view(uint16_t keycode, keyrecord_t *record) {
    if (active()) {
        uint8_t d[RAW_EPSIZE] = {LV_KEY, record->event.key.row, record->event.key.col, record->event.pressed ? 1 : 0};
        raw_hid_send(d, RAW_EPSIZE);
    }
    if (keycode == COMMUNITY_MODULE_LIVE_VIEW_TOGGLE || keycode == COMMUNITY_MODULE_LIVE_VIEW_MODE) {
        if (record->event.pressed && active()) {
            uint8_t d[RAW_EPSIZE] = {LV_ACTION, keycode == COMMUNITY_MODULE_LIVE_VIEW_TOGGLE ? 1 : 2};
            raw_hid_send(d, RAW_EPSIZE);
        }
        return false;
    }
    return true;
}

void housekeeping_task_live_view(void) {
    if (!active()) return;
    if (pending_layer) {
        pending_layer = false;
        send_layer(layer_state);
    }
    if (pending_state) {
        pending_state = false;
        send_state(true);
        return;
    }
    send_state(false);
}
