/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo que usa la emisora de <string.h> y no está en mini.c de WAVE-X+ */
#include <string.h>
#include <stdint.h>
char *strchr(const char *s, int c) { for (;; s++) { if (*s == (char)c) return (char *)(uintptr_t)s; if (!*s) return 0; } }
void *memchr(const void *a, int c, size_t n) { const unsigned char *p = a; for (; n--; p++) if (*p == (unsigned char)c) return (void *)(uintptr_t)p; return 0; }
int strncmp(const char *a, const char *b, size_t n) { for (; n--; a++, b++) { if (*a != *b) return (unsigned char)*a - (unsigned char)*b; if (!*a) return 0; } return 0; }
