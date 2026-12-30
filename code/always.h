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

#ifndef DUNE_PATCH
#error Define the release to build, such as DUNE_PATCH=106.
#endif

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

// 1.02 compares these values unsigned. 1.03 made them signed throughout.
#if DUNE_PATCH <= 102
#define us4 u4
#else
#define us4 s4
#endif

#define ARRAY_SIZE(a) (sizeof(a) / sizeof(a[0]))

/*
 * The Random and assert calls record the file and line of the call, so #line gives them the place in the original source. #line does not
 * join strings: SOURCE_FILE makes the directory and the file name one string. SOURCE_LINE takes the line of each release, oldest first.
 */
#ifdef DUNE_US
#define SOURCE_PATH D:\\MyProjects\\July\\code
#else
#define SOURCE_PATH C:\\MsDev\\Projects\\July2000\\code
#endif
#if DUNE_PATCH > 103
#define SOURCE_LINE(line102, line103, line106) line106
#elif DUNE_PATCH == 103
#define SOURCE_LINE(line102, line103, line106) line103
#else
#define SOURCE_LINE(line102, line103, line106) line102
#endif
#define SOURCE_STRING(path) #path
#define SOURCE_NAME(path) SOURCE_STRING(path)
#define SOURCE_FILE(name) SOURCE_NAME(SOURCE_PATH\\name)

#endif
