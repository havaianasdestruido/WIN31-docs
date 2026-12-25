//  dib.h - function declarations for newdib.c  secondry.c  common.asm
//--------------------------------------------------------------------

//  the following structure contains detailed configuration
//  information for the Read and WriteLineBuf routines
//  considered too numerous to merit passing 
//  individually as parameters.

typedef struct  tagConfig
{
    DWORD   Seed;               //  seed for random number generator
    WORD    LineBufSiz, LineBufcSiz, SumBufSiz,
            DestLen, SrcLen,
            CountTableSiz, CountTableSiz2, CountTableSiz3, 
            DestXE, SrcXE,
            greenOffset,        //  offset to access corresponding
            blueOffset,         //  colors for this red pixel
                                //  if using nPlanes = 3 bitmap.
            wRop;               //  High Word of dwRop
    PBYTE   pColorMap,          //  offset to ColorMap
            pRedMap, pGreenMap, pBlueMap,
                                //  offset to submaps of ColorMap
            pHalfTone,          //  offset to one 8 byte row in HalfTone
            pLineBufc,          //  line buffer used in compress mode
            InBufCompressSL,    //  begin reading bytes for CompressScanLine
            pCountTable,        //  used to transform to LineBuf
            pCountTable2,       //  used to transform to LineBufc
            pCountTable3;       //  used to transform to StretchBuf
    PWORD   pSumBuf;            //  offset to SumBuf
    BYTE    DestHeadroom, DestLegroom,
            biBitCount,
            nPlanes,
            TransferMode,       //  STANDARD = 0x00
                                //    pick-one  = 0x00
                                //    AND_MODE  = 0x01
                                //    OR_MODE   = 0x02
                                //  HALFTONE = 0x10
                                //  FINEGRID   = 0x20
            EndBytes[6],        //  temp storage for up to 6 end bytes.
                                //  allows them to be accessed
                                //  by the calling function.
            MaskBytes[4];       //  these bytes are used to preserve
                                //  Headroom and Legroom bits
} CONFIG, FAR *LPCONFIG,  NEAR  *PCONFIG;


#define  STANDARD   0x00
#define  PICK_ONE   0x00
#define  AND_MODE   0x01
#define  OR_MODE    0x02
#define  HALFTONE   0x10
#define  FINEGRID   0x20
#define  LINEART    0x30
#define  RANDOM     0x40

//  the only convention that the above contants must obey 
//  is  lower nibble is zero to indicate STRETCHMODE is COLORONCOLOR
//  the lower nibble can take on any of 16 possible values.
//  upper nibble is zero to indicate no grayscaling/halftoning is used.
//  the upper nibble can take on any of 16 possible values.

#define  SRCCOPY_H            0x00CC
#define  SRCAND_H             0x0088
#define  SRCPAINT_H           0x00EE

#define INTENSITY(r,g,b)	(BYTE)(((WORD)((r) << 2) + (r) + (WORD)((g) << 3) + (g) + (WORD)((b) << 1)) >> 4)


void  NEAR  PASCAL  Build8ColorMap(
LPBITMAPINFOHEADER lpBitmapHdr,
LPBYTE lpColorMap,
short  gamma);


void NEAR  PASCAL  Build256ColorMap(
LPBITMAPINFOHEADER lpBitmapHdr, 
LPBYTE  lpColorMap,
short  gamma,
BYTE  colors);

void  NEAR  PASCAL  MakeBWTable(
LPBYTE  lpColorMap,
short   gamma);

void  NEAR  PASCAL  MakeRGBtables(
LPBYTE  lpColorMap,
short   gamma,
BYTE  colors);

BYTE  FAR   PASCAL  farGammaCorrection(BYTE intensity, short sdc);
BYTE  NEAR  PASCAL  gammaCorrection(BYTE intensity, short sdc);

LPBYTE  NEAR  PASCAL  GetSrcScan(
LPBYTE  lpScanLine, LPBYTE lpScanBuf,
WORD    nBytes, LPDV    lpdv);

void  NEAR  PASCAL  StretchScanLine(
LPBYTE   lpTgt, LPBYTE   lpSrc,
PCONFIG    pConfig);

void  NEAR  PASCAL  OneToOneScanLine(
LPBYTE   lpTgt, LPBYTE   lpSrc,
PCONFIG    pConfig);

void  NEAR  PASCAL  CreateOnePlaneDest(
LPBYTE   lpTgt, LPBYTE   lpSrc,
PCONFIG    pConfig);

void  NEAR  PASCAL  CreateThreePlaneDest(
LPBYTE   lpTgt, LPBYTE   lpSrc,
PCONFIG    pConfig);

VOID  NEAR  PASCAL  InitLineBuf(
LPCONFIG  lpConfig);

void  NEAR  PASCAL  CloneDestScanline(
LPBYTE  lpDestScan, LPBYTE   lpSrcScan,
LPCONFIG  lpConfig);

void  NEAR  PASCAL  StretchLineBuf(
LPBYTE  lpTgtBuf, LPBYTE   lpSrcBuf,
PBYTE   pCountTable,
WORD    nSrcBytes);

void  NEAR  PASCAL  InitMaskBytes(
LPCONFIG  lpConfig,
BYTE   Headroom,
BYTE   Legroom);

void  NEAR  PASCAL  NormalizeSumBuf(
LPBYTE  lpLineBuf, LPWORD   lpSumBuf,
WORD    countTableSiz);

void  NEAR  PASCAL  CompressScanLine(
LPBYTE  lpTgt, LPBYTE   lpSrc,
PCONFIG  pConfig);


typedef struct{
    WORD    fMode;
    DWORD   bkColor;
    DWORD   TextColor;
    // actual display brush follows;
    }	PBRUSH, FAR * LPPBRUSH;

// fMode
#define DITHERBRUSH	1
