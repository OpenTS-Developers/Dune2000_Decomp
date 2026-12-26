;******************************************************************************
;*                               O P E N  T S
;******************************************************************************
;* SPDX-License-Identifier: GPL-3.0-or-later
;* Copyright 2025 Electronic Arts Inc.
;* Copyright 2026 OpenTS contributors
;*
;* Contains material derived from Electronic Arts source code.
;* Modified by OpenTS contributors, 2026.
;* EA's GPLv3 Section 7 additional terms and supplemental warranty
;* disclaimers apply; see LICENSE.md.
;******************************************************************************

OPTIMAL_BYTE_COPY	equ	14

STRUC GraphicViewPort
GVPOffset		DD		?
GVPWidth			DD		?
GVPHeight		DD		?
GVPXAdd			DD		?
GVPXPos			DD		?
GVPYPos			DD		?
GVPPitch		dd		?
GVPBuffPtr		DD		?
ENDS
