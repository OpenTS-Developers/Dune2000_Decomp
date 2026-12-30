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

#line 15 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
#include "windows.h"
#include <stdio.h>
#include <sys/stat.h>
#include "wnd_file.h"

// 0x00407480
StandardFileClass::StandardFileClass( void )
{

	Reset();
}

// 0x00407490
StandardFileClass::~StandardFileClass( void )
{

	#if( SUPPORT_HANDLES )
		ASSERT( File_Handle == INVALID_FILE_HANDLE );
	#endif
	#if( SUPPORT_STREAMS )
#line 62 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
   		ASSERT( File_Stream_Ptr == NULL );
	#endif
	ASSERT( Currently_Open == FALSE );
#line 40 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

	Reset();
}

// 0x004074E0
BOOL StandardFileClass::Open( const char *no_path_file_name, int open_mode )
{
	int test;

#line 83 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( no_path_file_name != NULL );
	ASSERT( Currently_Open == FALSE );
	ASSERT( strlen( no_path_file_name ) < MAX_PATH );
#line 54 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

	#if( SUPPORT_HANDLES )

		ASSERT( File_Handle == INVALID_FILE_HANDLE );

		File_Handle = Open_File( no_path_file_name, open_mode );

   	if ( File_Handle == INVALID_FILE_HANDLE ) {
		ASSERT( FALSE );
   		return( FALSE );
   	}

	#endif

	#if( SUPPORT_STREAMS )

#line 106 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
		ASSERT( File_Stream_Ptr == NULL );
#line 73 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

		if ( open_mode == MODE_READ_ONLY ) {
			File_Stream_Ptr = fopen( no_path_file_name, "rb" );
		}
		else {
			File_Stream_Ptr = fopen( no_path_file_name, "wb" );
		}

#line 115 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( File_Stream_Ptr != NULL );
#line 84 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

   	if ( File_Stream_Ptr == NULL ) {
   		return( FALSE );
   	}

	test = stat( no_path_file_name, &File_Statistics );
#line 128 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( test == 0 );
#line 93 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

   #endif

	strcpy( File_Name, no_path_file_name );
	Currently_Open = TRUE;

	return( TRUE );
}

// 0x00407600
BOOL StandardFileClass::Close( void )
{
	int status;

	#if( SUPPORT_HANDLES )
	   BOOL success;
	#endif

#line 151 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( Currently_Open == TRUE );

	#if( SUPPORT_HANDLES )

	ASSERT( File_Handle > INVALID_FILE_HANDLE );

   	if ( File_Handle == INVALID_FILE_HANDLE || Currently_Open == FALSE ) {

     	ASSERT( FALSE );
#line 122 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
    	return( FALSE );
	}

   	// status = Close_File( File_Handle );
   	success = Close_File( File_Handle );
   	ASSERT( success == TRUE );

	File_Handle = INVALID_FILE_HANDLE;
	Currently_Open = FALSE;

   	// if ( status == INVALID_FILE_HANDLE ) {
   	// 		return( FALSE );
   	// }
	return( success );

	#endif

	#if( SUPPORT_STREAMS )

#line 190 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( File_Stream_Ptr != NULL );
#line 144 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

   	if ( File_Stream_Ptr == NULL || Currently_Open == FALSE ) {

#line 200 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
         	ASSERT( FALSE );
#line 150 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
       		return( FALSE );
	}

   	status = fclose( File_Stream_Ptr );
#line 208 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
   	ASSERT( status == 0 );
#line 157 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

	File_Stream_Ptr = NULL;
	Currently_Open = FALSE;

   	if ( status != 0 ) {
   		return( FALSE );
   	}
	#endif

	return( TRUE );
}

// 0x004076B0
int StandardFileClass::Read( void *buffer, unsigned long int bytes_to_read )
{
	int bytes_read;
	int items_read;

#line 242 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( buffer != NULL );
	ASSERT( bytes_to_read > 0 );
	ASSERT( Currently_Open == TRUE );

#if( SUPPORT_HANDLES )

	ASSERT( File_Handle != INVALID_FILE_HANDLE );
#line 184 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

	if ( File_Handle == INVALID_FILE_HANDLE || Currently_Open == FALSE ) {

		return( 0 );
	}

	bytes_read = Read_File( File_Handle, buffer, bytes_to_read );
#endif

#if( SUPPORT_STREAMS )

#line 269 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( File_Stream_Ptr != NULL );
#line 198 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

	if ( File_Stream_Ptr == NULL || Currently_Open == FALSE ) {

   		return( 0 );
	}

	items_read = fread( buffer, bytes_to_read, 1, File_Stream_Ptr );
//	Msg( __LINE__, __FILE__, "Read --- bytes_to_read = %d, items_read = %d.", bytes_to_read, items_read );

#line 288 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( items_read == 1 );
#line 210 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

	bytes_read = items_read * bytes_to_read;
#endif

	return( bytes_read );
}

// ADDRESS_UNRESOLVED
int StandardFileClass::Write( void *buffer, unsigned long int bytes_to_write )
{
	int items_written;
	int bytes_written;

	ASSERT( buffer != NULL );
	ASSERT( bytes_to_write > 0 );
	ASSERT( Currently_Open == TRUE );

	if ( buffer == NULL ) {
		return( 0 );
	}
	if ( bytes_to_write < 1 ) {
		return( 0 );
	}

	#if( SUPPORT_HANDLES )

	ASSERT( File_Handle != INVALID_FILE_HANDLE );

   	if ( File_Handle == INVALID_FILE_HANDLE || Currently_Open == FALSE ) {

       		return( 0 );
	}

   	bytes_written = Write_File( File_Handle, buffer, bytes_to_write );
	ASSERT( bytes_written == bytes_to_write );
	#endif

	#if( SUPPORT_STREAMS )

	ASSERT( File_Stream_Ptr != NULL );

   	if ( File_Stream_Ptr == NULL || Currently_Open == FALSE ) {

      		return( 0 );
	}

   	items_written = fwrite( buffer, bytes_to_write, 1, File_Stream_Ptr );
	ASSERT( items_written == 1 );
    bytes_written = items_written * bytes_to_write;
	#endif

	return( bytes_written );
}

// 0x00407780
BOOL StandardFileClass::Seek( int distance, int seek_file_position )
{

#line 378 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( Currently_Open == TRUE );
	ASSERT( seek_file_position == SEEK_SET ||
   			seek_file_position == SEEK_CUR ||
			seek_file_position == SEEK_END );
#line 274 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

	#if( SUPPORT_HANDLES )

	BOOL success;

	ASSERT( File_Handle != INVALID_FILE_HANDLE );

   	if ( File_Handle == INVALID_FILE_HANDLE || Currently_Open == FALSE ) {

       		return( FALSE );
	}

   	success = Seek_File( File_Handle, distance, seek_file_position );
	ASSERT( success == TRUE );
	return( success );
	#endif

	#if( SUPPORT_STREAMS )

#line 407 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( File_Stream_Ptr != NULL );
#line 296 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

   	if ( File_Stream_Ptr == NULL || Currently_Open == FALSE ) {

      		return( FALSE );
	}

   	int result = fseek( File_Stream_Ptr, distance, seek_file_position );

#line 426 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( result == 0 );
#line 307 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	if ( ! result ) {
      	return( TRUE );
	}
	return( FALSE );
	#endif
}

// 0x00407840
int StandardFileClass::Query_Size( void )
{
	int size;

#line 442 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( Currently_Open == TRUE );

	#if( SUPPORT_HANDLES )

	ASSERT( File_Handle != INVALID_FILE_HANDLE );
#line 326 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

   	if ( File_Handle == INVALID_FILE_HANDLE || Currently_Open == FALSE ) {

       		return( -1 );
	}

	size = File_Size( File_Handle );
   	ASSERT( size > -1 );
	#endif

	#if( SUPPORT_STREAMS )
#line 461 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	ASSERT( File_Stream_Ptr != NULL );
#line 340 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"

   	if ( File_Stream_Ptr == NULL || Currently_Open == FALSE ) {

       		return( -1 );
	}

	size = File_Statistics.st_size;
#line 474 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
   	ASSERT( size > -1 );
#line 350 "C:\\MsDev\\Projects\\July2000\\MovieCode\\Wnd_file.cpp"
	#endif

	return( size );
}

// ADDRESS_UNRESOLVED
BOOL StandardFileClass::Query_Open( void )
{
	return( Currently_Open );
}

// ADDRESS_UNRESOLVED
char *StandardFileClass::Query_Name_String( void )
{
	return( File_Name );
}

#if( SUPPORT_STREAMS )

// ADDRESS_UNRESOLVED
FILE *StandardFileClass::Query_File_Stream_Pointer( void )
{
	return( File_Stream_Ptr );
}

#endif

// 0x004078C0
void StandardFileClass::Reset( void )
{

	#if( SUPPORT_HANDLES )
	File_Handle = INVALID_FILE_HANDLE;
	#endif
	#if( SUPPORT_STREAMS )
	File_Stream_Ptr = NULL;
	#endif
	Currently_Open = FALSE;
	File_Name[ 0 ] = '\0';
}


// ADDRESS_UNRESOLVED
int StandardFileClass::End_Of_File	( void )
{
	#if( SUPPORT_HANDLES )
   	return( TRUE );
	#endif

	#if( SUPPORT_STREAMS )
	ASSERT( File_Stream_Ptr != NULL );
   	if ( File_Stream_Ptr == NULL || Currently_Open == FALSE ) {
    	return( -1 );
	}
   	return( feof( File_Stream_Ptr ));
	#endif
}

// 0x004F0EF8 Never referenced.
unsigned char gWndFileUnknown004F0EF8[32] = {0};
