/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo único que el compilador puede pedir por su cuenta. */
#include <stddef.h>
void *memcpy(void *d, const void *s, size_t n)
{ char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, size_t n)
{ char *a = d; while (n--) *a++ = (char)c; return d; }
