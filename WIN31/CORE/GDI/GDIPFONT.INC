;/*	GDIPFONT.INC

APP_HACK_CALL_TT_DEVICE 	equ	10h
APP_HACK_IGNORE_DUPE_RASTER	equ	200h
APP_HACK_ENUM_HELV_N_TMS_RMN	equ	1000h
APP_HACK_ENUM_TT_NOT_DEVICE	equ	2000h

PF_BITS_IS_ADDRESS	equ	04h
PF_ENCAPSULATED 	equ	80h

;These bits in the dfType give the fonttype -
; raster, vector, other1, other2.
PF_RASTER_TYPE		equ	0
PF_VECTOR_TYPE		equ	1
PF_OTHER1_TYPE		equ	2
PF_ENGINE_TYPE		equ	3
PF_OTHER2_TYPE		equ	3


; This is the "client data" we send down to the device for font 
; enumeration.  It's how we keep track.
DeviceData struc
	ddhDC		dw	0	; DC being enumerated
	ddlpClientData	dd	0	; app's data
	ddlpfnCallback	dd	0	; app's callback
	ddCalledBack	dw	0	; 1 --> something's been enumerated
	ddMapMode	dw	0	; mapping mode of DC	
	ddFaceName	dw	0	; 0 -> no facename, else facename
	ddAppHacks	dw	0	; app hack enum flags
DeviceData ends


ifdef DBCS_WIFE
PF_EXTERNAL_FONT	equ	8
;It's not for fdType, it's for lfPitchAndFamily
PF_SPECIALFLAG_IGNORE_DESCENT	equ	08h
endif

; The amounts to shift by when we're putting the type and device
; specificness into the text metric in GetTextMetrics and EnumFonts.
PANDFTYPESHIFT		equ	1

; A mask to get just the type from physical font.
PF_TYPE_MASK		equ	3

; This bit in the dfType field signals that the font is device realized.
PF_DEVICE_REALIZED      equ     08h
PF_ENGINE_FONT          equ     02h     ;sets "is scalable font" bit

; This bit in the pfPitchAndFamily denotes variable pitchedness

PF_VARIABLE_PITCH	equ	1

	if	0
*/

/*	This bit in the dfType field signals that the dfBitsOffset field */
/*	is an absolute memory address and should not be altered.	 */

#define PF_BITS_IS_ADDRESS	4
#define PF_ENCAPSULATED_FONT	0x80


/*	These bits in the dfType give the fonttype -			*/
/*	raster, vector, other1, other2. 				*/

#define PF_RASTER_TYPE		0
#define PF_VECTOR_TYPE		1
#define PF_OTHER1_TYPE		2
#define PF_ENGINE_TYPE		3
#define PF_OTHER2_TYPE		3

#ifdef DBCS_WIFE
/* This bit in the dfType field signals that the font is not managed by */
/* GDI, and is not a device font, but a WIFE font. */
#define PF_EXTERNAL_FONT	8
/* It's not for fdType, it's for lfPitchAndFamily */
#define PF_SPECIALFLAG_IGNORE_DESCENT 8
#endif


/*	The amounts to shift by when we're putting the type and device  */
/*	specificness into the text metric in GetTextMetrics and 	*/
/*	EnumFonts.							*/

#define PANDFTYPESHIFT	1

/*	A mask to get just the type from physical font. 		*/

#define PF_TYPE_MASK	3

#define PF_VARIABLE_PITCH	1

/*	The size to allocate for the dfMaps field in the physical font. */

#ifndef DF_MAPSIZE
#define DF_MAPSIZE	1
#endif

/*
	endif

;***************************************************************************
;
; Font data structure passed to OEM routines.
; Refer to section 6.2 FONTINFO of the adaptation guide
; for a complete description.
;
;!!!! NOTE:
;!!!!	the C and ASM definitions do not match at the end
;!!!!	the ASM version is for raster fonts, and the C version is for
;!!!!	    vector fonts.
;***************************************************************************

DeviceFont	struc							    ;*/ typedef     struct  {	       /*
  dfType	    dw	    0	; Type field for the font.		    ;*/ short	    dfType;	       /*
  dfPoints	    dw	    0	; Point size of font.			    ;*/ short	    dfPoints;	       /*
  dfVertRes	    dw	    0	; Vertical digitization.		    ;*/ short	    dfVertRes;	       /*
  dfHorizRes	    dw	    0	; Horizontal digitization.		    ;*/ short	    dfHorizRes;        /*
  dfAscent	    dw	    0	; Baseline offset from char cell top.	    ;*/ short	    dfAscent;	       /*
  dfInternalLeading dw	    0	; Internal leading included in font	    ;*/ short	    dfInternalLeading; /*
  dfExternalLeading dw	    0	; Prefered extra space between lines	    ;*/ short	    dfExternalLeading; /*
  dfItalic	    db	    0	; Flag specifying if italic.		    ;*/ Byte	    dfItalic;	       /*
  dfUnderline	    db	    0	; Flag specifying if underlined.	    ;*/ Byte	    dfUnderline;       /*
  dfStrikeOut	    db	    0	; Flag specifying if struck out.	    ;*/ Byte	    dfStrikeOut;       /*
  dfWeight	    dw	    0	; Weight of font.			    ;*/ short	    dfWeight;	       /*
  dfCharSet	    db	    0	; Character set of font.		    ;*/ Byte	    dfCharSet;	       /*
  dfPixWidth	    dw	    0	; Width field for the font.		    ;*/ short	    dfPixWidth;        /*
  dfPixHeight	    dw	    0	; Height field for the font.		    ;*/ short	    dfPixHeight;       /*
  dfPitchAndFamily  db	    0	; Flag specifying pitch and family.	    ;*/ Byte	    dfPitchAndFamily;  /*
  dfAvgWidth	    dw	    0	; Average character width.		    ;*/ short	    dfAvgWidth;        /*
  dfMaxWidth	    dw	    0	; Maximum character width.		    ;*/ short	    dfMaxWidth;        /*
  dfFirstChar	    db	    0	; First character in the font.		    ;*/ Byte	    dfFirstChar;       /*
  dfLastChar	    db	    0	; Last character in the font.		    ;*/ Byte	    dfLastChar;        /*
  dfDefaultChar     db	    0	; Default character for out of range.	    ;*/ Byte	    dfDefaultChar;     /*
  dfBreakChar	    db	    0	; Character to define wordbreaks.	    ;*/ Byte	    dfBreakChar;       /*
  dfWidthBytes	    dw	    0	; Number of bytes in each row.		    ;*/ short	    dfWidthBytes;      /*
  dfDevice	    dd	    0	; Offset to device name.		    ;*/ DWORD	    dfDevice;	       /*
  dfFace	    dd	    0	; Offset to face name.			    ;*/ DWORD	    dfFace;	       /*
  dfBitsPointer     dd	    0	; Bits pointer. 			    ;*/ DWORD	    dfBitsPointer;     /*
  dfBitsOffset	    dd	    0	; Offset to the begining of the bitmap.     ;*/ DWORD	    dfBitsOffset;      /*
				; On the disk, this is relative to the
				; begining of the file. In memory this is
				; relative to the begining of this structure.
  dfFiller	    db	    0	; Area for storing the character offsets,   ;*//* no filler for vector fonts *//*
  dfCharOffset	    dw	    0	; Area for storing the character offsets,   ;*/ Byte	    dfMaps[DF_MAPSIZE];/*
				; facename, device name (opt), and bitmap.
DeviceFont	ends							    ;*/ } PHYSFONTTYPE; 	       /*

ScalableFont	struc							    ;*/ typedef     struct  {	       /*
    dfDeviceFontHeader	db  (dfWidthBytes-dfType) dup(0)		    ;*/ short	    dfType;	       /*
									    ;*/ short	    dfPoints;	       /*
									    ;*/ short	    dfVertRes;	       /*
									    ;*/ short	    dfHorizRes;        /*
									    ;*/ short	    dfAscent;	       /*
									    ;*/ short	    dfInternalLeading; /*
									    ;*/ short	    dfExternalLeading; /*
									    ;*/ Byte	    dfItalic;	       /*
									    ;*/ Byte	    dfUnderline;       /*
									    ;*/ Byte	    dfStrikeOut;       /*
									    ;*/ short	    dfWeight;	       /*
									    ;*/ Byte	    dfCharSet;	       /*
									    ;*/ short	    dfPixWidth;        /*
									    ;*/ short	    dfPixHeight;       /*
									    ;*/ Byte	    dfPitchAndFamily;  /*
									    ;*/ short	    dfAvgWidth;        /*
									    ;*/ short	    dfMaxWidth;        /*
									    ;*/ Byte	    dfFirstChar;       /*
									    ;*/ Byte	    dfLastChar;        /*
									    ;*/ Byte	    dfDefaultChar;     /*
									    ;*/ Byte	    dfBreakChar;       /*
    dfFlags		db  0	;needed for word alignment		    ;*/ Byte	    dfFlags;	       /*
    dfMinSize		dw  0	;Minimum height [ppEM] font can be used.    ;*/ short	    dfMinSize;	       /*
    dfCharBias		dw  0						    ;*/ short	    dfCharBias;        /*
    dfFamilyAtom	dw  0	;Atom of family name of font		    ;*/ short	    dfFamilyAtom;      /*
    dfFaceAtom		dw  0	;Atom of face name of font		    ;*/ short	    dfFaceAtom;        /*
    dfSubFaceAtom	dw  0	;Atom of sub family name of font	    ;*/ short	    dfSubFaceAtom;     /*
    dfSizeEM		dw  0	;N design units of font 		    ;*/ short	    dfSizeEM;	       /*
    dfMaxBaselineExt	dw  0	;N cell height of font			    ;*/ short	    dfMaxBaselineExt;  /*
ScalableFont	ends							    ;*/ } SCALABLEFONTTYPE;	       /*

if  0
*/

#if 0
union {
    struct {
	short	dfType;
	short	dfPoints;
	short	dfVertRes;
	short	dfHorizRes;
	short	dfAscent;
	short	dfInternalLeading;
	short	dfExternalLeading;
	Byte	dfItalic;
	Byte	dfUnderline;
	Byte	dfStrikeOut;
	short	dfWeight;
	Byte	dfCharSet;
	short	dfPixWidth;
	short	dfPixHeight;
	Byte	dfPitchAndFamily;
	short	dfAvgWidth;
	short	dfMaxWidth;
	Byte	dfFirstChar;
	Byte	dfLastChar;
	Byte	dfDefaultChar;
	Byte	dfBreakChar;
	short	dfWidthBytes;
	DWORD	dfDevice;
	DWORD	dfFace;
	DWORD	dfBitsPointer;
	DWORD	dfBitsOffset;
	Byte	dfMaps[DF_MAPSIZE];
    };
    struct {
	short	efType;
	short	efPoints;
	short	efVertRes;
	short	efHorizRes;
	short	efAscent;
	short	efInternalLeading;
	short	efExternalLeading;
	Byte	efItalic;
	Byte	efUnderline;
	Byte	efStrikeOut;
	short	efWeight;
	Byte	efCharSet;
	short	efPixWidth;
	short	efPixHeight;
	Byte	efPitchAndFamily;
	short	efAvgWidth;
	short	efMaxWidth;
	Byte	efFirstChar;
	Byte	efLastChar;
	Byte	efDefaultChar;
	Byte	efBreakChar;
	Byte	efFlags;
	short	efMinSize;
	short	efCharBias;
	short	efFamilyAtom;
	short	efFaceAtom;
	short	efSubFaceAtom;
    };
} SUPERFONTTYPE;

#endif
/*
endif

FontTrans	struc							    ;*/ typedef     struct  {	       /*
  ftHeight	      dw    0						    ;*/ short	ftHeight;	       /*
  ftWidth	      dw    0						    ;*/ short	ftWidth;	       /*
  ftEscapement	      dw    0						    ;*/ short	ftEscapement;	       /*
  ftOrientation       dw    0						    ;*/ short	ftOrientation;	       /*
  ftWeight	      dw    0						    ;*/ short	ftWeight;	       /*
  ftItalic	      db    0						    ;*/ Byte	ftItalic;	       /*
  ftUnderline	      db    0						    ;*/ Byte	ftUnderline;	       /*
  ftStrikeOut	      db    0						    ;*/ Byte	ftStrikeOut;	       /*
  ftOutPrecision      db    0						    ;*/ Byte	ftOutPrecision;        /*
  ftClipPrecision     db    0						    ;*/ Byte	ftClipPrecision;       /*
  ftAccelerator       dw    0						    ;*/ WORD	ftAccelerator;	       /*
  ftOverhang	      dw    0						    ;*/ short	ftOverhang;	       /*
FontTrans	ends							    ;*/ } FONTTRANSTYPE;	       /*




TEXTMETRIC	struc							    ;*/ typedef struct {	       /*
  tmHeight		dw  0	    ; Ascent+Descent			    ;*/ short	  tmHeight;	       /*
  tmAscent		dw  0	    ; Pixels above the baseline 	    ;*/ short	  tmAscent;	       /*
  tmDescent		dw  0	    ; Pixels below the baseline 	    ;*/ short	  tmDescent;	       /*
  tmInternalLeading	dw  0	    ; Internal leading included in font     ;*/ short	  tmInternalLeading;   /*
  tmExternalLeading	dw  0	    ; Prefered extra space between lines    ;*/ short	  tmExternalLeading;   /*
  tmAveCharWidth	dw  0	    ; Of the letter 'X' 		    ;*/ short	  tmAveCharWidth;      /*
  tmMaxCharWidth	dw  0						    ;*/ short	  tmMaxCharWidth;      /*
  tmWeight		dw  0						    ;*/ short	  tmWeight;	       /*
  tmItalic		db  0						    ;*/ Byte	  tmItalic;	       /*
  tmUnderlined		db  0						    ;*/ Byte	  tmUnderlined;        /*
  tmStruckOut		db  0						    ;*/ Byte	  tmStruckOut;	       /*
  tmFirstChar		db  0						    ;*/ Byte	  tmFirstChar;	       /*
  tmLastChar		db  0						    ;*/ Byte	  tmLastChar;	       /*
  tmDefaultChar 	db  0	    ; dfDefaultChar+dfFirstChar 	    ;*/ Byte	  tmDefaultChar;       /*
  tmBreakChar		db  0	    ; dfBreakChar+dfFirstChar		    ;*/ Byte	  tmBreakChar;	       /*
  tmPitchAndFamily	db  0	    ; Low bit zero if fixed pitch, one if   ;*/ Byte	  tmPitchAndFamily;    /*
				    ; variable. Family in high nibble.
  tmCharSet		db  0						    ;*/ Byte	  tmCharSet;	       /*
  tmOverhang		dw  0						    ;*/ short	  tmOverhang;	       /*
  tmDigitizedAspectX	dw  0	    ; Digitization aspect ratio 	    ;*/ short	  tmDigitizedAspectX;  /*
  tmDigitizedAspectY	dw  0	    ; in X and Y.			    ;*/ short	  tmDigitizedAspectY;  /*
TEXTMETRIC     ends							    ;*/ } TEXTMETRICTYPE;	       /*

NEWTEXTMETRIC	struc
    ntmTextMetric	db  (size TEXTMETRIC) dup(0)
    ntmFlags		dd  0	    ;various font flags
    ntmSizeEM		dw  0	    ;N size of EM
    ntmCellHeight	dw  0	    ;N height of font
    ntmAvgWidth 	dw  0	    ;N average width of font
NEWTEXTMETRIC	ends


EXTTEXTMETRIC	   struc						       ;*/ typedef struct {		  /*
  etmSize		 dw  0	     ; size of structure in bytes	       ;*/ short     etmSize;		  /*
  etmPointSize		 dw  0	     ; nominal point size in twips	       ;*/ short     etmPointSize;	  /*
  etmOrientation	 dw  0	     ; 1 = portrait, 2 = landscape,  0 = both  ;*/ short     etmOrientation;	  /*
  etmMasterHeight	 dw  0	     ; size for exact extent table values      ;*/ short     etmMasterHeight;	  /*
  etmMinScale		 dw  0	     ; minimum value valid for userSize        ;*/ short     etmMinScale;	  /*
  etmMaxScale		 dw  0	     ; maximum value valid for userSize        ;*/ short     etmMaxScale;	  /*
  etmMasterUnits	 dw  0	     ; # units per em of the masterSize        ;*/ short     etmMasterUnits;	  /*
  etmCapHeight		 dw  0	     ; height of upper case chars in font      ;*/ short     etmCapHeight;	  /*
  etmXHeight		 dw  0	     ; height of lower case chars (of 'x')     ;*/ short     etmXHeight;	  /*
  etmLowerCaseAscent	 dw  0	     ; distance above baseline of ascenders    ;*/ short     etmLowerCaseAscent;  /*
  etmLowerCaseDescent	 dw  0	     ; distance below baseline of descenders   ;*/ short     etmLowerCaseDescent; /*
  etmSlant		 dw  0	     ; angle in degrees ccw from vertical      ;*/ short     etmSlant;		  /*
  etmSuperScript	 dw  0	     ; Y offset for superscript chars (negative) ;*/ short     etmSuperScript;    /*
  etmSubScript  	 dw  0	     ; Y offset for subscript chars (positive) ;*/ short     etmSubScript;	  /*
  etmSuperScriptSize	 dw  0	     ; recommended size of superscript chars   ;*/ short     etmSuperScriptSize;  /*
  etmSubScriptSize	 dw  0	     ; recommended size of subscript chars     ;*/ short     etmSubScriptSize;	  /*
  etmUnderlineOffset	 dw  0	     ; offset down from baseline of underline  ;*/ short     etmUnderlineOffset;  /*
  etmUnderlineWidth	 dw  0	     ; thickness of underline (in font units)  ;*/ short     etmUnderlineWidth;   /*
  etmDoubleUpperUnderlineOffset  dw  0	     ;				       ;*/ short     etmDoubleUpperUnderlineOffset; /*
  etmDoubleLowerUnderlineOffset  dw  0	     ;				       ;*/ short     etmDoubleLowerUnderlineOffset; /*
  etmDoubleUpperUnderlineWidth	 dw  0	     ;				       ;*/ short     etmDoubleUpperUnderlineWidth; /*
  etmDoubleLowerUnderlineWidth	 dw  0	     ;				       ;*/ short     etmDoubleLowerUnderlineWidth; /*
  etmStrikeOutOffset	 dw  0	     ; offset up from baseline of strikeout    ;*/ short     etmStrikeOutOffset;  /*
  etmStrikeOutWidth	 dw  0	     ; thickness of strikeout bar	       ;*/ short     etmStrikeOutWidth;   /*
  etmNKernPairs 	 dw  0	     ; number of kerning pairs		       ;*/ WORD      etmNKernPairs;	  /*
  etmNKernTracks	 dw  0	     ; number of kerning tracks 	       ;*/ WORD      etmNKernTracks;	  /*
EXTTEXTMETRIC	  ends							       ;*/ } EXTTEXTMETRICTYPE, FAR *LPEXTTEXTMETRIC; /*

	if	0
*/
#define TEXTMETRIC TEXTMETRICTYPE
#define EXTTEXTMETRIC EXTTEXTMETRICTYPE
/*
	endif


;*/
