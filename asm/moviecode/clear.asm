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

IDEAL
P386
MODEL USE32 FLAT

INCLUDE ".\drawbuff.inc"
INCLUDE ".\gbuffer.inc"

CODESEG

; 0x00402330
	PROC	Buffer_Clear C near
	USES	eax,ebx,ecx,edx,esi,edi

	ARG    	this_object:DWORD
	ARG    	color:BYTE

	cld

	mov	ebx,[this_object]
	mov	edi,[(GraphicViewPort ebx).GVPOffset]
	mov	edx,[(GraphicViewPort ebx).GVPHeight]
	mov	esi,[(GraphicViewPort ebx).GVPWidth]
	push	[dword (GraphicViewPort ebx).GVPPitch]
	mov	ebx,[(GraphicViewPort ebx).GVPXAdd]
	add	ebx,[esp]
	add	esp,4

	mov	al,[color]
	mov	ah,al
	mov	ecx,eax
	shl	eax,16
	mov	ax,cx

	cmp	esi , OPTIMAL_BYTE_COPY
	jl	??byte_by_byte

	push	ebx
??dword_aligned_loop:
       mov	ecx , edi
       mov	ebx , esi
       neg	ecx
       and	ecx , 3
       sub	ebx , ecx
       rep	stosb
       mov	ecx , ebx
       shr	ecx , 2
       rep	stosd
       mov	ecx , ebx
       and	ecx , 3
       rep	stosb
       add	edi , [ esp ]
       dec	edx
       jnz	??dword_aligned_loop
       pop	eax
       ret

??byte_by_byte:
	mov	ecx,esi
	rep	stosb
	add	edi,ebx
	dec	edx
	jnz	??byte_by_byte
??exit:
	ret
	ENDP	Buffer_Clear
END
