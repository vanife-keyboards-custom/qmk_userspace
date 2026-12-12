// Copyright 2026 Ivan Melnychuk (@vanife)
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stdbool.h>
#include <stdint.h>

// Returns true when `data` was a live-view subscribe/keepalive (and consumed). A keymap
// that owns the raw HID handler itself defines LIVE_VIEW_DISABLE_RAW_HID_HANDLER and calls this.
bool live_view_handle_command(uint8_t *data, uint8_t length);

// Override in the keymap to report its own toggles in byte 20 of the state packet.
uint8_t live_view_user_flags(void);
