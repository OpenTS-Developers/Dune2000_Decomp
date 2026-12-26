/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_MEMORY_H
#define DUNE_MEMORY_H

#include "always.h"

void MemoryInit(void);
void *MemoryAlloc(s4 size, const ch *name);
void MemoryFree(void *ptr);
void MemoryDeinit(void);

#endif
