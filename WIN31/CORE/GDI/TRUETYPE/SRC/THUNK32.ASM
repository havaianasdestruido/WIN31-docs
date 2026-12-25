        page    ,132
;------------------------------Module-Header--------------------------------;
; Module Name: THUNK32.ASM
;
; Generate the Cruiser thunking lawer for a font driver.
;
; This module create standard 16:16 to 0:32 thunks
;
;
; Created: Monday Nov 30, 1989
; Author: Jean-Francois Peyroux [jeanp]
;
; Copyright (c) 1985, 1986, 1987, 1988, 1989 Microsoft Corporation
;
; History:
;
;       Monday Nov 30, 1989 19:23:00    -by-    Jean-Francois Peyroux [jeanp]
; Wrote it.
;
;---------------------------------------------------------------------------;

	.386

include fd_thk.inc


_TEXT32 SEGMENT  WORD  USE32 PUBLIC 'CODE'

        assume  cs: FLAT

	Thunk32 FdEnable,,0
        Thunk32 FdLoadFontFile,<ArgPtr,ArgLong>,0
	Thunk32 FdUnloadFontFile,<ArgLong>,0
        Thunk32 FdQueryFaces,<ArgLong,ArgLong,ArgPtr,ArgLong,ArgLong,ArgLong>,0
        Thunk32 FdQueryMetrics,<ArgLong,ArgLong,ArgLong,ArgPtr,ArgLong>,0
	Thunk32 FdOpenFontContext,<ArgLong,ArgLong>,0
	Thunk32 FdSetFontContext,<ArgLong,ArgPtr>,0
	Thunk32 FdCloseFontContext,<ArgLong>,0
	Thunk32 FdQueryCharAttr,<ArgLong,ArgPtr,ArgPtr>,1
	Thunk32 FdQueryFaceAttr,<ArgLong,ArgLong,ArgPtr,ArgLong,ArgPtr,ArgShort>,0
	Thunk32 FdClaimFontFile,<ArgPtr>,0
        Thunk32 FdConvertFontFile,<ArgPtr,ArgPtr,ArgPtr>,0

_TEXT32 ENDS


RING2CODE  SEGMENT WORD USE16 PUBLIC 'CODE'

        assume  cs: RING2CODE

	Thunk16 FdEnable,,0
        Thunk16 FdLoadFontFile,<ArgPtr,ArgLong>,0
	Thunk16 FdUnloadFontFile,<ArgLong>,0
        Thunk16 FdQueryFaces,<ArgLong,ArgLong,ArgPtr,ArgLong,ArgLong,ArgLong>,0
        Thunk16 FdQueryMetrics,<ArgLong,ArgLong,ArgLong,ArgPtr,ArgLong>,0
	Thunk16 FdOpenFontContext,<ArgLong,ArgLong>,0
	Thunk16 FdSetFontContext,<ArgLong,ArgPtr>,0
	Thunk16 FdCloseFontContext,<ArgLong>,0
	Thunk16 FdQueryCharAttr,<ArgLong,ArgPtr,ArgPtr>,1
	Thunk16 FdQueryFaceAttr,<ArgLong,ArgLong,ArgPtr,ArgLong,ArgPtr,ArgShort>,0
	Thunk16 FdClaimFontFile,<ArgPtr>,0
	Thunk16 FdConvertFontFile,<ArgPtr,ArgPtr,ArgPtr>,0

RING2CODE  ENDS


;------------------------------Special-thunks-------------------------------;
;
; Generate the special thunking lawer the font driver FdQueryChar function.
;
;---------------------------------------------------------------------------;


;--------------------------------- Private ---------------------------------;
;
; FdQueryCharAttr32
;
; Stack reconstruction routine for Thunks
; Function called from 16 code so ebx does not need to be saved
;
;
; Entry:
;	SS:ESP	   Point to the callers 32 bits param
;
; Returns:
;       none
;
; Registers Destroyed:
;	EAX,EBX
;
; History:
;       Fri 03-Oct-1989 15:36:55 -by-   Jean-francois Peyroux [jeanp]
; Modified ArgLong.
;---------------------------------------------------------------------------;

;
; This macro converts a 16:16 pointer to a flat 0:32 pointer
;
TileToFlat macro  reg16

        ror     e&reg16&,16
        shr     reg16,3
        rol     e&reg16&,16

endm

_TEXT32 SEGMENT USE32 PUBLIC 'CODE'

        extrn   _FdQueryCharAttr32 :near

        assume  cs: FLAT

_CHARATTR	STRUC
cb	   DD	   ?
iQuery	   DD	   ?
gi	   DW	   ?
pBuffer    DD	   ?
cbLen	   DD	   ?
Format	   DD	   ?
_CHARATTR	ENDS

HFC		equ	dword ptr [esp + 12]
PCAT		equ	dword ptr [esp +  8]
PBMM		equ	dword ptr [esp +  4]

FdQueryCharAttr32  proc

; Change the segment pBuffer address to a linear address

	mov	edx, HFC
	mov	ebx, PCAT
	mov	ecx, PBMM
	mov	eax, [ebx].pBuffer		;eax = pBuffer seg
	push	eax				;Save the segmented addr
	TileToFlat  ax				;eax = pBuffer linear
	mov	[ebx].pBuffer,eax		;pBuffer saved in edi


; copy the CHARATTR params

	push	edx				;HFC
	push	ebx				;PCAT
	push	ecx				;PBMM
        call    _FdQueryCharAttr32

; Restore the segmented adress of pBuffer

	pop	[ebx].pBuffer			;revert ebx saved
	ret	12

FdQueryCharAttr32   endp


;------------------------------ Public ---------------------------------;
; Misc check selector functions                                         ;
;									;
; Entry:								;
;									;
; History:								;
;       Monday tue 25, 1990  -by-    Jean-Francois Peyroux [jeanp]      ;
; Wrote it.								;
;-----------------------------------------------------------------------;

;extrn   DosGetSeg : far

        public  _FdCheckSelector

_FdCheckSelector proc near

csl_exit:
        ret

_FdCheckSelector endp

        public  Debugger
Debugger proc near
        int     3
        ret

Debugger endp

        public _SWAPL
_SWAPL  proc near

        pop     ecx
        pop     eax
        xchg    ah, al
        rol     eax, 16
        xchg    ah, al
        jmp     ecx

_SWAPL  endp


_TEXT32 ENDS


        end
