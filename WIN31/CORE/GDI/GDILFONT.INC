;/*	GDILFONT.INC


;	Various constants for defining a logical font.

OUT_DEFAULT_PRECIS	equ	0
OUT_STRING_PRECIS	equ	1
OUT_CHARACTER_PRECIS	equ	2
OUT_STROKE_PRECIS	equ	3
OUT_TT_PRECIS		equ	4
OUT_DEVICE_PRECIS	equ	5
OUT_RASTER_PRECIS	equ	6
OUT_TT_ONLY_PRECIS	equ	7

CLIP_DEFAULT_PRECIS	equ	0
CLIP_CHARACTER_PRECIS	equ	1
CLIP_STROKE_PRECIS	equ	2
CLIP_MASK		equ	0Fh
CLIP_LH_ANGLES		equ	10h
CLIP_EMBEDDED		equ	80h

DEFAULT_QUALITY 	equ	0
DRAFT_QUALITY		equ	1
PROOF_QUALITY		equ	2

DEFAULT_PITCH		equ	0
FIXED_PITCH		equ	1
VARIABLE_PITCH		equ	2
PITCH_MASK		equ	03h	;use to get rid of any extra accel bits

ANSI_CHARSET		equ	0
DEFAULT_CHARSET 	equ	1
SYMBOL_CHARSET		equ	2
OEM_CHARSET		equ	255

ifdef DBCS
SHIFTJIS_CHARSET	equ	128	; for Japan
HANGEUL_CHARSET 	equ	129	; for Korea
CHINESEBIG5_CHARSET	equ	136	; for Taiwan
endif


;	GDI font families.
FF_DONTCARE		equ 00000000b	; Don't care or don't know.
FF_ROMAN		equ 00010000b	; Variable stroke width, serifed.
					; Times Roman, Century Schoolbook, etc.
FF_SWISS		equ 00100000b	; Variable stroke width, sans-serifed.
					; Helvetica, Swiss, etc.
FF_MODERN		equ 00110000b	; Constant stroke width, serifed or sans-serifed.
					; Pica, Elite, Courier, etc.
FF_SCRIPT		equ 01000000b	; Cursive, etc.
FF_DECORATIVE		equ 01010000b	; Old English, etc.
FF_MASK 		equ 0F0h

;	Font weights lightest to darkest.
FW_DONTCARE		equ	0d
FW_THIN 		equ	100d
FW_EXTRALIGHT		equ	200d
FW_LIGHT		equ	300d
FW_NORMAL		equ	400d
FW_MEDIUM		equ	500d
FW_SEMIBOLD		equ	600d
FW_BOLD 		equ	700d
FW_EXTRABOLD		equ	800d
FW_HEAVY		equ	900d

FW_ULTRALIGHT		equ	FW_EXTRALIGHT
FW_REGULAR		equ	FW_NORMAL
FW_DEMIBOLD		equ	FW_SEMIBOLD
FW_ULTRABOLD		equ	FW_EXTRABOLD
FW_BLACK		equ	FW_HEAVY


;	Enumeration font types.

RASTER_FONTTYPE 	equ	1
DEVICE_FONTTYPE 	equ	2
ENGINE_FONTTYPE 	equ	4
ifdef DBCS_WIFE
EXTERNAL_FONTTYPE	equ	8
endif

NameSubstData	struc
    nsdGivenName	dw  0
    nsdReplacementName	dw  0
NameSubstData	ends

;	constants for defining a logical font

LF_FACESIZE		equ	32
LF_TT_FACESIZE		equ	64
	if	0

/*	Various constants for defining a logical font.			*/

#define OUT_DEFAULT_PRECIS	0
#define OUT_STRING_PRECIS	1
#define OUT_CHARACTER_PRECIS	2
#define OUT_STROKE_PRECIS	3
#define OUT_TT_PRECIS		4
#define OUT_DEVICE_PRECIS	5
#define OUT_RASTER_PRECIS	6
#define OUT_TT_ONLY_PRECIS	7

#define CLIP_DEFAULT_PRECIS	0
#define CLIP_CHARACTER_PRECIS	1
#define CLIP_STROKE_PRECIS	2
#define CLIP_MASK		0x0f
#define CLIP_LH_ANGLES		0x10
#define CLIP_EMBEDDED		0x80

#define DEFAULT_QUALITY 	0
#define DRAFT_QUALITY		1
#define PROOF_QUALITY		2

#define DEFAULT_PITCH		0
#define FIXED_PITCH		1
#define VARIABLE_PITCH		2
#define PITCH_MASK		0x03

#define ANSI_CHARSET		0
#define SYMBOL_CHARSET		2
#define OEM_CHARSET		255
#ifdef DBCS
#define	SHIFTJIS_CHARSET	128
#define HANGEUL_CHARSET 	129
#define CHINESEBIG5_CHARSET	136
#endif


/*	GDI font families.						*/
#define FF_DONTCARE	(0<<4)	/* Don't care or don't know.		*/
#define FF_ROMAN	(1<<4)	/* Variable stroke width, serifed.	*/
				/* Times Roman, Century Schoolbook, etc.*/
#define FF_SWISS	(2<<4)	/* Variable stroke width, sans-serifed. */
				/* Helvetica, Swiss, etc.		*/
#define FF_MODERN	(3<<4)	/* Constant stroke width, serifed or sans-serifed. */
				/* Pica, Elite, Courier, etc.		*/
#define FF_SCRIPT	(4<<4)	/* Cursive, etc.			*/
#define FF_DECORATIVE	(5<<4)	/* Old English, etc.			*/
#define FF_MASK 	0xF0


/*	Font weights lightest to darkest.				*/
#define FW_DONTCARE		0
#define FW_THIN 		100
#define FW_EXTRALIGHT		200
#define FW_LIGHT		300
#define FW_NORMAL		400
#define FW_MEDIUM		500
#define FW_SEMIBOLD		600
#define FW_BOLD 		700
#define FW_EXTRABOLD		800
#define FW_HEAVY		900

#define FW_ULTRALIGHT		FW_EXTRALIGHT
#define FW_REGULAR		FW_NORMAL
#define FW_DEMIBOLD		FW_SEMIBOLD
#define FW_ULTRABOLD		FW_EXTRABOLD
#define FW_BLACK		FW_HEAVY


/*	Enumeration font types. 					*/
#define RASTER_FONTTYPE 	1
#define DEVICE_FONTTYPE 	2
#define ENGINE_FONTTYPE 	4
#ifdef	DBCS_WIFE
#define EXTERNAL_FONTTYPE	8
#endif


/*	The size to allocate for lfFaceName in the logical font.	*/

#define LF_FACESIZE	32
#define LF_TT_FACESIZE	64

/*
	endif



LogFont 	struc							    ;*/ typedef     struct  {	     /*
  lfHeight	      dw    0						    ;*/ short	  lfHeight;	     /*
  lfWidth	      dw    0						    ;*/ short	  lfWidth;	     /*
  lfEscapement	      dw    0						    ;*/ short	  lfEscapement;      /*
  lfOrientation       dw    0						    ;*/ short	  lfOrientation;     /*
  lfWeight	      dw    0						    ;*/ short	  lfWeight;	     /*
  lfItalic	      db    0						    ;*/ Byte	  lfItalic;	     /*
  lfUnderline	      db    0						    ;*/ Byte	  lfUnderline;	     /*
  lfStrikeOut	      db    0						    ;*/ Byte	  lfStrikeOut;	     /*
  lfCharSet	      db    0						    ;*/ Byte	  lfCharSet;	     /*
  lfOutPrecision      db    0						    ;*/ Byte	  lfOutPrecision;    /*
  lfClipPrecision     db    0						    ;*/ Byte	  lfClipPrecision;   /*
  lfQuality	      db    0						    ;*/ Byte	  lfQuality;	     /*
  lfPitchAndFamily    db    0						    ;*/ Byte	  lfPitchAndFamily;  /*
  lfFaceName	      db    0	; A variable length field for the face name.;*/ Byte	  lfFaceName[1];     /*
LogFont 	ends							    ;*/ } LOGFONTTYPE;		     /*

MapLogFont 	struc							    ;*/ typedef     struct  {	     /*
  mlfHeight	      dw    0						    ;*/ short	  mlfHeight;	     /*
  mlfWidth	      dw    0						    ;*/ short	  mlfWidth;	     /*
  mlfEscapement	      dw    0						    ;*/ short	  mlfEscapement;     /*
  mlfOrientation      dw    0						    ;*/ short	  mlfOrientation;    /*
  mlfWeight	      dw    0						    ;*/ short	  mlfWeight;	     /*
  mlfItalic	      db    0						    ;*/ Byte	  mlfItalic;	     /*
  mlfUnderline	      db    0						    ;*/ Byte	  mlfUnderline;	     /*
  mlfStrikeOut	      db    0						    ;*/ Byte	  mlfStrikeOut;	     /*
  mlfCharSet	      db    0						    ;*/ Byte	  mlfCharSet;	     /*
  mlfOutPrecision     db    0						    ;*/ Byte	  mlfOutPrecision;   /*
  mlfClipPrecision    db    0						    ;*/ Byte	  mlfClipPrecision;  /*
  mlfQuality	      db    0						    ;*/ Byte	  mlfQuality;	     /*
  mlfPitchAndFamily   db    0						    ;*/ Byte	  mlfPitchAndFamily; /*

  mlfFaceName	      db    LF_TT_FACESIZE dup(0)			    ;*/ Byte	  mlfFaceName[LF_TT_FACESIZE]; /*
  mlfFaceAtom	      dw    0						    ;*/ short	  mlfFaceAtom; 	     /*
  mlfLogicalHeight    dw    0						    ;*/ short	  mlfLogicalHeight;  /*
  mlfLogicalWidth     dw    0						    ;*/ short	  mlfLogicalWidth;   /*
  mlfSubstAtom	      dw    0						    ;*/ short	  mlfSubstAtom;      /*
ifdef DBCS_VERT       ;Feb.5,1991 AkiraK, To support vertical font
  mlfVerticalFlag     dw    0
if 0
*/
#ifdef DBCS_VERT
  short     mlfVerticalFlag;
#endif
/*
endif
endif
MapLogFont	ends							    ;*/ } MAPLOGFONTTYPE;	     /*


	if	0
*/
#define LOGFONT LOGFONTTYPE
/*
	endif



ILFONTBLK	struc							    ;*/ typedef     struct  {	    /*
  ilFontHead	  db	SIZE ilObjHead dup (?)				    ;*/ ILOBJHEAD   ilFontHead;     /*
  ilFontOverhead  db	SIZE LogFont dup (?)				    ;*/ LOGFONTTYPE ilFontOverhead; /*
ILFONTBLK	 ends							    ;*/ } ILFONTBLK;		    /*



;*/
