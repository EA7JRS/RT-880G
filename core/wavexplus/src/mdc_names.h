// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the name of an MDC-1200 operation, for the decoder screen.
// Codes as other free decoders list them (the notes in mdc1200.h of the UV-K5 custom firmware, the MDC pages of
// AllStarLink and of PortaPack Mayhem); Motorola does not publish the table, so what is not in it shows as
// "op XX/YY" and nothing is hidden. Two-codeword calls (call alert, selective call) show the first codeword.
#ifndef MDC_NAMES_H
#define MDC_NAMES_H
#include <stdint.h>

static inline char *mdc_put(char *p, const char *s) { while (*s) *p++ = *s++; return p; }
static inline char *mdc_hex(char *p, uint8_t v) { static const char hx[] = "0123456789ABCDEF"; *p++ = hx[v >> 4]; *p++ = hx[v & 15]; return p; }

// out: at most 12 characters and the 0
static inline void mdc_name(uint8_t op, uint8_t arg, char out[13])
{
	char *p = out;
	const char *s = 0;
	switch (op) {
	case 0x00: s = "Emergency"; break;
	case 0x20: s = "Emerg. ack"; break;
	case 0x01: s = arg & 0x80 ? "PTT start" : "PTT end"; break;
	case 0x11: s = "Monitor"; break;
	case 0x22: s = "Status req"; break;
	case 0x2B: s = arg == 0x0C ? "Enable" : arg == 0x00 ? "Disable" : 0; break;
	case 0x35: s = "Call alert"; break;
	case 0x63: s = "Radio check"; break;
	case 0x30: s = "Check ack"; break;
	case 0x46: p = mdc_put(p, "Status "); p = mdc_hex(p, arg); *p = 0; return;
	case 0x47: p = mdc_put(p, "Message "); p = mdc_hex(p, arg); *p = 0; return;
	}
	if (s) { p = mdc_put(p, s); *p = 0; return; }
	p = mdc_put(p, "op "); p = mdc_hex(p, op); *p++ = '/'; p = mdc_hex(p, arg); *p = 0;
}
#endif
