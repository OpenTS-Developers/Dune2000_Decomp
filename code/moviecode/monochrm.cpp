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
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "monochrm.h"
#include "westwood.h"

typedef struct
{
	 char ch;
	 char attr;
} CA;

#define CCOLMAX         80
#define CROWMAX       	25

#define ESC             27
#define BELL            7
#define DEFATTR       	0x07
#define CA_SPACE        ((DEFATTR << 8) | ' ')

#define PCA(row, col)   (0xB0000 + ( (((row+0)*CCOLMAX)+col) * sizeof(CA)))

static void Monochrome_Output( char *string );
static void CACopy( CA *pcaDst, CA *pcaSrc, int cca );
static void CAFill( CA *pcaDst, int cca, int ca );

// 0x004F0EA4
int rowCur = 0;
// 0x004F0EA8
int colCur = 0;

// 0x004F0EAC
BOOL fMonoOpen = FALSE;
// 0x004D92C0
HANDLE fMonoHandle = INVALID_HANDLE_VALUE;

// 0x004030D0
void Debug_Printf( char *format_string, ... )
{
	va_list ap;
	int arg[ 10 ] = { 0 };
	char output_string[ 255 ];

	if ( fMonoOpen == FALSE ) {
		return;
	}

	va_start( ap, format_string );
	for ( int i = 0; i < 10; i ++ ) {
		arg[ i ] = va_arg( ap, int );
	}
	va_end( ap );

	sprintf( (char *) output_string,
				(char *) format_string,
				arg[ 0 ],
				arg[ 1 ],
				arg[ 2 ],
				arg[ 3 ],
				arg[ 4 ],
				arg[ 5 ],
				arg[ 6 ],
				arg[ 7 ],
				arg[ 8 ],
				arg[ 9 ] );

	Debug_Mono_Message( (char *) output_string );
}

// FORCED: stands in for a function the linker dropped
void Debug_Mono_Open( void )
{
	fMonoHandle = CreateFile( "\\\\.\\MONO", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL );
	fMonoOpen = TRUE;
}

// FORCED: stands in for a function the linker dropped
void Debug_Mono_Close( void )
{
	if ( fMonoOpen ) {
		CloseHandle( fMonoHandle );
		fMonoOpen = FALSE;
	}
}

// 0x00403170
void Debug_Mono_Message( char *message )
{
	if ( fMonoOpen == FALSE ) {
		return;
	}

	char *temp_string;
	char *temp_null_position;
	char temp_char;
	int length_left;

	length_left = strlen( message );
	temp_null_position = message;
	while ( length_left > CCOLMAX ) {
		temp_string = temp_null_position;
		temp_null_position += CCOLMAX;
		temp_char = *temp_null_position;
		temp_null_position[ 0 ] = '\0';

		Monochrome_Output( temp_string );

		*temp_null_position = temp_char;
		length_left -= CCOLMAX;
	}
	temp_string = temp_null_position;

	Monochrome_Output( temp_string );
}

// 0x004031D0
static void Monochrome_Output( char *string )
{
	if ( fMonoOpen == FALSE ) {
		return;
	}

	DWORD temp;
	if ( fMonoHandle != INVALID_HANDLE_VALUE ) {
		WriteFile( fMonoHandle, string, strlen( string ), &temp, NULL );
		return;
	}

	 CA *pca;
	 char ch;
	 // 0x004F0EB0
	 static int _initialized = FALSE;

	 pca = (CA *) PCA(rowCur, colCur);

	 if ( ! _initialized ) {
		  CAFill( (CA *) PCA(0, 0),
					 (CCOLMAX * CROWMAX),
					 CA_SPACE );
		  colCur = 0;
		  rowCur = 0;
		  _initialized = TRUE;
	 }

	 while ( TRUE ) {

		ch = *string++;
		if ( ! ch ) {
			break;
		}

		switch (ch) {

		  case '\b':
				if (colCur > 0)
				{
					 colCur--;
					 pca--;
					 pca->ch = ' ';
					 pca->attr = DEFATTR;
				}
				break;

//		  case BELL:
//				MessageBeep(0);
//				break;

		  case '\t':
				pca    += 8 - colCur % 8;
				colCur += 8 - colCur % 8;
				break;

		  case '\r':
				colCur = 0;
				pca = (CA *) PCA(rowCur, colCur);
				break;

		  default:
				pca->ch = ch;
				pca->attr = DEFATTR;
				pca++;
				colCur++;

				if (colCur < CCOLMAX)
					 break;

		  case '\n':
				colCur = 0;
				rowCur++;

				if (rowCur >= CROWMAX)
				{
					 CACopy( (CA *) PCA(0, 0), (CA *) PCA(1, 0), CCOLMAX * (CROWMAX - 1));
					 CAFill( (CA *) PCA(CROWMAX - 1, 0), CCOLMAX, CA_SPACE);
					 rowCur = CROWMAX - 1;
				}

				pca = (CA *) PCA(rowCur, colCur);
				break;

		  case ESC:

				if (string[1] == '[' && string[2] == '2' && string[3] == 'J')
				{
					 CAFill( (CA *)PCA(0,0), CCOLMAX * CROWMAX, CA_SPACE);
					 rowCur = colCur = 0;
					 string += 3;
				}
		  }
	 }
}

// 0x00403400
static void CACopy( CA *pcaDst, CA *pcaSrc, int cca )
{
	int i;

	for ( i = 0; i < cca; i ++ ) {
		*pcaDst = *pcaSrc;
		pcaDst ++;
		pcaSrc ++;
	}
}

// 0x00403430
static void CAFill( CA *pcaDst, int cca, int ca )
{
	int i;

	for ( i = 0; i < cca; i ++ ) {
		memcpy( pcaDst, &ca, sizeof( int ) );
		pcaDst ++;
	}
}

// 0x004F0EB4 Cleared in the CUIManager constructor; never read.
unsigned char gUIUnknown004F0EB4 = 0;
