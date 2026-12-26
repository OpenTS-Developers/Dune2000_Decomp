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

#include <windows.h>
#include "gametime.h"

// 0x004F0E9C
GameTimeClass Game_Time;

// 0x00402860
GameTimeClass::GameTimeClass( void )
{
	game_start_time = timeGetTime();
}

// 0x00402870
unsigned long GameTimeClass::Get_Time( void )
{
	unsigned long curr_windows_time;
	unsigned long game_time;

	curr_windows_time = timeGetTime();
	if ( curr_windows_time <= game_start_time ) {

		game_time = MAX_ULONG - game_start_time + curr_windows_time;
	}
	else {
   		game_time = curr_windows_time - game_start_time;
	}
	return( game_time );
}

// 0x00402890
unsigned long Get_Game_Time( void )
{
	return( Game_Time.Get_Time() );
}

// 0x004028A0
unsigned long Get_Game_Time_50( void )
{
	return( 3 * Game_Time.Get_Time() / 50 );
}
