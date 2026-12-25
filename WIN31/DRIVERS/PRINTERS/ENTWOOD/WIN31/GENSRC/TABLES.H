/*****************************************************************

	tables.h
	defines and structurs for data tables in mini-driver resources
	06/28/89    Hoolko

*****************************************************************/

/* Modification history (started 10-26-90 GP ):
	date		by	reason
	11-30-90	GP	merge in Hoolko's 1.38 chges(TrueType defs )
	11-20-90	GP	remove LPBINLIST typedef
	11-01-90	GP	add BINLIST & LPBINLIST typedefs,
					fix MAX_PAPER_TRANS, MAX_BIN_TRANS defs
	10-27-90	GP	add limits on translation tables defs..
	10-26-90	GP	add new translation table definitions
	******************************************************
*/

/* maximum sizes of translation tables ,GP 10-27-90 */
#define	MAX_PAPER_TRANS		(DMPAPER_LAST - DMPAPER_FIRST +1)
#define MAX_BIN_TRANS		(DMBIN_LAST	- DMBIN_FIRST +1)
#define MAX_RES_TRANS		(-DMRES_HIGH)
											/* that is, 4 */

/* units codes */
#define UNIT_CHAR_EXTRA     0
#define UNIT_DELTAX         1
#define UNIT_X_MOVETO       2
#define UNIT_X_FINE_MOVETO  3
#define UNIT_Y_MOVETO       4
#define UNIT_Y_MOVETO_NUM   5
#define UNIT_XY_MOVETO      6

#define NUM_UNITS           9
#define NOT_USED            1

/* module codes */
#define GENERIC_MODULE      0
#define MINI_MODULE         1

/*function codes */
#define FN_BITBLT           1
#define FN_COLORINFO        2
#define FN_CONTROL          3
#define FN_DISABLE          4
#define FN_ENABLE           5
#define FN_ENUMDFONTS       6
#define FN_ENUMOBJ          7
#define FN_OUTPUT           8
#define FN_PIXEL            9
#define FN_REALIZEOBJECT    10
#define FN_STRBLT           11
#define FN_SCANLR           12
#define FN_DEVICEMODE       13
#define FN_EXTTEXTOUT       14
#define FN_GETCHARWIDTH     15
/* 16,17 chg GP 11-30-90 per Hoolko 1.38 */
#define FN_DLOADCHAR	     16
#define FN_SELTTFONT	       17
#define FN_SELECTTEXTCOLOR  18
#define FN_CHSTRBLT         19
#define FN_CHAROUT          20
#define FN_CHSETUP          21
#define FN_STARTSTYLE       22
#define FN_ENDSTYLE         23
#define FN_DELTAX           24
#define FN_SETCHAREXTRA     25
#define FN_INSERTSTRING     26
#define FN_CHLINEOUT        27
#define FN_TEXTXYADJUST     28
#define FN_UNIDIR           29
#define FN_XMOVETO          30
#define FN_YMOVETO          31
#define FN_XYMOVETO         32
#define FN_SELECTCOLOR      33
#define FN_SELECTFONT       34
#define FN_INITDOC          35
#define FN_INITPAGE         36
#define FN_ENDDOC           37
#define FN_ENDPAGE          38
#define FN_DUMP             39
#define FN_DRAWPATTERNRECT  40
#define FN_MAKEEXTFONTINFO  41
#define FN_FONTOK           42
#define FN_SCALE            43
#define FN_DOWNLOADFONT     44
#define FN_SETCOPYCOUNT     45
#define FN_MAKEEXTFONTINFO1 46
#define FN_SCALEWIDTHS      47

#define NUM_FN              48

/* command numbers */

#define CMD_SOFT_RESET      1
#define CMD_RESET           2
#define CMD_END_RESET       3
#define CMD_ERR_RESET       4
#define CMD_COPY_NO         5
#define CMD_UNDER_ON        6
#define CMD_UNDER_OFF       7
#define CMD_BOLD_ON         8
#define CMD_BOLD_OFF        9
#define CMD_ITALIC_ON       10
#define CMD_ITALIC_OFF      11
/* next two are same number */
#define CMD_PITCH_RESET     12
#define CMD_FONT_RESET      12
#define CMD_SEL_FONT        13
#define CMD_SEL_FONT1       14
#define CMD_PROPORTIONAL_ON 15
#define CMD_PROPORTIONAL_OFF 16
#define CMD_FONT_WIDE       17
#define CMD_FONT_HIGH       18
#define CMD_SOFT_NAME       19
#define CMD_SET_FNT_ID      20
#define CMD_TEXT_QUAL       21
#define CMD_TEXT_QUAL1      22
#define CMD_TEXT_QUAL2      23
#define CMD_CHAR_EXTRA      24
#define CMD_X_POS           25
#define CMD_X_POS_FINE      26
#define CMD_REL_X_POS       27
#define CMD_REL_X_POS_FINE  28
#define CMD_Y_POS           29
#define CMD_REL_Y_POS       30
#define CMD_XY_POS          31
#define CMD_PAPER_DEST      32
#define CMD_PAPER_SIZE      33
#define CMD_PORTRAIT        34
/* landscape must be portrait + 1 */
#define CMD_LANDSCAPE       35
#define CMD_SEL_COLOR       36
#define CMD_UNI_DIR         37
#define CMD_CR              38
#define CMD_FF              39
#define CMD_GRAPH_MODE      40
#define CMD_GRAPH_RES       41
#define CMD_FORMSIZE        42
/* formsize_4 is same value */
#define CMD_FORMSIZE_4      42
#define CMD_FORMSIZE_6      43
#define CMD_FEED            44
#define CMD_FEED1           45
#define CMD_FEED2           46
#define CMD_FEED3           47
#define CMD_FEED4           48
#define CMD_FEED5           49
#define CMD_FEED6           50
/* overlaping command numbers */
#define CMD_PRINT_CONTROL_CHAR  50
#define CMD_PAT_RECT_SIZE   51
#define CMD_PAT_RECT_STYLE  52
#define CMD_PAT_RECT_PAT    53
#define CMD_RAST_GRAPH      54
#define CMD_RAST_GRAPH1     55
#define CMD_RAST_GRAPH2     56
#define CMD_RAST_GRAPH3     57
#define CMD_RAST_GRAPH4     58
#define CMD_RAST_GRAPH5     59
#define CMD_RAST_GRAPH6     60
#define CMD_RAST_GRAPH7     61
#define CMD_RAST_GRAPH8     62
#define CMD_RAST_GRAPH9     63
#define CMD_END_RAST_GRAPH  64
#define CMD_REL_X_POS_LEFT  65
#define CMD_UNI_DIR_OFF     66
#define CMD_REL_Y_POS_UP    67
#define CMD_PARAM           68
#define CMD_TEXT_COLOR      69

#define MAX_COMMAND_LEN 50

#define MAX_CMD_NUM     70

#ifndef CMD_TABLE_SIZE
#define CMD_TABLE_SIZE   1
#endif

/* source of font info */
#define FONTINFO_RES         0  /* driver resource, pfm style */
#define FONTINFO_RES1        1  /* driver resource, efm style */
#define FONTINFO_PFM         2  /* pfm file */
#define FONTINFO_PCM         3  /* pcm file (for cartridge) */
#define FONTINFO_FNT         4  /* fnt file header */
#define FONTINFO_EFM         5  /* efm file */

/* from object.h */
#define LARGE_DOTS 2
#define STRETCH_X  4
#define STRETCH_Y  8
#define DO_NOT_STRETCH_SOLID 0x10

/* banding data flags */
#define ALTERNATE_DOTS   1
#define NO_THREE_DOTS    2

/* printer data flags */
#define PF_RASTER_FONTS  1
#define PF_TEXT_HEAP     2
#define PF_NO_HIGH_CHARS 4
#define PF_CW            0
#define PF_CCW           8
#define PF_SEARCH_REV   0x10	/* per Hoolko 1.38 11-30-90 GP */
#define PF_TT           0x20    /* per Hoolko 1.38 11-30-90 GP */
#define PF_DIBTODEV     0x40
#define PF_ROT_TEXT     0x80

/* string flags for odd cases */
#define STF_ENDSTYLE_RESET   1  /* reset font during EndStyle */
#define STF_CR               2  /* CR before this string */
#define STF_DOUBLE_STRIKE    4  /* simulate bold with double strike */

/* method flags */
// all
#define MF_NONE                         0x00
// CHAROUT
#define MF_PRINT_CONTROL_CHAR           0x02
#define MF_POSITION_EACH_WORD           0x40

/* paper sizes */
#define ST_PAPER_LETTER_    0x3000
#define ST_PAPER_LEGAL_     0x3001
#define ST_PAPER_LETLEG     0x3002
#define ST_PAPER_EXEC_      0x3003
#define ST_PAPER_A4_        0x3004
#define ST_PAPER_B4_        0x3005
#define ST_PAPER_A5_        0x3006
#define ST_PAPER_B5_        0x3007
#define ST_PAPER_3          0x3008
#define ST_PAPER_3_5        0x3009
#define ST_PAPER_3_67       0x300a
#define ST_PAPER_3_87       0x300b
#define ST_PAPER_4          0x300c
#define ST_PAPER_4_12       0x300d
#define ST_PAPER_4_33       0x300e
#define ST_PAPER_4_5        0x300f
#define ST_PAPER_5          0x3010
#define ST_PAPER_5_5        0x3011
#define ST_PAPER_5_83       0x3012
#define ST_PAPER_6          0x3013
#define ST_PAPER_6_5        0x3014
#define ST_PAPER_7          0x3015
#define ST_PAPER_7_16       0x3016
#define ST_PAPER_7_25       0x3017
#define ST_PAPER_7_5        0x3018
#define ST_PAPER_8          0x3019
#define ST_PAPER_8_27       0x301a
#define ST_PAPER_8_5        0x301b
#define ST_PAPER_8_67       0x301c
#define ST_PAPER_8_87       0x301d
#define ST_PAPER_9          0x301e
#define ST_PAPER_9_5        0x301f
#define ST_PAPER_10         0x3020
#define ST_PAPER_10_1       0x3021
#define ST_PAPER_10_5       0x3022
#define ST_PAPER_11         0x3023
#define ST_PAPER_11_5       0x3024
#define ST_PAPER_11_7       0x3025
#define ST_PAPER_12         0x3026
#define ST_PAPER_13         0x3027
#define ST_PAPER_14         0x3028
#define ST_PAPER_14_3       0x3029
#define ST_PAPER_14_9       0x302a
#define ST_PAPER_15         0x302b
#define ST_PAPER_16         0x302c
#define ST_PAPER_16_5       0x302d
#define ST_PAPER_17         0x302e
#define ST_PAPER_20_2       0x302f
#define ST_PAPER_22         0x3030
#define ST_PAPER_24         0x3031
#define ST_PAPER_23_4       0x3032
#define ST_PAPER_34         0x3033
#define ST_PAPER_44         0x3034
#define ST_PAPER_ENV9       0x3035
#define ST_PAPER_ENV10      0x3036
#define ST_PAPER_ENV11      0x3037
#define ST_PAPER_ENV12      0x3038
#define ST_PAPER_ENV14      0x3039
#define ST_PAPER_ENVMON     0x303a
#define ST_PAPER_ENVDL      0x303b
#define ST_PAPER_ENVC5      0x303c
#define ST_PAPER_ENVB5      0x303d
#define ST_PAPER_ENV6       0x303e
#define ST_PAPER_ENV7       0x303f
#define ST_PAPER_ENV8       0x3040
#define ST_PAPER_LETTER     0x3041
#define ST_PAPER_LEGAL      0x3042
#define ST_PAPER_EXEC       0x3043
#define ST_PAPER_A4         0x3044
#define ST_PAPER_B4         0x3045
#define ST_PAPER_A5         0x3046
#define ST_PAPER_B5         0x3047
#define ST_PAPER_A3         0x3048
#define ST_PAPER_TAB        0x3049
#define ST_PAPER_LEDGER     0x304a
#define ST_PAPER_EUROFF     0x304b
#define ST_PAPER_EUROFFW    0x304c
#define ST_PAPER_LET_ROT    0x304d
#define ST_PAPER_WIDE       0x304e
#define ST_PAPER_FF_WIDE    0x304f
#define ST_PAPER_ENVSM      0x3050
#define ST_PAPER_ENV9R      0x3051
#define ST_PAPER_ENV10R     0x3052
#define ST_PAPER_ENV11R     0x3053
#define ST_PAPER_ENV12R     0x3054
#define ST_PAPER_ENV14R     0x3055
#define ST_PAPER_ENVMONR    0x3056
#define ST_PAPER_ENVDLR     0x3057
#define ST_PAPER_ENVC5R     0x3058
#define ST_PAPER_ENVB5R     0x3059
#define ST_PAPER_ENV6R      0x305a
#define ST_PAPER_ENV7R      0x305b
#define ST_PAPER_ENV8R      0x305c


/* paper source, destination */
#define ST_CONT_BR      0x3100
#define ST_CONT         0x3101
#define ST_SINGLE_BIN   0x3102
#define ST_BIN1D        0x3103
#define ST_BIN2D        0x3104
#define ST_SINGLE_SHEET 0x3105
#define ST_MANUAL       0x3106
#define ST_ENVELOPE     0x3107
#define ST_UPPER        0x3108
#define ST_MIDDLE       0x3109
#define ST_LOWER        0x310a
#define ST_TRACTOR      0x310b
#define ST_FACE_DOWN    0x310c
#define ST_FACE_UP      0x310d
#define ST_AUTOMATIC    0x310e
#define ST_CASSETTE     0x310f
#define ST_SINGLE_SIDE  0x3110
#define ST_DUPLEX_TOP   0x3111
#define ST_DUPLEX_LEFT  0x3112
#define ST_SHEET_FEED   0x3113
#define ST_SIMPLEX      0x3114
#define ST_DUPLEX       0x3115
#define ST_TRANSPARENCY 0x3116
#define ST_BIN1         0x3117
#define ST_BIN2         0x3118
#define ST_BIN3         0x3119
#define ST_CONTINUOUS   0x311a


/* text quality */
#define ST_TEXT_LQ      0x3200
#define ST_TEXT_NLQ     0x3201
#define ST_TEXT_MEMO    0x3202
#define ST_TEXT_DRAFT   0x3203
#define ST_TEXT_QUAL    0x3204


/* graphics quality */
#define ST_60x60        0x3300
#define ST_60x60_C      0x3301
#define ST_72x72        0x3302
#define ST_72x72_C      0x3303
#define ST_75x75        0x3304
#define ST_75x75_C      0x3305
#define ST_90x90        0x3306
#define ST_90x90_C      0x3307
#define ST_96x96        0x3308
#define ST_96x96_C      0x3309
#define ST_120x120      0x330a
#define ST_120x120_C    0x330b
#define ST_144x144      0x330c
#define ST_144x144_C    0x330d
#define ST_150x150      0x330e
#define ST_150x150_C    0x330f
#define ST_180x180      0x3310
#define ST_180x180_C    0x3311
#define ST_192x192      0x3312
#define ST_192x192_C    0x3313
#define ST_240x240      0x3314
#define ST_240x240_C    0x3315
#define ST_300x300      0x3316
#define ST_300x300_C    0x3317
#define ST_360x360      0x3318
#define ST_360x360_C    0x3319
#define ST_120x72       0x331a
#define ST_120x72_C     0x331b
#define ST_120x144      0x331c
#define ST_120x144_C    0x331d
#define ST_240x144      0x331e
#define ST_240x144_C    0x331f
#define ST_120x216      0x3320
#define ST_120x216_C    0x3321
#define ST_240x216      0x3322
#define ST_240x216_C    0x3323
#define ST_120x180      0x3324
#define ST_120x180_C    0x3325
#define ST_360x180      0x3326
#define ST_360x180_C    0x3327
#define ST_60x72        0x3328
#define ST_60x72_C      0x3329
#define ST_192x96       0x3330
#define ST_192x96_C     0x3331

#define ST_COLOR        0x3400
#define ST_MONO         0x3401

/* dialog box item names */
#define ST_VERSION      0x3402
#define ST_OK           0x3403
#define ST_CANCEL       0x3404
#define ST_FONTS        0x3405
#define ST_INFO         0x3406
#define ST_GRAPHICS     0x3407
#define ST_TEXT         0x3408
#define ST_PAPER_SOURCE 0x3409
#define ST_FONT_CARD    0x340a
#define ST_ORIENTATION  0x340b
#define ST_PORTRAIT     0x340c
#define ST_LANDSCAPE    0x340d
#define ST_PAPER_SIZE   0x340e
#define ST_PAPER_WIDTH  0x340f
#define ST_PAPER_HEIGHT 0x3410
#define ST_PRINTER      0x3411
#define ST_COPIES       0x3412
#define ST_KEEP_FONTS   0x3413
#define ST_DUPLEX_PRINT 0x3414
#define ST_OPTION       0x3415
#define ST_COPYRIGHT    0x3416
#define ST_RIGHTS       0x3417
#define ST_RASTER_FONTS 0x3418

/* options */
#define ST_OPTION0      0x3500
#define ST_OPTION1      0x3501
#define ST_OPTION2      0x3502
#define ST_OPTION3      0x3503
#define ST_OPTION4      0x3504
#define ST_OPTION5      0x3505
#define ST_OPTION6      0x3506
#define ST_OPTION7      0x3507
#define ST_OPTION8      0x3508
#define ST_OPTION9      0x3509
#define ST_OPTION10     0x350a
#define ST_OPTION11     0x350b
#define ST_OPTION12     0x350c
#define ST_OPTION13     0x350d
#define ST_OPTION14     0x350e
#define ST_OPTION15     0x350f

typedef struct
{
	short   Type;
	short   WidthOffset;
	short   WidthSize;
	short   WidthCount;
	short   HeightOffset;
	short   HeightSize;
	short   HeightCount;
	short   FeedOffset;
	short   FeedSize;
	short   FeedCount;
	short   BandDataOffset;
	short   BandDataSize;
	short   BandDataCount;
	short   PrnDataOffset;
	short   PrnDataSize;
	short   PrnDataCount;
	short   UnitsOffset;
	short   UnitsSize;
	short   UnitsCount;
	short   MethodOffset;
	short   MethodSize;
	short   MethodCount;
	short   ModuleOffset;
	short   ModuleSize;
	short   ModuleCount;
	short   TextDataOffset;
	short   TextDataSize;
	short   TextDataCount;
#ifdef	WIN30EXTDEV	/* GP 10-26-90 */
	short	PaperTransOffset;	/* Win papersize to gen width,height index */
	short	PaperTransSize;
	short	PaperTransCount;
	short	BinTransOffset;		/* Win bin index to gen feeddata index */
	short	BinTransSize;
	short	BinTransCount;
	short	MonoTransOffset;	/* printqual index to gen banddata index */
	short	MonoTransSize;
	short	MonoTransCount;
	short	ColorTransOffset;	/* color printqual index to gen banddata */
	short	ColorTransSize;
	short	ColorTransCount;
	short   OptionDataOffset;
	short   OptionDataSize;
	short   OptionDataCount;
#endif		/* end 10-26-90 */	
}   DATA_HDR;

#ifdef	WIN30EXTDEV	/* GP 10-26-90 */

#define	BINSTRLEN 24
typedef	struct	{	/* GP 11-1-90 for ENUMPAPERBINS */
	short	binList[1];
	char	paperNames[BINSTRLEN];
	} BINLIST;

typedef struct			/* for PaperTrans table */
{
	short	PaperIndex;	/* index into height,width tables */
	short	spare;
}	PAPER_TRANS;

typedef struct			/* for BinTrans table */
{
	short	BinIndex;	/* index into FeedData table */
	short	spare;
}	BIN_TRANS;

typedef struct	/* for MonoTrans and ColorTrans index tables */
{
	short	ResIndex;	/* index into BandData tables */
	short	spare;	
}	RES_TRANS;
#endif		/* end 10-26-90 */	

typedef struct
{
	short   PaperSize;
	short   Offset;
	short   ImageSize;
	short   String;
	short   Code;
}   PAPER;

typedef struct
{
	short   ExtraTopMarg;
	short   ExtraBotMarg;
	short   PageBreaks;
	short   String;
	short   Code;
}   FEED_DATA;

typedef struct
{
	short   Planes;
	short   BandHeight;
	short   NPins;
	short   PinsPerPass;
	short   Flags;
	short   TextYoffset;
	short   ScaleFac;
	short   gXScale;
	short   gYScale;
	short   tXScale;
	short   tYScale;
	short   StretchMode;
	short   DitherBrushOffset;
	short   HatchBrushOffset;
	short   AltDumpMethod;
	short   Gamma;
	short   String;
	short   spare4;
	short   spare3;
	short   spare2;
	short   spare1;
}   BAND_DATA;

typedef struct
{
	short   Xdpi;
	short   Ydpi;
	short   Flags;
	short   DevOffsetPortX;
	short   DevOffsetPortY;
	short   DevOffsetLandX;
	short   DevOffsetLandY;
	short   nSoftFonts;
	short   nCart;
	char    PlaceMarker;
	char    FontResType;
	short   ExtraFonts;
	short   GenVersion;
	short   CommandTable;
	short   String;
	short   DefaultCharWidth;
	short   DefaultCharHeight;
	short   spare4;
	short   spare3;
	short   spare2;
	short   spare1;
}   PRN_DATA;

typedef struct
{
	short   String;
	short   Code;
}   TEXT_DATA;

typedef struct
{
	short   String;
	short   Code;
	short   spare3;
	short   spare2;
	short   spare1;
}   OPTION_DATA;

/* command table */

typedef struct
{
	short Offset[MAX_CMD_NUM];      /* offsets to commands */
	char Cmd[CMD_TABLE_SIZE];
}   CMDTABLE, far *LPCMDTABLE;      /* beginning of commands */


far cdecl SendCommand(LPDEVICE, short,...);
