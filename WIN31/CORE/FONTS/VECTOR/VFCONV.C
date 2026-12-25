/* Program to convert CHART vector fonts to WINDOWS vector fonts. */

#define FIRSTCHAR   32
#define LASTCHAR    255

#define DF_MAPSIZE	    20480

#define FONT_MAN_VERSION    0x0100

#define NOCHAR	0

#define CHARSET 0xFF
#define TRANSLIMIT 0x80

#define NEAR
#define near
#define far
#define FAR
#define PASCAL

typedef unsigned char *LPSTR;
typedef unsigned short WORD;
typedef unsigned long	DWORD;
typedef unsigned short HANDLE;
typedef unsigned short LOCALHANDLE;
typedef unsigned short GLOBALHANDLE;
typedef short BOOL;
typedef unsigned char BYTE;
typedef short	       INTEGER;

#define MAXCHAR 0x7F
#define MINCHAR 0x80
#define MAXWORD 0xFFFF
#define MINWORD 0

#define FALSE	0
#define TRUE	1


#include "gditype.inc"
#include "gdiobj.inc"
#include "gdilfont.inc"
#include "gdipfont.inc"
#include "stdio.h"
#include "fcntl.h"
#include "trans.dat"



char	*FontFaceNames[] =  {
			    "Modern",
			    "Roman",
			    "Script",
			    "Decor",
			    "Foreign",
			    "Symbol"
			    };



short	FontFamilies[] =    {
			    FF_MODERN,
			    FF_ROMAN,
			    FF_SCRIPT,
			    FF_DECORATIVE,
			    FF_DONTCARE,
			    FF_DONTCARE
			    };



/* The character descriptor of a chart font. */
typedef     struct  {
		    WORD	    Offset;
		    WORD	    ByteCount;
		    char	    Top;
		    char	    Bottom;
		    char	    Left;
		    char	    Right;
		    WORD	    Width;
		    } CDescriptorType;


/* The begining of a CHART font file. */
typedef     struct  {
		    WORD	    Identification;
		    WORD	    Size;
		    WORD	    MaxWidth;
		    WORD	    MaxHeight;
		    WORD	    Reserved;
		    CDescriptorType Descriptors[256];
		    } CFontHeaderType;



/* The begining of a WINDOWS font file. */
typedef     struct  {
		    short int	    Version;
		    unsigned
		    long int	    Size;
		    char	    Copyright[60];
		    } WFontHeaderType;



char		    Filename[32];
char		    *Ptr, *Ptr1;
char		    *WMapsPtr;
CFontHeaderType     CFontHeader;
BYTE		    CFontBody[DF_MAPSIZE];
WFontHeaderType     WFontHeader;
PHYSFONTTYPE	    WFontBody;
short int	    CurWOffset;
short int	    WCurX;
short int	    WCurY;
WORD		    FirstdfBitsOffset;



StartWChar(XWCharOffset, YWCharOffset, Width)
short int	    XWCharOffset;
short int	    YWCharOffset;
short int	    Width;

{
#ifdef	VERBOSE
printf("StartWChar(%d, %d, %d)\r\n", XWCharOffset, YWCharOffset, Width);
#endif

/* Put out the offset. */
(*((WORD *)	 (WFontBody.dfMaps + (CurWOffset*4))	 )) =
					   (WORD)WMapsPtr - FirstdfBitsOffset;
(*((short int *)((WFontBody.dfMaps + (CurWOffset*4)) + 2))) = Width;

WCurX = XWCharOffset;
WCurY = YWCharOffset;
}



Debug(j)
short	j;
{
    return(j);
}

EndWChar()

{
#ifdef	VERBOSE
printf("EndWChar()\r\n");
#endif

CurWOffset++;
}



AddWStroke(X, Y, PenUp)
short int	    X;
short int	    Y;
BOOL		    PenUp;

{
#ifdef	VERBOSE
printf("AddWStroke(%d, %d, %d)\r\n", X, Y, (PenUp != 0));
#endif

if (PenUp) {
	*WMapsPtr++ = 0x80;
	}

*WMapsPtr++ = X - WCurX;
*WMapsPtr++ = Y - WCurY;

WCurX = X;
WCurY = Y;
}



StartWOutput()

{
#ifdef	VERBOSE
printf("StartWOutput()\r\n");
#endif

CurWOffset = 0;
}



EndWOutput()

{
#ifdef	VERBOSE
printf("EndWOutput()\r\n");
#endif

/* Put on the sentinel offset. */
StartWChar(0, 0, 0);
EndWChar();
}



main(argc, argv)
int	argc;
char	*argv[];

{
int		    FileNumber;
unsigned	    i,j;
char		    MinTop, MaxTop;
char		    MinBottom, MaxBottom;
char		    MinLeft, MaxLeft;
char		    MinRight, MaxRight;
WORD		    MinWidth, MaxWidth;
short int	    X;
short int	    Y;
BOOL		    PenUp;
long int	    AveWidthSum;
short int	    AveWidthCount;
short int	    ThisWidth;
short int	    StrokeH, StrokeV;
BYTE		    *pStroke;
short int	    FontCode, FontFaceCode;


printf("\r\n\r\n");

/* Correct argc to the number of args. */
argc--;

/* Open the font file. */

if (argc < 1) {

    /* Read in the filename. */
    printf("Enter the filename of the input file - ");
    fflush(stdout);
    scanf("%s", Filename);
    printf("The input file is %s\r\n", Filename);
    printf("\r\n");
    if ((FileNumber = open(Filename, O_BINARY|O_RDONLY)) < 0) {
	printf("Error opening %s for input.\r\n", Filename);
	exit(1);
	}
    }
  else {
    printf("The input file is %s\r\n", *++argv);
    if ((FileNumber = open(*argv, O_BINARY|O_RDONLY)) < 0) {
	printf("Error opening %s for input.\r\n", *argv);
	exit(1);
	}

    Ptr = Filename;
    Ptr1 = *argv;
    while (*Ptr++ = *Ptr1++) ;

    argc--;
    }

/* Figure out the font type from the code number in the name. */
FontCode = Filename[1] - '0';
FontCode = 10*FontCode + Filename[2] - '0';
FontCode = 10*FontCode + Filename[3] - '0';


/* Read in the font. */

/* First get just the header. */
if ((i = read(FileNumber, &CFontHeader, sizeof(CFontHeader)))
					  != sizeof(CFontHeader)) {
    printf("Error reading font header. %d bytes read.\r\n", i);
    exit(1);
    }

printf("The CHART file size is %d\r\n", (CFontHeader.Size)+sizeof(CFontHeader));

if (CFontHeader.Size >= DF_MAPSIZE) {
    printf("Font too large. Recompile with larger DF_MAPSIZE.\r\n");
    close(FileNumber);
    exit(1);
    }

/* Now read in the rest of the font file. */
if ((i = read(FileNumber, CFontBody, CFontHeader.Size)) != CFontHeader.Size) {
    printf("Error reading font body. %d bytes read. %d Expected.\r\n",
							 i, CFontHeader.Size);
    exit(1);
    }

/* Close it. */
close(FileNumber);

printf("\r\nInput file parameters -\r\n");
printf("\r\n");

printf("Identification          = %d\r\n",  (CFontHeader.Identification));
printf("Size                    = %d\r\n",  (CFontHeader.Size	       ));
printf("MaxWidth                = %d\r\n",  (CFontHeader.MaxWidth      ));
printf("MaxHeight               = %d\r\n",  (CFontHeader.MaxHeight     ));


if ((CFontHeader.MaxWidth >= 128) ||
    (CFontHeader.MaxHeight >= 128)) {
	printf("Fonts larger than 127 not yet implemented.\r\n");
	exit(1);
	}



for (i = 0; i <= 255; i++) {
	if (CFontHeader.Descriptors[i].Offset != NOCHAR) {
		WFontBody.dfFirstChar = i;
		break;
		}
	}



for (i = 255; i >= 0; i--) {
	if (CFontHeader.Descriptors[i].Offset != NOCHAR) {
		WFontBody.dfLastChar = i;
		break;
		}
	}




if (WFontBody.dfFirstChar < FIRSTCHAR) {
	WFontBody.dfFirstChar = FIRSTCHAR;
	printf("dfFirstChar limited to  %d * * *\r\n", FIRSTCHAR);
	}



if (WFontBody.dfLastChar  >  LASTCHAR) {
	printf("dfLastChar  limited to %d * * *\r\n", LASTCHAR);
	WFontBody.dfLastChar  = LASTCHAR;
	}


WFontBody.dfLastChar = LASTCHAR;
WFontBody.dfBreakChar = 32 - WFontBody.dfFirstChar;
WFontBody.dfDefaultChar = '.' - WFontBody.dfFirstChar;

MinTop = MAXCHAR;
MaxTop = MINCHAR;
MinBottom = MAXCHAR;
MaxBottom = MINCHAR;
MinLeft = MAXCHAR;
MaxLeft = MINCHAR;
MinRight = MAXCHAR;
MaxRight = MINCHAR;
MinWidth = MAXWORD;
MaxWidth = MINWORD;

AveWidthCount = 0;
AveWidthSum = 0L;

CFontHeader.MaxWidth = 0;

for (i = WFontBody.dfFirstChar; i <= WFontBody.dfLastChar; i++) {
	if(CFontHeader.Descriptors[i].Width){
/* ???@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@??? */
/*
printf("Char = %d\r\n", i);
printf("    Offset[Char]    = %d\r\n", CFontHeader.Descriptors[i].Offset);
printf("    ByteCount[Char] = %d\r\n", CFontHeader.Descriptors[i].ByteCount);
printf("    Top[Char]       = %d\r\n", -CFontHeader.Descriptors[i].Top);
printf("    Bottom[Char]    = %d\r\n", CFontHeader.Descriptors[i].Bottom);
printf("    Left[Char]      = %d\r\n", -CFontHeader.Descriptors[i].Left);
printf("    Right[Char]     = %d\r\n", CFontHeader.Descriptors[i].Right);
printf("    Width[Char]     = %d\r\n", CFontHeader.Descriptors[i].Width);
*/
/* ???@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@??? */
		if (-CFontHeader.Descriptors[i].Top < MinTop)
			MinTop = -CFontHeader.Descriptors[i].Top;
		if (-CFontHeader.Descriptors[i].Top > MaxTop)
			MaxTop = -CFontHeader.Descriptors[i].Top;
		if (CFontHeader.Descriptors[i].Bottom < MinBottom)
			MinBottom = CFontHeader.Descriptors[i].Bottom;
		if (CFontHeader.Descriptors[i].Bottom > MaxBottom)
			MaxBottom = CFontHeader.Descriptors[i].Bottom;
		if (-CFontHeader.Descriptors[i].Left < MinLeft)
			MinLeft = -CFontHeader.Descriptors[i].Left;
		if (-CFontHeader.Descriptors[i].Left > MaxLeft)
			MaxLeft = -CFontHeader.Descriptors[i].Left;
		if (CFontHeader.Descriptors[i].Right < MinRight)
			MinRight = CFontHeader.Descriptors[i].Right;
		if (CFontHeader.Descriptors[i].Right > MaxRight)
			MaxRight = CFontHeader.Descriptors[i].Right;
		if (CFontHeader.Descriptors[i].Width < MinWidth)
			MinWidth = CFontHeader.Descriptors[i].Width;
		if (CFontHeader.Descriptors[i].Width > MaxWidth)
			MaxWidth = CFontHeader.Descriptors[i].Width;

		ThisWidth = CFontHeader.Descriptors[i].Right +
			    CFontHeader.Descriptors[i].Left;
		if (ThisWidth < 0) ThisWidth = -ThisWidth;

		if (ThisWidth > CFontHeader.MaxWidth)
			CFontHeader.MaxWidth = ThisWidth;

		if ((i >= 'A') && (i <= 'z')) {
			AveWidthSum += ThisWidth;
			AveWidthCount++;
			}
		}
	}


printf("Top                     = %d to %d\r\n", MinTop, MaxTop);
printf("Bottom                  = %d to %d\r\n", MinBottom, MaxBottom);
printf("Left                    = %d to %d\r\n", MinLeft, MaxLeft);
printf("Right                   = %d to %d\r\n", MinRight, MaxRight);
printf("Width                   = %d to %d\r\n", MinWidth, MaxWidth);
printf("FirstChar, LastChar     = %d to %d\r\n", WFontBody.dfFirstChar,
						 WFontBody.dfLastChar);
printf("DefaultChar             = %d\r\n", WFontBody.dfDefaultChar);
printf("MaxWidth                = %d\r\n", CFontHeader.MaxWidth);
printf("AvgWidth                = %d\r\n", AveWidthSum/AveWidthCount);


WFontBody.dfType = PF_VECTOR_TYPE;
WFontBody.dfPoints = 36;
WFontBody.dfVertRes = 2;
WFontBody.dfHorizRes = 3;
WFontBody.dfAscent = CFontHeader.Descriptors['A'].Bottom +
		     CFontHeader.Descriptors['['].Top;
WFontBody.dfInternalLeading = -CFontHeader.Descriptors['A'].Top +
			      CFontHeader.Descriptors['['].Top;
WFontBody.dfExternalLeading = 2; /* ???????? */

WFontBody.dfItalic = ((((FontCode >= 64) && (FontCode <= 127)) ||
		       ((FontCode >= 192) && (FontCode <= 255))) ? 1 : 0);

WFontBody.dfWeight = (((FontCode >= 128) && (FontCode <= 255)) ?
		      FW_BOLD :
		      FW_NORMAL);

WFontBody.dfUnderline = 0;
WFontBody.dfStrikeOut = 0;
WFontBody.dfCharSet = CHARSET;
WFontBody.dfPixWidth = 0;
WFontBody.dfPixHeight = CFontHeader.Descriptors['j'].Bottom +
			CFontHeader.Descriptors['['].Top;
WFontBody.dfPitchAndFamily = 1;
WFontBody.dfAvgWidth = AveWidthSum/AveWidthCount;
WFontBody.dfMaxWidth = CFontHeader.MaxWidth;
WFontBody.dfWidthBytes = 0;
WFontBody.dfDevice = 0L;


printf("dfAscent                = %d\r\n", WFontBody.dfAscent	      );
printf("dfInternalLeading       = %d\r\n", WFontBody.dfInternalLeading);
printf("dfExternalLeading       = %d\r\n", WFontBody.dfExternalLeading);
printf("dfPixHeight             = %d\r\n", WFontBody.dfPixHeight      );
printf("dfPixWidth              = %d\r\n", WFontBody.dfPixWidth       );
printf("\r\n");


FontFaceCode = (FontCode>>3&0x07);
if (FontFaceCode < 5) {
    FontFaceCode /= 2;
    }
  else if (FontFaceCode < 6) {
    FontFaceCode = 3;
    }
  else if (FontFaceCode < 7) {
    FontFaceCode = 4;
    }
  else {
    FontFaceCode = 5;
    }
/* printf("FontCode, FontFaceCode  = %d, %d\r\n", FontCode, FontFaceCode); */

WFontBody.dfPitchAndFamily |= FontFamilies[FontFaceCode];

printf("dfPitchAndFamily        = %d\r\n", WFontBody.dfPitchAndFamily );
printf("\r\n");


Ptr = FontFaceNames[FontFaceCode];

printf("dfFace                  = %s\r\n", Ptr);

WMapsPtr = WFontBody.dfMaps +
		       ((WFontBody.dfLastChar - WFontBody.dfFirstChar + 2)*4);
WFontBody.dfFace = (unsigned long int)
	 (((WORD)WMapsPtr - (WORD)&(WFontBody.dfType)) + sizeof(WFontHeader));
while (*WMapsPtr++ = *Ptr++) ;

WFontBody.dfBitsPointer = 0L;
WFontBody.dfBitsOffset = (unsigned long int)
	 (((WORD)WMapsPtr - (WORD)&(WFontBody.dfType)) + sizeof(WFontHeader));

if (WFontBody.dfBitsOffset&1) {
    WFontBody.dfBitsOffset++;
    WMapsPtr++;
    }

FirstdfBitsOffset = (WORD)WMapsPtr;


/* Start building the characters. */
StartWOutput();


for (i = 32; i <= 255; i++) {

    if((i > 126) && (i < TRANSLIMIT)){
	j = (WFontBody.dfFirstChar + WFontBody.dfDefaultChar);
    }
    else if(i >= TRANSLIMIT){
	j = (Trans[i-TRANSLIMIT] != NULL) ? Trans[i-TRANSLIMIT] : (WFontBody.dfFirstChar + WFontBody.dfDefaultChar);
    }
    else{
	j = i;
    }

    if (CFontHeader.Descriptors[j].Width){

	StartWChar(-CFontHeader.Descriptors[j].Left,
		   -CFontHeader.Descriptors['['].Top,
		    CFontHeader.Descriptors[j].Right +
		    CFontHeader.Descriptors[j].Left);

	if (CFontHeader.Descriptors[j].ByteCount) {
	    PenUp = TRUE;
	    pStroke = CFontBody + CFontHeader.Descriptors[j].Offset;

	    do {
		StrokeH = *pStroke++;
		StrokeV = *pStroke++;
		X = (StrokeH & 0x7F);
		Y = (StrokeV & 0x7F);
		AddWStroke(X, Y, PenUp);
		PenUp = (StrokeH & 0x80);
	    } while (!(StrokeV & 0x80));
	}
    }
    else {
	StartWChar(0, 0, 0);
    }
NEXTCHAR:;
    EndWChar();
}

EndWOutput();


WFontHeader.Version = 0x100;
WFontHeader.Size = (unsigned long int)
	 (((WORD)WMapsPtr - (WORD)&(WFontBody.dfType)) + sizeof(WFontHeader));
Ptr = "(C) Copyright Microsoft 1985";
Ptr1 = WFontHeader.Copyright;
while (*Ptr1++ = *Ptr++) ;


/* Create the output font file. */

if (argc < 1) {

    /* Read in the filename. */
    printf("Enter the filename of the output file - ");
    fflush(stdout);
    scanf("%s", Filename);
    printf("The output file is %s\r\n", Filename);
    if ((FileNumber = open(Filename, O_CREAT|O_TRUNC|O_BINARY|O_WRONLY, 0600))
									< 0) {
	printf("Error creating %s for output.\r\n", Filename);
	exit(1);
	}
    }
  else {
    printf("The output file is %s\r\n", *++argv);
    if ((FileNumber = open(*argv, O_CREAT|O_TRUNC|O_BINARY|O_WRONLY, 0600))
									< 0) {
	printf("Error creating %s for output.\r\n", *argv);
	exit(1);
	}
    }

/* First write just the header. */
if (write(FileNumber, &WFontHeader, sizeof(WFontHeader))
				    != sizeof(WFontHeader)) {
    printf("Error writing font header.\r\n");
    exit(1);
    }

/* Now write the rest of the font file. */
if (write(FileNumber, &WFontBody, (WFontHeader.Size - sizeof(WFontHeader)))
				!= (WFontHeader.Size - sizeof(WFontHeader))) {
    printf("Error writing font body.\r\n");
    exit(1);
    }

/* Close it. */
close(FileNumber);

}
