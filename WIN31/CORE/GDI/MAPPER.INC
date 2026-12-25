;/*
comment ~
*/

/* Various things we need for mapping fonts in mapfont and fontfit. */


/* The following definitions are the penalty values used by the heuristic
font matcher.  There are both absolute penalties which are added if there
is a non-match for that attribute as well as penalty factors that are
multiplicative based on how far off the candidate font is from the desired
font.  If you change these values, be sure that the values won't overflow
(the maximum unsigned long integer >> NSynthFlags) */

/* The penalty values have the following (unsigned long int) structure:

PPPPPPPP PPPPPPPP PPPPPPIB SUVVVHHH

where P is a bit that is part of the penalty value, I indicates italic
synthesis, BSU indicate bold, strikeout and underline synthesis respectively,
V is the vertical scale factor and H is the horizonal scale factor.  Both
scale factors are 1 biased, meaning that a zero value indicates a scale
factor of 1.
*/

/* Synthesis flags */
#define NSynthFlags	10
#define SYNTHUNDERLINE	0x0040
#define SYNTHSTRIKEOUT	0x0080
#define SYNTHBOLD	0x0100
#define SYNTHITALIC	0x0200

#define HorzSynthMask	7L
#define VertSynthMask	56L
#define LimHorzSynth	5	/* since bloat() limits at 5 */
#define MaxHorzSynth	8
#define MaxVertSynth	8
#define SizeSynthMask	(HorzSynthMask+VertSynthMask)

#define UNUSABLE	0x7FFFFFFFL


#define PCharSet	    0
#define POutPrecisMismatch  1
#define PPitchFixed	    2
#define PFaceName	    3
#define PFaceNameSubst	    4
#define PFamily 	    5
#define PFamilyUnknown	    6
#define PFamilyUnlikely     7
#define PHeightBigger	    8
#define PPitchVariable	    9
#define PFHeightSmaller     10
#define PFHeightBigger	    11
#define PFWidth 	    12
#define PSizeSynth	    13
#define PFUnevenSizeSynth   14
#define PFIntSizeSynth	    15
#define PFAspect	    16
#define PItalic 	    17
#define PItalicSim	    18
#define PFWeight	    19
#define PUnderline	    20
#define PStrikeOut	    21
#define PDefaultPitchFixed  22
#define PSmallPenalty	    23
#define PFVHeightSmaller    24
#define PFVHeightBigger     25
#define DeviceFavor	    26
#define PFVertical	    27		/* KenjiK : '90-08-29 DNW 91 dec */
#define PFWeightNumer	    28
#define PFWeightDenom	    29

#define NUM_WEIGHTS		30
#define NUM_REAL_WEIGHTS	28	/* weights, not multipliers */

#if 0
/*---------------------------------------------------------------*/
#define PCharSet	    (75000L <<NSynthFlags)
#define POutPrecisMismatch  (19000L <<NSynthFlags)
#define PPitchFixed	    (15000L <<NSynthFlags)
#define PFaceName	    (10000L <<NSynthFlags)
#define PFaceNameSubst	    (  500L <<NSynthFlags)
#define PFamily 	    ( 9000L <<NSynthFlags)
#define PFamilyUnknown	    ( 8000L <<NSynthFlags)
#define PFamilyUnlikely     (	50L <<NSynthFlags) /* added 18 oct 91 DNW */
#define PHeightBigger	    (  600L <<NSynthFlags)
#define PPitchVariable	    (  350L <<NSynthFlags)
#define PFHeightSmaller     (  150L <<NSynthFlags)
#define PFHeightBigger	    (  150L <<NSynthFlags)
#define PFWidth 	    (	50L <<NSynthFlags)
#define PSizeSynth	    (	50L <<NSynthFlags)
#define PFUnevenSizeSynth   (	 4L <<NSynthFlags) /* Was 5L before 9/12/86 linsh */
#define PFIntSizeSynth	    (	20L <<NSynthFlags)
#define PFAspect	    (	30L <<NSynthFlags) /* Was 20L on Aug 28. ??? */
#define PItalic 	    (	 4L <<NSynthFlags)
#define PItalicSim	    (	 1L <<NSynthFlags) /* added 18 oct 91 DNW */
#define PFWeight	    (	 3L <<NSynthFlags)
#define PUnderline	    (	 3L <<NSynthFlags)
#define PStrikeOut	    (	 3L <<NSynthFlags)
#define PDefaultPitchFixed  (	 1L <<NSynthFlags)
#define PSmallPenalty	    (	 1L <<NSynthFlags) /* 91 dec DNW */
#define PFVHeightSmaller    (	 2L <<NSynthFlags)
#define PFVHeightBigger     (	 1L <<NSynthFlags)
#define PFVertical	    (	 1L <<NSynthFlags) /* 91 dec DNW for MSKK */
/* Since weights can have such a large range,
   we scale donw their effect in the weighting. */
#define PFWeightNumer	    1
#define PFWeightDenom	    10
/* The amount of penalty by which we will favor device realized fonts. */
#define DeviceFavor	    (	 2L <<NSynthFlags)

/*---------------------------------------------------------------*/
#endif

/* The Logical Font Override type is designed to hold the values used by
the matcher that either aren't present in the logical font format or need
to be modified for either performance or default value computation. */

typedef struct {
    INTEGER Height;		/* In case logical font defaulted */
    WORD    Face;		/* Atomised face name */
}LFOverrideType;


/* For physical fonts realized by the device, some of the values for the
font are determined by the font transform rather than by the font itself.
The mapper must consider the transformed values. Rather than have FitFont
constantly checking if it's looking at a realized font, we will just always
pass in these values via the FONTVALUES structure. */

typedef struct	{
    INTEGER Height;
    INTEGER InternalLeading;
    INTEGER Width;
    INTEGER Weight;
#ifdef JAPAN		// for NEC
    short   Ascent;
#endif
    BYTE    Italic;
    BYTE    Underline;
    BYTE    StrikeOut;
}FONTVALUES;


#define ASPECT_FILTERING 0x00000001
#define NO_SYN_PENALTY	 0x00000002
#define NEC_HACK	 0x00000004

/*
end comment ~

FONT_UNUSABLE_hi	equ	07FFFh
FONT_UNUSABLE_lo	equ	0FFFFh

FontValues	struc	
	fvHeight		dw	?
	fvInternalLeading	dw	?
	fvWidth			dw	?
	fvWeight		dw	?
ifdef	JAPAN		; for NEC
	fvAscent		dw	?
endif
	fvItalic		db	?
	fvUnderline		db	?
	fvStrikeOut		db	?
FontValues	ends

ifdef	JAPAN
MAPFLG_ASPECT_FILTERING	equ	1
MAPFLG_NO_SYN_PENALTY	equ	2
MAPFLG_NEC_HACK		equ	4
endif

PCharSet		equ	0
POutPrecisMismatch	equ	1
PPitchFixed		equ	2
PFaceName		equ	3
PFaceNameSubst		equ	4
PFamily 		equ	5
PFamilyUnknown		equ	6
PFamilyUnlikely 	equ	7
PHeightBigger		equ	8
PPitchVariable		equ	9
PFHeightSmaller 	equ	10
PFHeightBigger		equ	11
PFWidth 		equ	12
PSizeSynth		equ	13
PFUnevenSizeSynth	equ	14
PFIntSizeSynth		equ	15
PFAspect		equ	16
PItalic 		equ	17
PItalicSim		equ	18
PFWeight		equ	19
PUnderline		equ	20
PStrikeOut		equ	21
PDefaultPitchFixed	equ	22
PSmallPenalty		equ	23
PFVHeightSmaller	equ	24
PFVHeightBigger 	equ	25
DeviceFavor		equ	26
PFVertical		equ	27	; KenjiK : '90-08-29 DNW 91 dec
PFWeightNumer		equ	28
PFWeightDenom		equ	29

NUM_WEIGHTS		equ	30
NUM_REAL_WEIGHTS	equ	28	; weights, not multipliers

NSynthFlags		equ	10

SYNTHUNDERLINE		equ	0040h
SYNTHSTRIKEOUT		equ	0080h
SYNTHBOLD		equ	0100h
SYNTHITALIC		equ	0200h

HorzSynthMask		equ	7
VertSynthMask		equ	56

LimHorzSynth		equ	5	; since bloat() limits at 5
MaxHorzSynth		equ	8
MaxVertSynth		equ	8
SizeSynthMask		equ	(HorzSynthMask+VertSynthMask)

ASPECT_FILTERING_hi	equ	00000h
ASPECT_FILTERING_lo	equ	00001h
;*/
