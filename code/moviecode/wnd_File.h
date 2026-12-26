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

#pragma once

#ifndef WND_FILE_H
#define WND_FILE_H

#include <windows.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <ctype.h>
#include <stdlib.h>
#include "assert.h"
#include "../layoutcheck.h"

#define BOOL						int
#define ASSERT(x)  		assert(x)
#define VERIFY(X)		assert(X)

#define SUPPORT_STREAMS				TRUE
#define SUPPORT_HANDLES				FALSE

#define MODE_READ_ONLY				0
#define MODE_WRITE_ONLY				1
#define MODE_READ_AND_WRITE			2

#define MODE_WRITE_TRUNCATE			MODE_WRITE_ONLY
#define MODE_WRITE_APPEND			3
#define MODE_WRITE_UPDATE 			4

#define SEEK_SET				 	0
#define SEEK_CUR				 	1
#define SEEK_END				 	2

// #define INVALID_FILE_HANDLE		-1
#define INVALID_FILE_HANDLE			INVALID_HANDLE_VALUE
#define MAX_PATH_SIZE				_MAX_PATH


#define STRING_IT(a) #a
#define TOKEN_IT(a) STRING_IT(,##a)
#define MESSAGE(a) message (__FILE__ "(" TOKEN_IT(__LINE__) ") : " a)

//#pragma MESSAGE("What does it do?")


#ifdef _DEBUG
void __cdecl Msg( int line, char *file, char *fmt, ... );
void __cdecl Msg( int line, char *filename, wchar_t *fmt, unsigned int codepage=1252, ... );
void 	Delete_Msg_File( void );
#else
#define Msg
#define Delete_Msg_File()
#endif

class StandardFileClass
{
	public:

		StandardFileClass();
		~StandardFileClass();
		BOOL 	Open 				( const char *file_name, int open_mode );
		BOOL 	Close				( void );
		int 	Read 				( void *buffer, unsigned long int bytes_to_read );
		int 	Write				( void *buffer, unsigned long int bytes_to_write );
		BOOL 	Seek 				( int distance, int seek_file_position );
		int 	Tell 				( void );
		int 	Query_Size			( void );
		BOOL 	Query_Open			( void );
		char *	Query_Name_String	( void );
     	int		End_Of_File			( void );
		int		Flush	  	 		( void );

		#if( SUPPORT_STREAMS )
		FILE *Query_File_Stream_Pointer( void );
		#endif

	private:

		void Reset( void );

		#if( SUPPORT_HANDLES )
			HANDLE File_Handle;
		#endif

		#if( SUPPORT_STREAMS )
			FILE *File_Stream_Ptr;
			struct stat File_Statistics;
		#endif

		char	File_Name[ MAX_PATH_SIZE ];
		BOOL	Currently_Open;
};

LAYOUT_CHECK(StandardFileSourceLayout, sizeof(StandardFileClass) == 0x130 && sizeof(struct stat) == 0x24);

#endif
