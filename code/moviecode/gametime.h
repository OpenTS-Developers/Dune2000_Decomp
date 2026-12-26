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

extern unsigned long Get_Game_Time();
extern unsigned long Get_Game_Time_50();

#define MAX_ULONG				0xFFFFFFFF

class GameTimeClass {
	private:
		unsigned long game_start_time;

	public:
		GameTimeClass( void );
		unsigned long Get_Time( void );

};

extern GameTimeClass Game_Time;

#include "../layoutcheck.h"
LAYOUT_CHECK(GameTimeOriginalSize, sizeof(GameTimeClass) == 0x04);
