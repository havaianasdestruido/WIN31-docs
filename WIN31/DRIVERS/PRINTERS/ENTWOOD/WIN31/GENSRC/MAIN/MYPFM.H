#define DEVICENAMESIZE  20

typedef struct
   {
   WORD   dfVersion;
   DWORD   dfSize;
   char   dfCopyright[60];
   WORD   dfType;
   WORD   dfPoints;
   WORD   dfVertRes;
   WORD   dfHorizRes;
   WORD   dfAscent;
   WORD   dfInternalLeading, dfExternalLeading;
   BYTE   dfItalic, dfUnderline, dfStrikeOut;
   WORD   dfWeight;
   BYTE   dfCharSet;
   WORD   dfPixWidth;
   WORD   dfPixHeight;
   BYTE   dfPitchAndFamily;
   WORD   dfAvgWidth;
   WORD   dfMaxWidth;
   BYTE   dfFirstChar, dfLastChar, dfDefaultChar, dfBreakChar;
   WORD   dfWidthBytes;
   DWORD   dfDevice;
   DWORD   dfFace;
   DWORD   dfBitsPointer;
   DWORD   dfBitsOffset;
   WORD   dfCharOffset[2>>1]; /* size is dfLastChar-dfFirstChar+2 */
   } PFMHEADER;


typedef struct
   {
   WORD   dfVersion;
   DWORD   dfSize;
   char   dfCopyright[60];
   } PFMSHORTHEADER;

typedef struct
   {
   WORD   dfSizeFields;
   DWORD   dfExtMetricsOffset;
   DWORD   dfExtentTable;
   DWORD   dfOriginTable;
   DWORD   dfPairKernTable;
   DWORD   dfTrackKernTable;
   DWORD   dfDriverInfo;
   DWORD   dfReserved;
   } PFMEXTENSION;

typedef struct
   {
   short   emSize;
   short   emPointSize;
   short   emOrientation;
   short   emMasterHeight;
   short   emMinScale;
   short   emMaxScale;
   short   emMasterUnits;
   short   emCapHeight;
   short   emXHeight;
   short   emLowerCaseAscent;
   short   emLowerCaseDescent;
   short   emSlant;
   short   emSuperScript;
   short   emSubScript;
   short   emSuperScriptSize;
   short   emSubScriptSize;
   short   emUnderlineOffset;
   short   emUnderlineWidth;
   short   emDoubleUpperUnderlineOffset;
   short   emDoubleLowerUnderlineOffset;
   short   emDoubleUpperUnderlineWidth;
   short   emDoubleLowerUnderlineWidth;
   short   emStrikeOutOffset;
   short   emStrikeOutWidth;
   WORD   emKernPairs;
   WORD   emKernTracks;
   } EXTTEXTMETRIC;

typedef struct
   {
   union {
      BYTE each[2];
      WORD both;
   } kpPair;
   short kpKernAmount;
   } KERNPAIR;

typedef enum
   {
   epsymUserDefined,
   epsymRoman8,
   epsymKana8,
   epsymMath8,
   epsymUSASCII,
   epsymLineDraw,
   epsymMathSymbols,
   epsymUSLegal,
   epsymRomanExt,
   epsymISO_DenNor,
   epsymISO_UK,
   epsymISO_France,
   epsymISO_German,
   epsymISO_Italy,
   epsymISO_SwedFin,
   epsymISO_Spain
   } SYMBOLSET;

typedef struct
   {
   SYMBOLSET symbolSet;      /* kind of translation table */
   DWORD offset;            /* location of user-defined table */
   BYTE firstchar, lastchar;   /* table ranges from firstchar to lastchar */
   } TRANSTABLE;

typedef struct
   {
   char Fontname[LF_FACESIZE]; /* name used by printer */
   char ID;                    /* ID no of font */
   char FirstChar;             /* first char to translate */
   char LastChar;              /* last char to translate */
   char TranslateTable[1];     /* translation table */
   } DRIVERINFO;

typedef struct
{
    PFMHEADER      pfmheader;
    PFMEXTENSION   pfmextension;
    EXTTEXTMETRIC  exttextmetric;
    char           face[LF_FACESIZE];
    char           device[DEVICENAMESIZE];
    DRIVERINFO     driverinfo;
} PFM;

typedef PFMHEADER far * LPPFMHEADER;
typedef PFMEXTENSION far * LPPFMEXTENSION;
typedef EXTTEXTMETRIC far * LPEXTTEXTMETRIC;
typedef KERNPAIR far * LPKERNPAIR;
typedef DRIVERINFO far * LPDRIVERINFO;
typedef PFM far * LPPFM;
