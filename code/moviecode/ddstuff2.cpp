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

#include "ddstuff.h"
#include "gbuffer.h"

#include <stdlib.h>
#include <string.h>


class DdsStaticState {
public:
	DdsStaticState();
private:
	unsigned char Unknown0000[0x108];
	unsigned long Unknown0108;
};

// 0x004F0D90
DdsStaticState gDdsStaticObject;

// 0x004027F0
DdsStaticState::DdsStaticState()
{
	Unknown0108 = 0;
}

/// #DECOMP Stands in for code of this file that the linker dropped: runtime calls and the string at 0x004D92B0.
void FORCE_REFERENCES_DDSTUFF2(char *a)
{
	strtok(a, a);
	strncpy(a, "%5d", 1);
	atoi(a);
}

/// #DECOMP Most likely an inline member of gbuffer.h in the original. A function of this file that the linker dropped, probably a DdsStaticState
/// method that also made the runtime calls above, called it, so the compiler wrote its copy here.
// 0x00402800
BOOL GraphicViewPortClass::Unlock(void)
{
	return Unlock_Inline();
}
