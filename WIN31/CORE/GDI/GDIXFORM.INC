;/*	GDIXFORM.INC

;	Background Mode definitions used by GDI support routines

TRANSPARENT	equ	1
OPAQUE		equ	2



;	Polygonfill Mode definitions used by GDI support routines

ALTERNATE	equ	01h
WINDING 	equ	02h
WDLINE		equ	04h

PolyFillModemin equ	1
PolyFillModemax equ	2



;	StretchBlt Mode definitions used by GDI support routines

BLACKONWHITE	equ	1
WHITEONBLACK	equ	2
COLORONCOLOR	equ	3

StretchBltModemin equ	1
StretchBltModemax equ	2

ROP2min 	equ	1
ROP2max 	equ	16

XformIs1	equ	00000001b
ABSOLUTE	equ	1
RELATIVE	equ	2



;	MapModes

MM_text 	equ	1
MM_medMetric	equ	2
MM_hiMetric	equ	3
MM_medEnglish	equ	4
MM_hiEnglish	equ	5
MM_twips	equ	6
MM_FixedScale	equ	MM_twips

MM_isotropic	equ	7
MM_anisotropic	equ	8

MM_count	equ	MM_anisotropic		;Number of map modes


;   Text Alignment constants used to SetTextAlignment

TA_UPDATECP		    equ 1
TA_NOUPDATECP		    equ 0

TA_RIGHTORCENTERALIGNED     equ 2
TA_CENTERALIGNED	    equ 4
TA_LEFT 		    equ 0
TA_RIGHT		    equ TA_RIGHTORCENTERALIGNED
TA_CENTER		    equ TA_RIGHTORCENTERALIGNED + TA_CENTERALIGNED

TA_BASEORBOTALIGNED	    equ 8
TA_BASEALIGNED		    equ 16
TA_TOP			    equ 0
TA_BOTTOM		    equ TA_BASEORBOTALIGNED
TA_BASELINE		    equ TA_BASEORBOTALIGNED + TA_BASEALIGNED


; flags for extended textout

ETO_GRAYED	equ   1
ETO_OPAQUE	equ   2
ETO_CLIPPED	equ   4

;	Binary raster ops
; R2_BLACK	  equ	  1		  ;  0
; R2_NOTMERGEPEN  equ	  2		  ; DPon
; R2_MASKNOTPEN   equ	  3		  ; DPna
; R2_NOTCOPYPEN   equ	  4		  ; PN
; R2_MASKPENNOT   equ	  5		  ; PDna
  R2_NOT	  equ	  6		  ; Dn
; R2_XORPEN	  equ	  7		  ; DPx
; R2_NOTMASKPEN   equ	  8		  ; DPan
; R2_MASKPEN	  equ	  9		  ; DPa
; R2_NOTXORPEN	  equ	 10		  ; DPxn
; R2_NOP	  equ	 11		  ; D
; R2_MERGENOTPEN  equ	 12		  ; DPno
R2_COPYPEN	equ    13		; P
; R2_MERGEPENNOT  equ	 14		  ; PDno
; R2_MERGEPEN	  equ	 15		  ; DPo
; R2_WHITE	  equ	 16		  ;  1



	if	0
*/

#define TRANSPARENT	1
#define OPAQUE		2

/* used internally by wideline & polygon code */
#define ALTERNATE	0x01
#define WINDING 	0x02
#define WDLINE		0x04

#define BLACKONWHITE	1
#define WHITEONBLACK	2
#define COLORONCOLOR	3

#define ABSOLUTE	1
#define RELATIVE	2

#define MM_text 	1
#define MM_medMetric	2
#define MM_hiMetric	3
#define MM_medEnglish	4
#define MM_hiEnglish	5
#define MM_twips	6
#define MM_FixedScale	MM_twips

#define MM_isotropic	7
#define MM_anisotropic	8

#define MM_count	MM_anisotropic


/*  Binary raster ops */
#define R2_BLACK	    1		    /*	0	*/
#define R2_NOTMERGEPEN	    2		    /* DPon	*/
#define R2_MASKNOTPEN	    3		    /* DPna	*/
#define R2_NOTCOPYPEN	    4		    /* PN	*/
#define R2_MASKPENNOT	    5		    /* PDna	*/
#define R2_NOT		    6		    /* Dn	*/
#define R2_XORPEN	    7		    /* DPx	*/
#define R2_NOTMASKPEN	    8		    /* DPan	*/
#define R2_MASKPEN	    9		    /* DPa	*/
#define R2_NOTXORPEN	   10		    /* DPxn	*/
#define R2_NOP		   11		    /* D	*/
#define R2_MERGENOTPEN	   12		    /* DPno	*/
#define R2_COPYPEN	   13		    /* P	*/
#define R2_MERGEPENNOT	   14		    /* PDno	*/
#define R2_MERGEPEN	   15		    /* DPo	*/
#define R2_WHITE	   16		    /*	1	*/

/*
    Text Alignment constants used to SetTextAlignment
*/

#define     TA_UPDATECP 		1
#define     TA_NOUPDATECP		0

#define     TA_RIGHTORCENTERALIGNED	2
#define     TA_CENTERALIGNED		4
#define     TA_LEFT			0
#define     TA_RIGHT			TA_RIGHTORCENTERALIGNED
#define     TA_CENTER			TA_RIGHTORCENTERALIGNED + TA_CENTERALIGNED

#define     TA_BASEORBOTALIGNED 	8
#define     TA_BASEALIGNED		16
#define     TA_TOP			0
#define     TA_BOTTOM			TA_BASEORBOTALIGNED
#define     TA_BASELINE 		TA_BASEORBOTALIGNED + TA_BASEALIGNED

#define     ETO_GRAYED	    1
#define     ETO_OPAQUE	    2
#define     ETO_CLIPPED     4


/*
	endif
;*/

