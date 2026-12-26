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

#ifndef __FIELD_H
#define __FIELD_H

#include <windows.h>
#include <winsock.h>

#define FIELD_HEADER_SIZE	(sizeof(FieldClass) - (sizeof(void *) * 2))

#define TYPE_CHAR						1
#define TYPE_UNSIGNED_CHAR			2
#define TYPE_SHORT					3
#define TYPE_UNSIGNED_SHORT		4
#define TYPE_LONG						5
#define TYPE_UNSIGNED_LONG			6
#define TYPE_STRING					7
#define TYPE_CHUNK					20

class PacketClass;

class FieldClass {

	public:
		friend class PacketClass;

		// ADDRESS_UNRESOLVED
		FieldClass(void) {};
		~FieldClass(void);
		FieldClass(char *id, char data);
		FieldClass(char *id, unsigned char data);
		FieldClass(char *id, short data);
		FieldClass(char *id, unsigned short data);
		FieldClass(char *id, long data);
		FieldClass(char *id, unsigned long data);
		FieldClass(char *id, char *data);
		FieldClass(char *id, void *data, int length);

		void Host_To_Net(void);
		void Net_To_Host(void);

	private:
		char				ID[4];
		unsigned short	DataType;
		unsigned short Size;
		void  			*Data;
		FieldClass		*Next;
};

#endif
