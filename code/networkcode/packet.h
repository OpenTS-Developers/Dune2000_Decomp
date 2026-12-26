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

#ifndef __PACKET_H
#define __PACKET_H


#include "field.h"

class PacketClass {
	public:
		// ADDRESS_UNRESOLVED
		PacketClass(short id = 0)
		{
			Size 			= 0;
			ID				= id;
			Head			= 0;
		}
		PacketClass(char *cur_buf);
		~PacketClass(void);

		void Add_Field(FieldClass *field);

		void Add_Field(char *field, char data) {Add_Field(new FieldClass(field, data));};
		void Add_Field(char *field, unsigned char data) {Add_Field(new FieldClass(field, data));};
		void Add_Field(char *field, short data) {Add_Field(new FieldClass(field, data));};
		void Add_Field(char *field, unsigned short data) {Add_Field(new FieldClass(field, data));};
		void Add_Field(char *field, long data) {Add_Field(new FieldClass(field, data));};
		void Add_Field(char *field, unsigned long data) {Add_Field(new FieldClass(field, data));};
		void Add_Field(char *field, char *data) {Add_Field(new FieldClass(field, data));};

		FieldClass *Find_Field(char *id);
		bool Get_Field(char *id, char &data);
		bool Get_Field(char *id, unsigned char &data);
		bool Get_Field(char *id, short &data);
		bool Get_Field(char *id, unsigned short &data);
		bool Get_Field(char *id, long &data);
		bool Get_Field(char *id, unsigned long &data);
		bool Get_Field(char *id, char *data);

		char *Create_Comms_Packet(int &size);

	private:
		unsigned short 	Size;
		short 				ID;
		FieldClass			*Head;
		FieldClass			*Current;
};

#endif
