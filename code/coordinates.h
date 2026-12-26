/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#ifndef DUNE_COORDINATES_H
#define DUNE_COORDINATES_H

#define kMapTilePixelShift 5
#define kMapTilePixels (1 << kMapTilePixelShift)
#define kMapTilePixelMask (kMapTilePixels - 1)
#define kMapTileCenterPixels (kMapTilePixels / 2)
#define kPositionFractionBits 16
#define kPositionOnePixel (1 << kPositionFractionBits)
#define kPositionTileShift (kPositionFractionBits + kMapTilePixelShift)
#define POSITION_TO_TILE(position) ((position) / kPositionOnePixel / kMapTilePixels)
#define TILE_TO_CENTER_PIXEL(tile) ((tile) * kMapTilePixels + kMapTileCenterPixels)
#define kFacingCount 32
#define kDirectionStepsPerPixel 32
#define kFacingMask (kFacingCount - 1)
#define kFacingHalfTurn (kFacingCount / 2)
#define kFacingGridStep (kFacingCount / 8)
#define kFineAngleCount 4096
#define kFineAngleMask (kFineAngleCount - 1)
#define kFineAngleHalfTurn (kFineAngleCount / 2)
#define kFineAnglePerFacing (kFineAngleCount / kFacingCount)
#define kFacingPolynomialFractionBits 15
#define kFacingPolynomialOutputShift 4

#endif
