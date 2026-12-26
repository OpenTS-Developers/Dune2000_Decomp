/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_LAYOUTCHECK_H
#define DUNE_LAYOUTCHECK_H

#ifdef DUNE_LAYOUT_CHECKS
#define LAYOUT_CHECK(name, condition) typedef char name[(condition) ? 1 : -1]
#else
#define LAYOUT_CHECK(name, condition)
#endif

#endif
