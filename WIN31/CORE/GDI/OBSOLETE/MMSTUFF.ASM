	title	Memory Manager stuff
	%out	mmstuff
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: mmstuff.asm
;
; Memory manager stuff.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
ifndef DEBUG
 	include igdi.inc
endif
	.list



	public	LOCALMOVABLE		;memory manager flags
	public	GLOBALMOVABLE
	public	GLOBALMOVABLEZEROED
	public	GLOBALMOVABLENONSHARED
	public	LOCALFIXEDZEROED
	public	LOCALMOVABLEZEROED
	public	GLOBALFIXED
	public	GLOBALMODIFY
	public	GLOBALDISCARDABLEMODIFY
        public  GMEM_FIXEDSHARE
        public  GMEM_MOVESHARE
        public  GMEM_DISCSHARE
        public  GMEM_SHARE
        public  GMEM_MOVEABLE
        public  GMEM_ZEROINIT


;	Memory manager flags

mmMoveable	equ	00000010B	;Object is movable
mmFixed 	equ	00000000B	;Object is fixed
mmZEROOFF	equ	00000000B	;Don`t zero object at allocation time
mmZEROON	equ	01000000B	;Zero object at allocation time
mmShareall	equ	2000h		;Shareable Global memory
mmModify	equ	0080h		;Modify flags
mmDiscardable	equ	0100h		;Discardable object
mmGFixed        equ     2000h           ;GMEM_FIXED
mmShare	        equ     2000h           ;GMEM_SHARE

sBegin	data

staticw GLOBALMOVABLE,mmMoveable+mmZEROOFF+mmShareall
staticw GLOBALMOVABLEZEROED,mmMoveable+mmZEROON+mmShareall
staticw GLOBALMOVABLENONSHARED,mmMoveable+mmZEROOFF
staticw GLOBALFIXED,mmFixed+mmZEROOFF+mmShareall
staticw LOCALMOVABLE,mmMoveable+mmZEROOFF
staticw LOCALFIXEDZEROED,mmFixed+mmZEROON
staticw LOCALMOVABLEZEROED,mmMoveable+mmZEROON
staticw GLOBALDISCARDABLEMODIFY,mmDiscardable+mmModify
staticw GMEM_FIXEDSHARE,mmGFixed
staticw GMEM_MOVESHARE,mmGFixed+mmMoveable 

staticw GLOBALMODIFY,mmModify
staticw GMEM_DISCSHARE,mmShare+mmMoveable+mmDiscardable
staticw GMEM_SHARE,mmShare+mmMoveable
staticw	GMEM_MOVEABLE,mmMoveable	; for reallocating with movement
staticw	GMEM_ZEROINIT,mmZEROON

sEnd	data
end
