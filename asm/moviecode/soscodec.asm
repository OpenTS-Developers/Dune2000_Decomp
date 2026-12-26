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

DPMI_INTR		equ	31h
IF_LOCKED_PM_CODE	equ	1h
IF_LOCKED_PM_DATA	equ	2h

STRUC	sCompInfo
lpSource		DD	?
lpDest			DD	?
dwCompSize		DD	?
dwUnCompSize		DD	?

dwSampleIndex		DD	?
dwPredicted		DD	?
dwDifference		DD	?
wCodeBuf		DW	?
wCode			DW	?
wStep			DW	?
wIndex			DW	?

dwSampleIndex2		DD	?
dwPredicted2		DD	?
dwDifference2		DD	?
wCodeBuf2 		DW	?
wCode2			DW	?
wStep2			DW	?
wIndex2			DW	?

wBitSize		DW	?
wChannels		DW	?
ENDS	sCompInfo

	DATASEG

sospad	DD	0

GLOBAL C dwDiffTable:DWORD
GLOBAL C wIndexTable:WORD
GLOBAL C bNybbleTableLow:BYTE
GLOBAL C bNybbleTableHigh:BYTE

INCLUDE		"difftb.inc"
INCLUDE		"indextb.inc"
INCLUDE		"nybbtb.inc"

	CODESEG

	GLOBAL	C sosCODECInitStream:NEAR
; 0x00404860
	PROC	sosCODECInitStream C NEAR

	ARG	sSOSInfo:NEAR PTR

	mov	eax,[sSOSInfo]
	mov	[(sCompInfo eax).wIndex],0
	mov	[(sCompInfo eax).dwPredicted],0
	mov	[(sCompInfo eax).wIndex2],0
	mov	[(sCompInfo eax).dwPredicted2],0
	ret

	ENDP	sosCODECInitStream

	GLOBAL	C sosGetIndexAndPredicted:NEAR
; 0x00404883
	PROC	sosGetIndexAndPredicted C NEAR
	USES	esi,edi,ebx,edx

	ARG	sSOSInfo:NEAR PTR
	ARG	pIndex:NEAR PTR
	ARG	pPredicted:NEAR PTR

	mov	eax,[sSOSInfo]
	mov	esi,[pIndex]
	mov	dx,[(sCompInfo eax).wIndex]
	mov	edi,[pPredicted]
	mov	ebx,[(sCompInfo eax).dwPredicted]
	mov	[esi],dx
	mov	[edi],ebx
	ret

	ENDP	sosGetIndexAndPredicted

	GLOBAL	C sosSetIndexAndPredicted:NEAR
; 0x004048A6
	PROC	sosSetIndexAndPredicted C NEAR
	USES	ebx,edx

	ARG	sSOSInfo:NEAR PTR
	ARG	index:DWORD
	ARG	predicted:DWORD

	mov	eax,[sSOSInfo]
	mov	edx,[index]
	mov	ebx,[predicted]
	mov	[(sCompInfo eax).wIndex],dx
	mov	[(sCompInfo eax).dwPredicted],ebx
	ret

	ENDP	sosSetIndexAndPredicted

	GLOBAL	C sosCODECDecompressData:NEAR
; 0x004048C0
	PROC	sosCODECDecompressData C NEAR

	ARG	sSOSInfo:NEAR PTR
	ARG	wBytes:DWORD

	push	esi
	push	edi
	push	ebx
	push	ecx
	push	edx

	mov	ebx,[sSOSInfo]
	mov	cx,[(sCompInfo ebx).wBitSize]
	mov	dx,[(sCompInfo ebx).wChannels]

	cmp	cx,8
	jne	??do16Bits

??do8Bits:
	cmp	dx,2
	jne	??not8Stereo
;	jmp	??decomp8Stereo
	jmp	??byeBye

??not8Stereo:
	cmp	dx,1
	jne	??byeBye
;	jmp	decomp8Mono
	jmp	??byeBye

??do16Bits:
	cmp	cx,16
	jne	??byeBye

	cmp	dx,2
	jne	??not16Stereo
;	jmp	??decomp16Stereo
	jmp	??byeBye

??not16Stereo:
	cmp	dx,1
	jne	??byeBye

	push	ebp

??decomp16Mono:
	push	ebx
	xor	edx,edx
	mov	eax,[(sCompInfo ebx).dwPredicted]
	mov	dx,[(sCompInfo ebx).wIndex]
	mov	esi,[(sCompInfo ebx).lpSource]
	mov	edi,[(sCompInfo ebx).lpDest]

	mov	ebp,[wBytes]
	cmp	ebp,16
	jl	??fixAlign16Mono0

	mov	ebx,esi
	and	ebx,03h
	jnz	??fixalign16Mono
??fixAlign16Mono0:
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	or	ebp,ebp
	jmp	??start16Mono
??fixalign16Mono:
	jmp	[DWORD PTR dwMono16AlignJmpTable+ebx*4]

	align	4
??fixAlign16Mono1:
	sub	ebp,12
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Mono6
	align	4
??fixAlign16Mono2:
	sub	ebp,8
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Mono4
	align	4
??fixAlign16Mono3:
	sub	ebp,4
	push	ebp
	shr	ebp,4
	xor	ebx,ebx
	inc	ebp
	jmp	??finish16Mono2

	align	4
??loop16Mono:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix1Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix1Smp16MonoU
??fixed1Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi],ax

??finish7Smp16Mono:
	mov	bl,ch
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix2Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix2Smp16MonoU
??fixed2Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+02h],ax
	shr	ecx,16

??finish6Smp16Mono:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix3Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix3Smp16MonoU
??fixed3Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+04h],ax

??finish5Smp16Mono:
	mov	bl,cl
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix4Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix4Smp16MonoU
??fixed4Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+06h],ax

??finish4Smp16Mono:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix5Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix5Smp16MonoU
??fixed5Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+08h],ax

??finish3Smp16Mono:
	mov	bl,ch
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix6Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix6Smp16MonoU
??fixed6Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	mov	[edi+0Ah],ax

??finish2Smp16Mono:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix7Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix7Smp16MonoU
??fixed7Smp16Mono:
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	mov	[edi+0Ch],ax

??finish1Smp16Mono:
	add	eax,[dwDiffTable+edx*2]
	mov	dx,[wIndexTable+edx]
	cmp	eax,00007FFFh
	jg	??fix8Smp16MonoO
	cmp	eax,0FFFF8000h
	jl	??fix8Smp16MonoU

??fixed8Smp16Mono:
	mov	[edi+0Eh],ax
	add	esi,04h
	add	edi,10h
	dec	ebp
??start16Mono:
	jng	??cleanup16Mono
	mov	ecx,[esi]
	mov	bl,cl
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??loop16Mono

??cleanup16Mono:
	jnz	??done16Mono

	pop	ecx
	shr	ecx,1
	and	ecx,07h
	jmp	[DWORD PTR dwMono16JmpTable+ecx*4]

??done16Mono:
	pop	ebx
	pop	ebp
	mov	[(sCompInfo ebx).dwPredicted],eax
	mov	[(sCompInfo ebx).wIndex],dx
	mov	eax,[wBytes]
??byeBye:
	pop	edx
	pop	ecx
	pop	ebx
	pop	edi
	pop	esi
	ret

	align	4
??fix1Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed1Smp16Mono

	align	4
??fix1Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed1Smp16Mono

	align	4
??fix2Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed2Smp16Mono

	align	4
??fix2Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed2Smp16Mono

	align	4
??fix3Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed3Smp16Mono

	align	4
??fix3Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed3Smp16Mono

	align	4
??fix4Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed4Smp16Mono

	align	4
??fix4Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed4Smp16Mono

	align	4
??fix5Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed5Smp16Mono

	align	4
??fix5Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed5Smp16Mono

	align	4
??fix6Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed6Smp16Mono

	align	4
??fix6Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed6Smp16Mono

	align	4
??fix7Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed7Smp16Mono

	align	4
??fix7Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed7Smp16Mono

	align	4
??fix8Smp16MonoO:
	mov	eax,00007FFFh
	jmp	??fixed8Smp16Mono

	align	4
??fix8Smp16MonoU:
	mov	eax,0FFFF8000h
	jmp	??fixed8Smp16Mono

	align	4
??finish16Mono1:
	xor	ecx,ecx
	mov	ch,[esi]
	shl	ch,4
	mov	bl,ch
	sub	edi,0Eh
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish1Smp16Mono

	align	4
??finish16Mono2:
	xor	ecx,ecx
	mov	ch,[esi]
	mov	bl,ch
	sub	edi,0Ch
	sub	esi,3
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish2Smp16Mono

	align	4
??finish16Mono3:
	xor	ecx,ecx
	mov	cx,[esi]
	shl	cx,4
	mov	bl,cl
	sub	edi,0Ah
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish3Smp16Mono

	align	4
??finish16Mono4:
	xor	ecx,ecx
	mov	cx,[esi]
	mov	bl,cl
	sub	edi,08h
	sub	esi,2
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish4Smp16Mono

	align	4
??finish16Mono5:
	xor	ecx,ecx
	mov	cl,[esi+2]
	shl	ecx,16
	mov	cx,[esi]
	mov	bl,cl
	shr	ecx,4
	shl	bl,4
	sub	edi,06h
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish5Smp16Mono

	align	4
??finish16Mono6:
	xor	ecx,ecx
	mov	cl,[esi+2]
	shl	ecx,16
	mov	cx,[esi]
	mov	bl,cl
	shr	ecx,8
	sub	esi,1
	sub	edi,04h
	or	dl,[BYTE PTR bNybbleTableLow+ebx]
	jmp	??finish6Smp16Mono

	align	4
??finish16Mono7:
	xor	ecx,ecx
	mov	ecx,[esi]
	shl	ecx,4
	mov	bl,cl
	sub	edi,02h
	or	dl,[BYTE PTR bNybbleTableHigh+ebx]
	jmp	??finish7Smp16Mono

			align 4

dwMono16JmpTable	DD	??done16Mono
			DD	??finish16Mono1
			DD	??finish16Mono2
			DD	??finish16Mono3
			DD	??finish16Mono4
			DD	??finish16Mono5
			DD	??finish16Mono6
			DD	??finish16Mono7

			align 4
dwMono16AlignJmpTable	DD	??fixAlign16Mono0
			DD	??fixAlign16Mono1
			DD	??fixAlign16Mono2
			DD	??fixAlign16Mono3

	ENDP	sosCODECDecompressData

	END
