/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#ifndef DUNE_SOSCODEC_H
#define DUNE_SOSCODEC_H

#include "../layoutcheck.h"

#ifndef  _SOS_COMPRESS
#define  _SOS_COMPRESS

struct _SOS_COMPRESS_INFO {
	char       *lpSource;
	char       *lpDest;
	unsigned long dwCompSize;
	unsigned long dwUnCompSize;
	unsigned long dwSampleIndex;
	long          dwPredicted;
	long          dwDifference;
	short         wCodeBuf;
	short         wCode;
	short         wStep;
	short         wIndex;

	unsigned long dwSampleIndex2;
	long          dwPredicted2;
	long          dwDifference2;
	short         wCodeBuf2;
	short         wCode2;
	short         wStep2;
	short         wIndex2;
	short         wBitSize;
	short			  wChannels;
	};

#endif

LAYOUT_CHECK(SOSCompressInfoSizeCheck, sizeof(_SOS_COMPRESS_INFO) == 0x3C);

extern "C" {
	void __cdecl sosCODECInitStream(_SOS_COMPRESS_INFO *state);
	void __cdecl sosGetIndexAndPredicted(_SOS_COMPRESS_INFO *state, unsigned short *index, long *predicted);
	void __cdecl sosSetIndexAndPredicted(_SOS_COMPRESS_INFO *state, unsigned short index, long predicted);
	/// #BUG The return value is undefined for formats other than 16-bit mono.
	unsigned long __cdecl sosCODECDecompressData(_SOS_COMPRESS_INFO *state, unsigned long bytes);

	extern long dwDiffTable[1424];
	extern unsigned short wIndexTable[1424];
	extern unsigned char bNybbleTableLow[256];
	extern unsigned char bNybbleTableHigh[256];
}

#endif
