/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_ERROR_H
#define DUNE_ERROR_H

#include "always.h"

#define kWarningBufferBytes 800

extern ch gWarningTitleBuffer[kWarningBufferBytes];
extern ch gWarningMessageBuffer[kWarningBufferBytes];
extern bf gDebugWarningVisible;
extern ch gFileErrorBuffer[200];
extern u4 gDirectDrawFlags;

void DebugFatal(const ch *title, const ch *format, ...);
void DebugWarning(const ch *title, const ch *format, ...);

#endif
