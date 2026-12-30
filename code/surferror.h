/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_SURFERROR_H
#define DUNE_SURFERROR_H

#include "always.h"

const ch *DirectDrawErrorString(HRESULT result);
const ch *DirectDrawErrorString(LONG result);

#endif
