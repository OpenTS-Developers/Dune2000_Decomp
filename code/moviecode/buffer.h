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

#ifndef BUFFER_H
#define BUFFER_H

#include <windows.h>
#include "../layoutcheck.h"

class GraphicViewPortClass;

class BufferClass {
	public:

		BufferClass(void *ptr, long size);
		BufferClass(long size);
		BufferClass();
		~BufferClass();

		long To_Page(GraphicViewPortClass &view);
		long To_Page(int w, int h, GraphicViewPortClass &view);
		long To_Page(int x, int y, int w, int h, GraphicViewPortClass &view);

		void	*Get_Buffer(void);
		long	Get_Size(void);

	private:

		BufferClass(BufferClass const &);
		BufferClass &operator=(BufferClass const &);

	protected:
		void	*Buffer;
		long	Size;
		BOOL	Allocated;
};

// ADDRESS_UNRESOLVED
inline long BufferClass::Get_Size(void)
{
	return(Size);
}

// ADDRESS_UNRESOLVED
inline void *BufferClass::Get_Buffer(void)
{
	return(Buffer);
}
LAYOUT_CHECK(BufferOriginalSize, sizeof(BufferClass) == 0x0C);
#endif
