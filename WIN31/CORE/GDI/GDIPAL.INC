
;/*	GDIPAL.INC

; palette definition for app's use

PaletteColor	  struc							;*/ typedef     struct  {		/*
  pcRed		    db    ?	; 					;*/ BYTE pcRed;				/*
  pcGreen	    db    ?	; 					;*/ BYTE pcGreen;			/*
  pcBlue	    db    ?	; 					;*/ BYTE pcBlue;			/*
  pcFlags	    db    ?	; 					;*/ BYTE pcFlags;			/*
PaletteColor	  ends							;*/ } PALETTECOLOR;			/*

PaletteInfo	  struc							;*/ typedef     struct  {		/*
  piVersion	    dw    ?	; 					;*/ WORD piVersion;			/*
  piNumEntries	    dw    ?	; 					;*/ WORD piNumEntries;			/*
  piColors	    db    ?	; 					;*/ PALETTECOLOR piColors[1];		/*
PaletteInfo	  ends							;*/ } PALETTEINFO;		      /*

PalMetaList	  struc							;*/ typedef     struct  {		/*
  pmlNum	    dw    ?	; 					;*/ WORD pmlNum;			/*
  pmlhDC	    dw    ?	; 					;*/ WORD pmlhDC[1];			/*
PalMetaList	  ends							;*/ } PALMETALIST;			/*

;	The internal logical palette consists of the logical object
;	overhead and a global handle to the palette


ilPalette	    struc						    ;*/ typedef struct	{		    /*
  ilPaletteHead	    db	SIZE ilObjHead dup (?)				    ;*/ ILOBJHEAD	   ilPaletteHead;   /*
  ilphPal	    dw	0	; Global handle to real palette		    ;*/ GLOBALHANDLE	   ilphPal;	    /*
  ilpUseCount	    dw	0	; how many times selected in DC		    ;*/ WORD		   ilpUseCount;	    /*
  ilphLDevice	    dw	0	; LDevice that palette is attached to	    ;*/ WORD		   ilphLDevice;	    /*
  ilpFlags	    dw  0	; realization flags of palette		    ;*/ WORD 		   ilpFlags;	    /*
  ilphMetaList	    dw	0	; array of metaDCs that selected palette    ;*/ WORD		   ilphMetaList;    /*
ilPalette	    ends						    ;*/ } ILPALETTE;			    /*

; logical palette maintained by GDI

PaletteEntry	  struc							;*/ typedef     struct  {		/*
  peForeIndex	    dw    ?	; physical index for foreground use	;*/ WORD peForeIndex;			/*
  peCurIndex	    dw    ?	; physical index currently in use	;*/ WORD peCurIndex;			/*
  pePrevIndex	    dw    ?	; physical index previously in use	;*/ WORD pePrevIndex;			/*
  peColor	    db	  SIZE PaletteColor dup (?)	;		;*/ PALETTECOLOR peColor;		/*
PaletteEntry	  ends							;*/ } PALETTEENTRY;			/*
									;*/ typedef PALETTEENTRY FAR *LPPALETTEENTRY;/*

PaletteHeader	  struc							;*/ typedef     struct  {		/*
  phNumEntries	    dw    ?	; 					;*/ WORD phNumEntries;			/*
  phCurRealTime	    dw    ?	; realization ID I am realized for	;*/ WORD phCurRealTime;			/*
  phColors	    db    ?	; 					;*/ PALETTEENTRY phColors[1];		/*
PaletteHeader	  ends							;*/ } PALETTEHEADER;			/*


; SDK Logical Palette

LogPalette	  struc							;*/ typedef     struct  {		/*
  palVersion	    dw    ?	 					;*/ WORD palVersion;		        /*
  palNumEntries	    dw    ?						;*/ WORD palNumEntries;			/*
  palPalEntry 	    db    SIZE PaletteEntry dup(?)			;*/ PALETTEENTRY palPalEntry[1];	/*
LogPalette	  ends							;*/ } LOGPALETTE;			/*
									;*/ typedef LOGPALETTE FAR *LPLOGPALETTE; /*
; device palette maintained by GDI

LDevicePalette	  struc							;*/ typedef     struct  {		/*
  ldpNumEntries	    dw    ?	; total number of entries		;*/ WORD ldpNumEntries;			/*
  ldpNumReserved    dw    ?	; number of current reserved entries	;*/ WORD ldpNumReserved;		/*
  ldpNumDevRes      dw    ?	; number of device reserved entries	;*/ WORD ldpNumDevRes;			/*
  ldpColors	    db	  ?	; the entries				;*/ PALETTECOLOR ldpColors[1];		/*
LDevicePalette	  ends							;*/ } LDEVICEPALETTE;			/*

; palette for communication with device driver

PhysicalPalette	  struc							;*/ typedef     struct  {		/*
  ppalAskRed	    db    ?	; 					;*/ BYTE ppalAskRed;			/*
  ppalAskGreen	    db    ?	; 					;*/ BYTE ppalAskGreen;			/*
  ppalAskBlue	    db    ?	; 					;*/ BYTE ppalAskBlue;			/*

  ppalRealRed	    db    ?	; 					;*/ BYTE ppalRealRed;			/*
  ppalRealGreen	    db    ?	; 					;*/ BYTE ppalRealGreen;			/*
  ppalRealBlue	    db    ?	; 					;*/ BYTE ppalRealBlue;			/*
PhysicalPalette	  ends							;*/ } PHYSICALPALETTE;			/*

Set24Info	    struc						    ;*/ typedef struct	{		/*
    s24Index	dw	0	; peForeIndex or peCurIndex		    ;*/	WORD		    s24Index;	/*
    s24lpLogPal	dd	0	; lp to logical palette to match against    ;*/ PALETTEHEADER FAR * s24lpLogPal;/*
Set24Info	    ends						    ;*/ } SET24INFO;			/*


FB_NEWBACK	equ	0
FB_OLDFORE	equ	1
FB_NEWFORE	equ	2
FB_PREFORE	equ	3

; realization flags for the phFlags field in palette header

PR_BRANDNEW	equ	0
PR_CHANGED	equ	1
PR_REALIZED	equ	2

; flags for palette entries 

PC_RESERVED	equ	01h
PC_EXPLICIT	equ	02h
PC_NOCOLLAPSE	equ	04h
PC_USED		equ	10h
PC_FOREGROUND	equ	20h

DIB_RGB_COLORS	equ	0
DIB_PAL_COLORS	equ	1

SYSPAL_STATIC	equ	1
SYSPAL_NOSTATIC equ	2

        if      0
*/

#define	FB_NEWBACK	0
#define	FB_OLDFORE	1
#define	FB_NEWFORE	2
#define	FB_PREFORE	3

#define	PR_BRANDNEW	0
#define	PR_CHANGED	1
#define	PR_REALIZED	2

/* flags for palette entries */ 

#define PC_RESERVED	0x01
#define PC_EXPLICIT	0x02
#define	PC_NOCOLLAPSE	0x04
#define PC_USED		0x10
#define PC_FOREGROUND	0x20

#define	DIB_RGB_COLORS	0
#define	DIB_PAL_COLORS	1

#define	SYSPAL_STATIC	1
#define	SYSPAL_NOSTATIC 2

typedef HANDLE HPALETTE;

/*
        endif
;*/
