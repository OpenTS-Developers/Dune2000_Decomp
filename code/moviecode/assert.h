/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#undef assert

extern unsigned gRuntimeAssertionCountLow;
extern unsigned gRuntimeAssertionCountHigh;
extern unsigned gFailedAssertionCount;

void Assert(unsigned condition, const char *file, unsigned line);
void Print_Assert_Totals(void);

#define assert(exp) Assert(exp, __FILE__, __LINE__)
