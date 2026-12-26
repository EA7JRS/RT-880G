// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, WAVE-X+: cold RAM. The SRAM the SoC shares with the modem (0x18000000, 32 KB) holds the microphone's
// samples and the voice codec's tables, which end below 0x18004000; the 12 KB from 0x18004F90 are free (RadioFoundry
// keeps its cold state there, docs/spec/hardware-dm32.md 17.1, and saw a pattern in it stay whole through a restart,
// the start-up and DMR voice both ways). WAVE-X+ puts buffers there that only the main loop uses, to leave the main
// RAM to the stack and to what the interrupts and the audio need.
// The rule: COLD_RAM is for a buffer no interrupt, no audio path and no stack touches, with no initial value (the
// region is cleared at start-up as .bss is, main.c). The linker stops the build if the region overflows.
#pragma once
#include <stdint.h>
#if defined(__cskyabi__)
#define COLD_RAM __attribute__((section(".modem_bss")))
#else
#define COLD_RAM		// (the simulator and the PC tests: ordinary memory)
#endif
// For Tools > Radio check: bytes of the region left over, painted at start-up, and whether they are still as painted
// (0: something wrote where nothing of ours does: the region is not ours alone on this radio)
uint32_t coldram_spare(void);
int coldram_whole(void);
