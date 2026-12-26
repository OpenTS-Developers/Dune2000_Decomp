/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_ALWAYS_H
#define DUNE_ALWAYS_H

#include <windows.h>
#include <stddef.h>
#include "layoutcheck.h"

typedef signed char s1;
typedef signed short s2;
typedef signed int s4;
typedef unsigned char u1;
typedef unsigned short u2;
typedef unsigned int u4;
typedef unsigned char bf;
typedef char ch;

#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))

#endif
