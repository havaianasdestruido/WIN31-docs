	page	,132
;------------------------------Module-Header--------------------------------;
; Module Name: FDINIT.ASM						    ;
;									    ;
; General Font driver initialisation routines.				    ;
;									    ;
; Created: Monday Nov 30, 1989						    ;
; Author: Jean-Francois Peyroux [jeanp] 				    ;
;									    ;
; Copyright (c) 1985, 1986, 1987, 1988, 1989 Microsoft Corporation	    ;
;									    ;
; History:								    ;
;									    ;
;	Monday Nov 30, 1989 -by-    Jean-Francois Peyroux [jeanp]	    ;
; Wrote it.								    ;
;									    ;
;---------------------------------------------------------------------------;


;       DefSeg16 is a macro that sets up a segment definition.
;
;       usage:
;               DefSeg16 n,a,co,cl
;       where:
;               n       is the physical name of the segment
;               a       is the alignment, and is optional
;               co      is the combine type, and is optional
;               cl      is the class, and is optional


ifdef   M_I386

	.386

  defSeg16 macro n,a,co,cl
    ifnb <cl>
      n segment USE16 a co '&cl'
    else
      n segment USE16 a co
    endif
  endm

else

        .286

  defSeg16 macro n,a,co,cl
    ifnb <cl>
      n segment a co '&cl'
    else
      n segment a co
    endif
  endm

endif

extrn   FdEnable            :far

ifdef  WINDOWS
  DEFSEG16    _DATA,WORD,PUBLIC,FAR_DATA
  dummy       db    16 dup (?)
  _DATA       ENDS

  DEFSEG16    _TEXT_T2,WORD,PUBLIC,CODE
else

extrn	FdLoadFontFile	    :far
extrn	FdUnloadFontFile    :far
extrn	FdQueryFaces	    :far
extrn   FdQueryMetrics      :far
extrn	FdOpenFontContext   :far
extrn	FdSetFontContext    :far
extrn	FdCloseFontContext  :far
extrn	FdQueryCharAttr     :far
extrn	FdQueryFaceAttr     :far
extrn	FdClaimFontFile     :far
extrn	FdConvertFontFile   :far


DEFSEG16    RING3CODE,WORD,PUBLIC,CODE

FDENTRY     STRUC

	DD	dword ptr FdLoadFontFile
	DD	dword ptr FdQueryFaces
        DD      dword ptr FdQueryMetrics
	DD	dword ptr FdUnloadFontFile
	DD	dword ptr FdOpenFontContext
	DD	dword ptr FdSetFontContext
	DD	dword ptr FdCloseFontContext
	DD	dword ptr FdQueryFaceAttr
	DD	dword ptr FdQueryCharAttr
	DD	dword ptr FdClaimFontFile
	DD	dword ptr FdConvertFontFile

FDENTRY     ENDS

_FdEntry    FDENTRY	<>

FDHEADER    STRUC

    cbLength        DD      size FDHEADER
    strId           DB      'OS/2 FONT DRIVER'
    szTechnology    DB      'Royal font driver                       '
    ulVersion       DD      100h
    ufDeviceCaps    DD      0
    pfdentry_       DD      dword ptr _FdEntry

FDHEADER       ENDS

	public	_FdHeader

_FdHeader      FDHEADER    <>

endif   ;;;; OS2 tables

        assume  cs: nothing

	public	start
start   proc    far

        ;int 3
        pusha               ;This is processor mode independent

        call    fdEnable
        popa                ;This is processor mode independent

ifdef   M_I386
        mov     eax,1
else
        mov     ax,1
endif
        ret

start   endp

ifdef   WINDOWS
  _TEXT_T2    ENDS
else
  RING3CODE   ENDS
endif

        end     start
