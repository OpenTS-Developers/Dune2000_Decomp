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

#include <stdlib.h>
#include <string.h>
#include "packet.h"
#include "../layoutcheck.h"

LAYOUT_CHECK(PacketClassLayoutCheck, sizeof(PacketClass) == 0x0C && FIELD_HEADER_SIZE == 8 && sizeof(int) == 4);

// 0x00408540
PacketClass::~PacketClass(void)
{
	FieldClass *current;
	FieldClass *next;

	for (current = Head; current; current = next) {
		next = current->Next;
		delete current;
	}
}

// 0x00408570
void PacketClass::Add_Field(FieldClass *field)
{
	field->Next = Head;
	Head = field;
}

// ADDRESS_UNRESOLVED
PacketClass::PacketClass(char *curbuf)
{
	int remaining_size;
	Size = *(unsigned short *)curbuf;
	curbuf += sizeof (unsigned short);
	Size = ntohs(Size);
	ID	  = *(short *)curbuf;
	curbuf += sizeof (short);
	ID   = ntohs(ID);
	Head = NULL;

	remaining_size = Size - 4;

	while (remaining_size > 0) {
		FieldClass *field = new FieldClass;

		memcpy(field, curbuf, FIELD_HEADER_SIZE);
		curbuf += FIELD_HEADER_SIZE;
		remaining_size   -= FIELD_HEADER_SIZE;

		int size			= ntohs(field->Size);
		field->Data		= new char[size];
		memcpy(field->Data, curbuf, size);
		curbuf			+= size;
		remaining_size	-= size;
		int pad = (4 - (ntohs(field->Size) & 3)) & 3;
		curbuf += pad;
		remaining_size   -= pad;

		field->Net_To_Host();

		Add_Field(field);
	}
}

// FORCED: stands in for a function the linker dropped
void Clear_Field_Name(char *name)
{
	strcpy(name, "");
}

// 0x00408580
char *PacketClass::Create_Comms_Packet(int &size)
{
	FieldClass *current;

	size = 4;

	for (current = Head; current; current=current->Next) {
		size += (unsigned short)FIELD_HEADER_SIZE;
		size += current->Size;
		size += (4 - (size & 3)) & 3;
	}

	char *retval = new char[size];
	char *curbuf = retval;

	*(unsigned short *)curbuf = (unsigned short)htons((unsigned short)size);
	curbuf += sizeof (unsigned short);
	*(short *)curbuf = htons(ID);
	curbuf += sizeof (short);

	for (current = Head; current; current = current->Next) {

		current->Host_To_Net();

		memcpy(curbuf, current, FIELD_HEADER_SIZE);
		curbuf += FIELD_HEADER_SIZE;

		memcpy(curbuf, current->Data, ntohs(current->Size));
		curbuf += ntohs(current->Size);

		/// #BUG The alignment padding bytes are left uninitialized.
		int pad = (4 - (ntohs(current->Size) & 3)) & 3;
		curbuf += pad;

		current->Net_To_Host();
	}
	return(retval);
}

// ADDRESS_UNRESOLVED
FieldClass *PacketClass::Find_Field(char *id)
{
	for (FieldClass *current = Head; current; current = current->Next) {
		if ( strncmp(id, current->ID, 4) == 0)
			return current;
	}
	return NULL;
}

// ADDRESS_UNRESOLVED
bool PacketClass::Get_Field(char *id, char &data)
{
	FieldClass *field = Find_Field(id);
	if (field) {
		data = *((char *)field->Data);
	}
	return((field) ? true : false);
}

// ADDRESS_UNRESOLVED
bool PacketClass::Get_Field(char *id, unsigned char &data)
{
	FieldClass *field = Find_Field(id);
	if (field) {
		data = *((unsigned char *)field->Data);
	}
	return((field) ? true : false);
}

// ADDRESS_UNRESOLVED
bool PacketClass::Get_Field(char *id, short &data)
{
	FieldClass *field = Find_Field(id);
	if (field) {
		data = *((short *)field->Data);
	}
	return((field) ? true : false);
}

// ADDRESS_UNRESOLVED
bool PacketClass::Get_Field(char *id, unsigned short &data)
{
	FieldClass *field = Find_Field(id);
	if (field) {
		data = *((unsigned short *)field->Data);
	}
	return((field) ? true : false);
}

// ADDRESS_UNRESOLVED
bool PacketClass::Get_Field(char *id, long &data)
{
	FieldClass *field = Find_Field(id);
	if (field) {
		data = *((long *)field->Data);
	}
	return((field) ? true : false);
}

// ADDRESS_UNRESOLVED
bool PacketClass::Get_Field(char *id, char *data)
{
	FieldClass *field = Find_Field(id);
	if (field) {
		strcpy(data, (char *)field->Data);
	}
	return((field) ? true : false);
}

// ADDRESS_UNRESOLVED
bool PacketClass::Get_Field(char *id, unsigned long &data)
{
	FieldClass *field = Find_Field(id);
	if (field) {
		data = *((unsigned long *)field->Data);
	}
	return((field) ? true : false);
}
