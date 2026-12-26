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
	MODEL	USE32 FLAT
	LOCALS	??
	;INCLUDE	"vga.i"
	;INCLUDE	"vesavid.i"
	;INCLUDE	"vqaplay.i"

	CODESEG

SKIP_PTR	EQU	8000h

GLOBAL C HicolorTable:DWORD
EXTRN C UnVQ_4x2:NEAR

	GLOBAL	C ASM_UnVQ1_4x4_Table:NEAR
; 0x00404CD8
	PROC	ASM_UnVQ1_4x4_Table C NEAR USES ebx ecx edx esi edi

	ARG	codebook:NEAR PTR
	ARG	pointers:NEAR PTR
	ARG	buffer:NEAR PTR
	ARG	blocksperrow:DWORD
	ARG	numrows:DWORD
	ARG	bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	cb_offset:DWORD
	LOCAL	entries:DWORD

	shl	[bufwidth],1
	mov	eax,[bufwidth]
	shl	eax,2
	mov	[rowoffset],eax

	mov	esi,[pointers]
	mov	eax,[numrows]
	mul	[blocksperrow]
	mov	[entries],eax
	add	eax,esi
	mov	[data_end],eax

	mov	edi,[buffer]
	mov	[edi_startval],edi

??Start_row:
	mov	ecx,[blocksperrow]

??Not_finished_a_line:
	mov	eax,[entries]
	xor	ebx,ebx
	mov	bh,[esi + eax]
	mov	bl,[esi]
	inc	esi

	test	bh,080h
	js	short ??One_color

	shl	ebx,5
	add	ebx,[codebook]
	mov	eax,[ebx]
	mov	edx,[ebx+4]
	mov	[edi],eax
	mov	[edi+4],edx

	mov	eax,[ebx+8]
	mov	edx,[ebx+12]
	mov	[cb_offset],ebx
	mov	ebx,[bufwidth]
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx
	mov	ebx,[cb_offset]

	mov	eax,[ebx+16]
	mov	edx,[ebx+20]
	mov	ebx,[bufwidth]

	shl	ebx,1
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx
	mov	ebx,[cb_offset]
	mov	eax,[ebx+24]
	mov	edx,[ebx+28]
	mov	ebx,[bufwidth]

	shl	ebx,1
	add	ebx,[bufwidth]

	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx

	add	edi,8
	dec	ecx
	jnz	short ??Not_finished_a_line

	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??One_color:
;	cmp	bx,SKIP_PTR
;	jne	??Draw_One_Color
;
;	add	edi,4
;	dec	ecx
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

??Draw_One_Color:
	and	ebx,07FFFh
	shl	ebx,1
	mov	edx,[HicolorTable]
	mov	ax,[edx+ebx]
	mov	bx,ax
	shl	eax,16
	mov	ax,bx
	mov	[edi],eax
	mov	[edi+4],eax

	mov	ebx,[bufwidth]
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],eax

	add	ebx,[bufwidth]
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],eax

	add	ebx,[bufwidth]
	mov	[edi+ebx],eax
	mov	[edi+ebx+4],eax

	add	edi,8
	dec	ecx
	jnz	??Not_finished_a_line

??Next_row:
	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??End_of_data:
	ret

	ENDP	ASM_UnVQ1_4x4_Table

	GLOBAL	C ASM_UnVQ1_4x2_Table:NEAR
; 0x00404DDF
	PROC	ASM_UnVQ1_4x2_Table C NEAR USES ebx ecx edx esi edi

	ARG	codebook:NEAR PTR
	ARG	pointers:NEAR PTR
	ARG	buffer:NEAR PTR
	ARG	blocksperrow:DWORD
	ARG	numrows:DWORD
	ARG	bufwidth:DWORD

	LOCAL	data_end:DWORD
	LOCAL	edi_startval:DWORD
	LOCAL	rowoffset:DWORD
	LOCAL	cb_offset:DWORD
	LOCAL	entries:DWORD

	shl	[bufwidth],1
	mov	eax,[bufwidth]
	shl	eax,2
	mov	[rowoffset],eax

	mov	esi,[pointers]
	mov	eax,[numrows]
	mul	[blocksperrow]
	mov	[entries],eax
	add	eax,esi
	mov	[data_end],eax

	mov	edi,[buffer]
	mov	[edi_startval],edi

??Start_row:
	mov	ecx,[blocksperrow]

??Not_finished_a_line:
	mov	eax,[entries]
	xor	ebx,ebx
	mov	bh,[esi + eax]
	mov	bl,[esi]
	inc	esi

	test	bh,080h
	js	short ??One_color

	shl	ebx,5
	add	ebx,[codebook]
	mov	eax,[ebx]
	mov	edx,[ebx+4]
	mov	[edi],eax
	mov	[edi+4],edx
	mov	eax,[ebx+16]
	mov	edx,[ebx+20]
	mov	ebx,[bufwidth]

	shl	ebx,1

	mov	[edi+ebx],eax
	mov	[edi+ebx+4],edx

	add	edi,8
	dec	ecx
	jnz	short ??Not_finished_a_line

	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??One_color:
;	cmp	bx,SKIP_PTR
;	jne	??Draw_One_Color
;
;	add	edi,4
;	dec	ecx
;	jnz	short ??Not_finished_a_line
;	jmp	??Next_row

??Draw_One_Color:
	and	ebx,07FFFh
	shl	ebx,1
	mov	edx,[HicolorTable]
	mov	ax,[edx+ebx]
	mov	bx,ax
	shl	eax,16
	mov	ax,bx
	mov	[edi],eax
	mov	[edi+4],eax
	mov	ebx,[bufwidth]
	add	ebx,[bufwidth]

	mov	[edi+ebx],eax
	mov	[edi+ebx+4],eax

	add	edi,8
	dec	ecx
	jnz	??Not_finished_a_line

??Next_row:
	mov	edi,[edi_startval]
	add	edi,[rowoffset]
	mov	[edi_startval],edi

	cmp	esi,[data_end]
	jnb	short ??End_of_data
	jmp	??Start_row

??End_of_data:
	ret

	ENDP	ASM_UnVQ1_4x2_Table

	END
