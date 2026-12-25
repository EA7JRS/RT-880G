/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* En la radio no hay biblioteca de C: las pocas funciones que se usan están en mini.c. */
#pragma once
#include "mini.h"
#include <stddef.h>
char *strchr(const char *s, int c);
void *memchr(const void *s, int c, size_t n);
int strncmp(const char *a, const char *b, size_t n);
