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
LOCALS ??

INCLUDE ".\drawbuff.inc"
INCLUDE ".\gbuffer.inc"

CODESEG

; 0x00401C40
	PROC	Linear_Blit_To_Linear C near
	USES	ebx,ecx,edx,esi,edi

	ARG    	this_object :DWORD
	ARG	dest        :DWORD
	ARG	x_pixel     :DWORD
	ARG	y_pixel     :DWORD
	ARG	dest_x0     :dword
	ARG	dest_y0     :dword
	ARG	pixel_width :DWORD
	ARG	pixel_height:DWORD
	ARG	trans       :DWORD

	LOCAL 	x1_pixel :dword
	LOCAL	y1_pixel :dword
	LOCAL	dest_x1 : dword
	LOCAL	dest_y1 : dword
	LOCAL	scr_ajust_width:DWORD
	LOCAL	dest_ajust_width:DWORD
        LOCAL	source_area :  dword
        LOCAL	dest_area :  dword

	mov  	esi,[this_object]
	xor 	ecx,ecx
	xor 	edx,edx

	mov	edi,[(GraphicViewPort esi).GVPWidth]
	mov	ebx,[x_pixel]
	mov	eax,[x_pixel]
	add	ebx,[pixel_width]
	shld	ecx, eax,1
	mov	[x1_pixel],ebx
	inc	edi
	shld	edx,ebx,1
	sub	eax,edi
	sub	ebx,edi
	shld	ecx,eax,1
	shld	edx,ebx,1

	mov	edi,[(GraphicViewPort esi).GVPHeight]
	mov	ebx,[y_pixel]
	mov	eax,[y_pixel]
	add	ebx,[pixel_height]
	shld	ecx,eax,1
	mov	[y1_pixel ],ebx
	inc	edi
	shld	edx,ebx,1
	sub	eax,edi
	sub	ebx,edi
	shld	ecx,eax,1
	shld	edx,ebx,1

	xor	cl,5
	xor	dl,5
	mov	al,cl
	test	dl,cl
	jnz	??real_out
	or	al,dl
	jz	??clip_against_dest

	test	cl,1000b
	jz	??scr_left_ok
	mov	[x_pixel],0

??scr_left_ok:
	test	cl,0010b
	jz	??scr_bottom_ok
	mov	[ y_pixel ],0

??scr_bottom_ok:
	test	dl,0100b
	jz	??scr_right_ok
	mov	eax,[(GraphicViewPort esi).GVPWidth]
	mov	[ x1_pixel ],eax
??scr_right_ok:
	test	dl,0001b
	jz	??clip_against_dest
	mov	eax,[(GraphicViewPort esi).GVPHeight]
	mov	[ y1_pixel ],eax

??clip_against_dest:

	mov	eax,[dest_x0]
	mov	ebx,[dest_y0]
	sub	eax,[x_pixel]
	sub	ebx,[y_pixel]
	add	eax,[x1_pixel]
	add	ebx,[y1_pixel]
	mov	[dest_x1],eax
	mov	[dest_y1],ebx

	mov  	esi,[dest]
	xor 	ecx,ecx
	xor 	edx,edx
	mov	edi,[(GraphicViewPort esi).GVPWidth]
	mov	eax,[dest_x0]
	mov	ebx,[dest_x1]
	shld	ecx,eax,1
	inc	edi
	shld	edx,ebx,1
	sub	eax,edi
	sub	ebx,edi
	shld	ecx,eax,1
	shld	edx,ebx,1

	mov	edi,[( GraphicViewPort esi) . GVPHeight ]
	mov	eax,[dest_y0]
	mov	ebx,[dest_y1]
	shld	ecx,eax,1
	inc	edi
	shld	edx,ebx,1
	sub	eax,edi
	sub	ebx,edi
	shld	ecx,eax,1
	shld	edx,ebx,1

	xor	cl,5
	xor	dl,5
	mov	al,cl
	test	dl,cl
	jnz	??real_out
	or	al,dl
	jz	??do_blit

	test	cl,1000b
	jz	??dest_left_ok
	mov	eax,[ dest_x0 ]
	mov	[ dest_x0 ],0
	sub	[ x_pixel ],eax

??dest_left_ok:
	test	cl,0010b
	jz	??dest_bottom_ok
	mov	eax,[ dest_y0 ]
	mov	[ dest_y0 ],0
	sub	[ y_pixel ],eax

??dest_bottom_ok:
	test	dl,0100b
	jz	??dest_right_ok
	mov	ebx,[ (GraphicViewPort esi) . GVPWidth ]
	mov	eax,[ dest_x1 ]
	mov	[ dest_x1 ],ebx
	sub	eax,ebx
	sub	[ x1_pixel ],eax

??dest_right_ok:
	test	dl,0001b
	jz	??do_blit
	mov	ebx,[ (GraphicViewPort esi) . GVPHeight ]
	mov	eax,[ dest_y1 ]
	mov	[ dest_y1 ],ebx
	sub	eax,ebx
	sub	[ y1_pixel ],eax

??do_blit:
       cld
       mov	ebx,[this_object]
       mov	esi,[(GraphicViewPort ebx).GVPOffset]
       mov	eax,[(GraphicViewPort ebx).GVPXAdd]
       add	eax,[(GraphicViewPort ebx).GVPWidth]
       add	eax,[(GraphicViewPort ebx).GVPPitch]
       mov	ecx,eax
       mul	[y_pixel]
       add	esi,[x_pixel]
       mov	[source_area],ecx
       add	esi,eax

       add	ecx,[x_pixel ]
       sub	ecx,[x1_pixel ]
       mov	[scr_ajust_width ],ecx

       mov	ebx,[dest]
       mov	edi,[(GraphicViewPort ebx).GVPOffset]
       mov	eax,[(GraphicViewPort ebx).GVPXAdd]
       add	eax,[(GraphicViewPort ebx).GVPWidth]
       add	eax,[(GraphicViewPort ebx).GVPPitch]
       mov	ecx,eax
       mul	[ dest_y0 ]
       add	edi,[ dest_x0 ]
       mov	[ dest_area ],ecx
       add	edi,eax

       mov	eax,[ dest_x1 ]
       sub	eax,[ dest_x0 ]
       jle	??real_out
       sub	ecx,eax
       mov	[ dest_ajust_width ],ecx

       mov	edx,[ dest_y1 ]
       sub	edx,[ dest_y0 ]
       jle	??real_out

       cmp	esi,edi
       jz	??real_out
       jl	??backupward_blit

       test	[ trans ],1
       jnz	??forward_Blit_trans

       cmp	eax,10
       jl	??forward_loop_bytes

??forward_loop_dword:
       mov	ecx,edi
       mov	ebx,eax
       neg	ecx
       and	ecx,3
       sub	ebx,ecx
       rep	movsb
       mov	ecx,ebx
       shr	ecx,2
       rep	movsd
       mov	ecx,ebx
       and	ecx,3
       rep	movsb
       add	esi,[ scr_ajust_width ]
       add	edi,[ dest_ajust_width ]
       dec	edx
       jnz	??forward_loop_dword
       ret

??forward_loop_bytes:
       mov	ecx,eax
       rep	movsb
       add	esi,[ scr_ajust_width ]
       add	edi,[ dest_ajust_width ]
       dec	edx
       jnz	??forward_loop_bytes
       ret

??forward_Blit_trans:
       mov	ecx,eax
       and	ecx,01fh
       lea	ecx,[ ecx + ecx * 4 ]
       neg	ecx
       shr	eax,5
       lea	ecx,[ ??transp_reference + ecx * 2 ]
       mov	[ y1_pixel ],ecx

??forward_loop_trans:
       mov	ecx,eax
       jmp	[ y1_pixel ]
??forward_trans_line:
       REPT	32
       local	transp_pixel
       		mov	bl,[ esi ]
       		test	bl,bl
       		jz	transp_pixel
       		mov	[ edi ],bl
    	    transp_pixel:
       		inc	esi
	    	inc	edi
	ENDM
    ??transp_reference:
       dec	ecx
       jge	??forward_trans_line
       add	esi,[ scr_ajust_width ]
       add	edi,[ dest_ajust_width ]
       dec	edx
       jnz	??forward_loop_trans
       ret

??backupward_blit:

	mov	ebx,[ source_area ]
	dec	edx
	add	esi,eax
	imul    ebx,edx
	std
	lea	esi,[ esi + ebx - 1 ]

	mov	ebx,[ dest_area ]
	add	edi,eax
	imul    ebx,edx
	lea	edi,[ edi + ebx - 1]

       test	[ trans ],1
       jnz	??backward_Blit_trans

        cmp	eax,15
        jl	??backward_loop_bytes

??backward_loop_dword:
	push	edi
	push	esi
	lea	ecx,[edi+1]
	mov	ebx,eax
	and	ecx,3
	sub	ebx,ecx
	rep	movsb
	sub	esi,3
	mov	ecx,ebx
 	sub	edi,3
	shr	ecx,2
	rep	movsd
	mov	ecx,ebx
	add	esi,3
	add	edi,3
	and	ecx,03h
	rep	movsb
	pop	esi
	pop	edi
        sub	esi,[ source_area ]
        sub	edi,[ dest_area ]
	dec	edx
	jge	??backward_loop_dword
	cld
	ret

??backward_loop_bytes:
	push	edi
	mov	ecx,eax
	push	esi
	rep	movsb
	pop	esi
	pop	edi
        sub	esi,[ source_area ]
        sub	edi,[ dest_area ]
	dec	edx
	jge	??backward_loop_bytes
	cld
	ret

??backward_Blit_trans:
       mov	ecx,eax
       and	ecx,01fh
       lea	ecx,[ ecx + ecx * 4 ]
       neg	ecx
       shr	eax,5
       lea	ecx,[ ??back_transp_reference + ecx * 2 ]
       mov	[ y1_pixel ],ecx

??backward_loop_trans:
       mov	ecx,eax
       push	edi
       push	esi
       jmp	[ y1_pixel ]
??backward_trans_line:
       REPT	32
       local	transp_pixel
       		mov	bl,[ esi ]
       		test	bl,bl
       		jz	transp_pixel
       		mov	[ edi ],bl
    	    transp_pixel:
       		dec	esi
	    	dec	edi
	ENDM
    ??back_transp_reference:
       dec	ecx
       jge	??backward_trans_line
       pop	esi
       pop	edi
       sub	esi,[ source_area ]
       sub	edi,[ dest_area ]
       dec	edx
       jge	??backward_loop_trans
       cld
       ret

??real_out:
       ret
       ENDP	Linear_Blit_To_Linear

END
