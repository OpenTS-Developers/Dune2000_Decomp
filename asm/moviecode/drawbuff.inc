;******************************************************************************
;*                               O P E N  T S
;******************************************************************************
;* SPDX-License-Identifier: GPL-3.0-or-later
;* Copyright 2025 Electronic Arts Inc.
;* Copyright 2026 OpenTS contributors
;*
;* Contains material derived from Electronic Arts source code.
;* Modified by OpenTS contributors, 2026.
;* EA's GPLv3 Section 7 additional terms and supplemental warranty
;* disclaimers apply; see LICENSE.md.
;******************************************************************************

GLOBAL C Buffer_Size_Of_Region	:NEAR

GLOBAL C Buffer_Get_Pixel          	:NEAR

GLOBAL C Buffer_Put_Pixel 		:NEAR

GLOBAL C Buffer_Clear	          	:NEAR

GLOBAL C Linear_Blit_To_Linear		:NEAR

GLOBAL C Buffer_To_Buffer		:NEAR

GLOBAL C Buffer_To_Page		:NEAR

GLOBAL C Linear_Scale_To_Linear 	:NEAR

GLOBAL C Buffer_Print			:NEAR

GLOBAL C Buffer_Draw_Line:NEAR

GLOBAL C Buffer_Fill_Quad 		:NEAR

GLOBAL C Buffer_Fill_Rect 		:NEAR

GLOBAL C Buffer_Remap      		:NEAR

GLOBAL C Buffer_Draw_Stamp 		:NEAR

GLOBAL C get_clip	 	   : NEAR

struc  RECTANGLE
		  x0	dd	?
		  y0 dd	?
		  x1	dd	?
		  y1 dd ?
ends 	 RECTANGLE
