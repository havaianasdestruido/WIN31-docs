/* AkiraK's Windows misc. defenitions */

/* GDI only special */

/* AkiraK's special defenition */
typedef DWORD PACKEDPOINT;
typedef DWORD PACKEDLOGICALPOINT;
typedef DWORD PACKEDPHYSICALPOINT;
typedef struct {
	short x,y;
} XYPOINT;
typedef union {
	PACKEDPOINT packed;
	XYPOINT point;
} UNIONPOINT;

#define PartOfX(xy)	((WORD)(xy))				/* this must be cast for (short int) */
#define PartOfY(xy)	((WORD)(((DWORD)(xy) >> 16) & 0xFFFF))	/* this must be cast for (short int) */
#define MAKELONG_HI_LO MAKELONG
#define PackXY(x,y)	((DWORD)MAKELONG_HI_LO((WORD)y,(WORD)x))



PACKEDPOINT ConvertPointLogicalToPhysical( HANDLE hDC, PACKEDPOINT LogicalXY );
PACKEDPOINT ConvertSizeLogicalToPhysical( HANDLE hDC, PACKEDPOINT LogicalXY );
PACKEDPOINT ConvertSizePhysicalToLogical( HANDLE hDC, PACKEDPOINT LogicalXY );
int YCoordDirection( HANDLE hDC );
PACKEDPOINT AbsoluteSizeOfXY( PACKEDPOINT xy );
PACKEDPOINT ExchangeXAndY( PACKEDPOINT xy );

/* extra */
void lmemcpy( unsigned char far * dst, unsigned char far * src, unsigned short length );

/* rotate simulation supporting macro / use as func */
#define CopyCharacterSpacingParameters(pd,ps) {	\
pd.TBreakExtra=ps.TBreakExtra;	\
pd.BreakExtra=ps.BreakExtra;	\
pd.BreakErr=ps.BreakErr;	\
pd.BreakRem=ps.BreakRem;	\
pd.BreakCount=ps.BreakCount;	\
pd.CharExtra=ps.CharExtra;	\
}


/* logical font structure defined in windows.h */

/* Logical Font */
#define LF_FACESIZE	    32
#define LF_TT_FACESIZE	    64

typedef struct tagMYLOGFONT
  {
    int       lfHeight;
    int       lfWidth;
    int       lfEscapement;
    int       lfOrientation;
    int       lfWeight;
    BYTE      lfItalic;
    BYTE      lfUnderline;
    BYTE      lfStrikeOut;
    BYTE      lfCharSet;
    BYTE      lfOutPrecision;
    BYTE      lfClipPrecision;
    BYTE      lfQuality;
    BYTE      lfPitchAndFamily;
    BYTE      lfFaceName[LF_FACESIZE];
  } MYLOGFONT;
typedef MYLOGFONT 	    *PMYLOGFONT;
typedef MYLOGFONT NEAR	    *NPMYLOGFONT;
typedef MYLOGFONT FAR	    *LPMYLOGFONT;
