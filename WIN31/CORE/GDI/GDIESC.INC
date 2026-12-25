;/*     gdiesc.inc  - Escape constants


NEWFRAME          equ     1
ABORTPIC          equ     2
ESC_ABORTDOC      equ     2
NEXTBAND          equ     3
SETCOLORTABLE     equ     4
GETCOLORTABLE     equ     5
FLUSHOUTPUT       equ     6
DRAFTMODE         equ     7
QUERYESCSUPPORT   equ     8
SETPRINTERDC	  equ	  9
ESC_SETABORTPROC  equ     9
ESC_STARTDOC      equ     10
ESC_ENDDOC        equ     11
GETPHYSPAGESIZE   equ     12
GETPRINTINGOFFSET equ     13
GETSCALINGFACTOR  equ     14
MFCOMMENT         equ     15
GETPENWIDTH       equ     16
SETCOPYCOUNT      equ     17
SELECTPAPERSOURCE equ     18
PASSTHROUGH       equ     19
DEVICEDATA        equ     19
GETTECHNOLGY	  equ	  20
GETTECHNOLOGY	  equ	  20
SETENDCAP	  equ	  21
SETLINECAP	  equ	  21
SETLINEJOIN	  equ	  22
SETMITERLIMIT	  equ	  23
BANDINFO	  equ	  24
DRAWPATTERNRECT   equ	  25
GETVECTORPENSIZE  equ	  26
GETVECTORBRUSHSIZE equ	  27
ENABLEDUPLEX      equ     28
GETSETPAPERBINS   equ     29
GETSETPAPERORIENTATION equ 30
ENUMPAPERBINS      equ    31
SETDIBSCALING	   equ 	  32
EPSPRINTING        equ 	  33
ENUMPAPERMETRICS   equ 	  34
GETSETPAPERMETRICS equ 	  35
POSTSCRIPT_DATA	   equ 	  37
POSTSCRIPT_IGNORE  equ 	  38
MOUSETRAILS	   equ 	  39

QUERYROPSUPPORT	   equ 	  40
SELECTDIB	   equ	  41

INCLUDEDOC	   equ	  50

RESETDEVICE	   equ	 128

; these just go to driver and they're Aldus font escapes

GETEXTENDEDTEXTMETRICS  equ     256
GETEXTENTTABLE          equ     257
GETPAIRKERNTABLE        equ     258
GETTRACKKERNTABLE       equ     259

AldusMin                equ     GETEXTENDEDTEXTMETRICS
AldusMax                equ     GETEXTENDEDTEXTMETRICS+255

; these just go to metafile and they're Aldus font escapes

EXTTEXTOUT              equ     512

AldusPureOutputMin      equ     EXTTEXTOUT
AldusPureOutputMax      equ     EXTTEXTOUT+255

; these go to both driver and metafile and they're Aldus font escapes

ENABLERELATIVEWIDTHS    equ     768
ENABLEPAIRKERNING       equ     769
SETKERNTRACK            equ     770
SETALLJUSTVALUES        equ     771
SETCHARSET		equ	772

AldusOutputMin          equ     ENABLERELATIVEWIDTHS
AldusOutputMax          equ     ENABLERELATIVEWIDTHS+255

; these go to both driver and metafile (none defined yet)

OutputMin               equ     1024
OutputMax               equ     1024+1023

; these just go to metafile

ESC_STRETCHBLT		equ	2048

PureOutputMin		equ	ESC_STRETCHBLT
PureOutputMax		equ	ESC_STRETCHBLT+1023

ifdef JAPAN
TTYMODE			equ	2560
GAIJIFIRST		equ	TTYMODE+10h
GAIJILAST               equ     GAIJIFIRST+15
GAIJIFONTSIZE		equ	GAIJIFIRST
GAIJIAREASIZE		equ	GAIJIFIRST+1
GAIJISYSTEMGETFONT	equ	GAIJIFIRST+2
GAIJISYSTEMSETFONT	equ	GAIJIFIRST+3
GAIJIITOCODE		equ	GAIJIFIRST+4
GAIJILOCALOPEN		equ	GAIJIFIRST+5
GAIJILOCALCLOSE		equ	GAIJIFIRST+6
GAIJILOCALSETFONT	equ	GAIJIFIRST+7
GAIJILOCALSAVE		equ	GAIJIFIRST+8
GAIJILOCALRESTORE	equ	GAIJIFIRST+9
GAIJIGETFILENAME	equ	GAIJIFIRST+10
GAIJISETFILENAME	equ	GAIJIFIRST+11
GAIJIGETDESCRIPTIONNAME equ	GAIJIFIRST+12
GAIJIPHYSICALFONTSIZE	equ	GAIJIFIRST+13
GAIJISETCONTEXT         equ     GAIJIFIRST+14
endif ; JAPAN

ifdef DBCS_WIFE
FD_CONTROL_RESERVED		equ	2560+10h+10h
FD_CONTROL_RESERVED_LIMIT	equ	FD_CONTROL_RESERVED+03fh
endif

BEGIN_PATH	       equ 4096
CLIP_TO_PATH	       equ 4097
END_PATH	       equ 4098
EXT_DEVICE_CAPS	       equ 4099
RESTORE_CTM	       equ 4100
SAVE_CTM	       equ 4101
SET_ARC_DIRECTION      equ 4102
SET_BACKGROUND_COLOR   equ 4103
SET_POLY_MODE	       equ 4104
SET_SCREEN_ANGLE       equ 4105
SET_SPREAD	       equ 4106
TRANSFORM_CTM	       equ 4107
SET_CLIP_BOX	       equ 4108
SET_BOUNDS             equ 4109
        if      0
*/

#define NEWFRAME	    1
#define ABORTPIC	    2
#define ESC_ABORTDOC	    2
#define NEXTBAND	    3
#define SETCOLORTABLE	    4
#define GETCOLORTABLE	    5
#define FLUSHOUTPUT	    6
#define DRAFTMODE	    7
#define QUERYESCSUPPORT     8
#define SETPRINTERDC	    9
#define ESC_SETABORTPROC    9
#define ESC_STARTDOC	    10
#define ESC_ENDDOC	    11
#define GETPHYSPAGESIZE     12
#define GETPRINTINGOFFSET   13
#define GETSCALINGFACTOR    14
#define MFCOMMENT	    15
#define GETPENWIDTH	    16
#define SETCOPYCOUNT	    17
#define SELECTPAPERSOURCE   18
#define PASSTHROUGH	    19
#define DEVICEDATA 	    19
#define GETTECHNOLGY	    20
#define GETTECHNOLOGY	    20
#define SETENDCAP	    21
#define SETLINECAP	    21
#define SETLINEJOIN	    22
#define SETMITERLIMIT	    23
#define BANDINFO	    24
#define DRAWPATTERNRECT     25
#define GETVECTORPENSIZE    26
#define GETVECTORBRUSHSIZE  27
#define ENABLEDUPLEX        28
#define GETSETPAPERBINS     29
#define GETSETPAPERORIENTATION 30
#define ENUMPAPERBINS	       31
#define SETDIBSCALING	       32
#define EPSPRINTING            33
#define ENUMPAPERMETRICS       34
#define GETSETPAPERMETRICS     35
#define POSTSCRIPT_DATA	       37
#define POSTSCRIPT_IGNORE      38

#define INCLUDEDOC		 50

#define ENDPAGE 		51

//  Range of 128 - 256 are private DDI escapes which Apps should never use ...
#define RESETDEVICE	       128

/*
    these just go to driver and they're Aldus font escapes
*/

#define GETEXTENDEDTEXTMETRICS  256
#define GETEXTENTTABLE          257
#define GETPAIRKERNTABLE        258
#define GETTRACKKERNTABLE       259

#define AldusMin                GETEXTENDEDTEXTMETRICS
#define AldusMax                GETEXTENDEDTEXTMETRICS+255

/*
    these just go to metafile and they're Aldus font escapes
*/

#define EXTTEXTOUT              512

#define AldusPureOutputMin      EXTTEXTOUT
#define AldusPureOutputMax      EXTTEXTOUT+255

#define ENABLERELATIVEWIDTHS    768
#define ENABLEPAIRKERNING       769
#define SETKERNTRACK            770
#define SETALLJUSTVALUES        771
#define SETCHARSET		772

/*
    these go to both driver and metafile and they're Aldus font escapes
*/

#define AldusOutputMin          ENABLERELATIVEWIDTHS
#define AldusOutputMax          ENABLERELATIVEWIDTHS+255

/*
    these go to both driver and metafile (none defined yet)
*/

#define OutputMin               1024
#define OutputMax               1024+1023

/*
    these just go to metafile
*/
#define ESC_STRETCHBLT          2048

#define PureOutputMin           ESC_STRETCHBLT
#define PureOutputMax           ESC_STRETCHBLT+1023

#ifdef	JAPAN		// for Japanese local support
#define TTYMODE			2560
#define GAIJIFIRST		TTYMODE+0x10
#define GAIJILAST               GAIJIFIRST+15
#define GAIJIFONTSIZE		GAIJIFIRST
#define GAIJIAREASIZE		GAIJIFIRST+1
#define GAIJISYSTEMGETFONT	GAIJIFIRST+2
#define GAIJISYSTEMSETFONT	GAIJIFIRST+3
#define GAIJIITOCODE		GAIJIFIRST+4
#define GAIJILOCALOPEN		GAIJIFIRST+5
#define GAIJILOCALCLOSE		GAIJIFIRST+6
#define GAIJILOCALSETFONT	GAIJIFIRST+7
#define GAIJILOCALSAVE		GAIJIFIRST+8
#define GAIJILOCALRESTORE	GAIJIFIRST+9
#define GAIJIGETFILENAME        GAIJIFIRST+10
#define GAIJISETFILENAME        GAIJIFIRST+11
#define GAIJIGETDESCRIPTIONNAME GAIJIFIRST+12
#define GAIJIPHYSICALFONTSIZE   GAIJIFIRST+13
#define GAIJISETCONTEXT         GAIJIFIRST+14
#endif	// JAPAN

#ifdef	DBCS_WIFE
// for WIFE: Windows Intelligent Font Environment support
#define FD_CONTROL_RESERVED		GAIJIFIRST+0x10
#define FD_CONTROL_RESERVED_LIMIT	FD_CONTROL_RESERVED+0x3f
#endif

#define BEGIN_PATH		     4096
#define CLIP_TO_PATH		     4097
#define END_PATH		     4098
#define EXT_DEVICE_CAPS		     4099
#define RESTORE_CTM		     4100
#define SAVE_CTM	             4101
#define SET_ARC_DIRECTION	     4102
#define SET_BACKGROUND_COLOR	     4103
#define SET_POLY_MODE		     4104
#define SET_SCREEN_ANGLE	     4105
#define SET_SPREAD		     4106
#define TRANSFORM_CTM		     4107
#define SET_CLIP_BOX		     4108
#define SET_BOUNDS                   4109

/*
        endif

;*/
