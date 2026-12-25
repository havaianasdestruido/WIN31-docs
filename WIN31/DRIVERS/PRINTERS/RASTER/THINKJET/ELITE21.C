#include "printer.h"
#include "gdidefs.inc"
#include "thinkjet.h"
#include "..\device.h"

char FntFile[] = "elite21.fnt";

char DeviceName[] = "thinkjet"; 	   /* see dfDevice */

char FaceName[] = "Elite Compressed";	   /*	see dfFace */

char EscapeBFont[] = "\017";			     /* lins 9/14/89 */
char EscapeEFont[] = "\022";			     /* lins 9/14/89 */

FONTINFO FontInfo = {
	0x80,	/* dfType (0x0080 is device font) */
	12,	/* dfPoints (in 1/72") */
	0x60,	/* dfVertRes */
	0x60,	/* dfHorizRes */
	10,	/* dfAscent */
	0,	/* dfInternalLeading */
	4,	/* dfExternalLeading */
	0,	/* dfItalic */
	0,	/* dfUnderline */
	0,	/* dfStrikeOut */
	400,	/* dfWeight */
	0,	/* dfCharSet */
#if SCALE == 1
	5,	/* dfPixWidth */
#else
	9,	/* dfPixWidth */
#endif
	12,	/* dfPixHeight */
	0x30,	/* dfPitchAndFamily
		 * low bit is variable pitch flag
		 *    0 => FF_DONTCARE
		 *    1 => FF_ROMAN
		 *    2 => FF_SWISS
		 *    3 => FF_MODERN
		 *    4 => FF_SCRIPT
		 *    5 => FF_DECORATIVE
		 */
#if SCALE == 1
	5,	/* dfAvgWidth */
	5,	/* dfMaxWidth */
#else
	9,	/* dfAvgWidth */
	9,	/* dfMaxWidth */
#endif
	0x20,	/* dfFirstChar */
	0xfe,	/* dfLastChar */
	0x2e,  /* dfDefaultChar + dfFirstChar */
	0x20,	/* dfBreakChar + dfFirstChar */
	0,	/* dfWidthBytes ( = 0 ) */
	0x0,	/* dfDevice - see DeviceName */
	0x0,   /* dfFace - see FaceName */
	0x0,	/* dfBitsPointer ( = 0 ) */
	0x0,	/* dfBitsOffset ( = 0 ) */
};

PRDFONTINFO PrdFontInfo = {	/* Driver Specific Info */
	"",	/* dfFont */
	1,	/* this font does not have exact width it is 4.5 pixels */
		/* bfont: */
	0,		/* offset */
	0,		/* mod */
	1,		/* length */
		/* efont: */
	0,		/* offset */
	0,		/* mod */
	1,		/* length */
	0x0,	/* widthtable - see WidthTable */
};

/* No Width Table */
int bWidthTable = FALSE;
short WidthTable[] = {
	0,
};
unsigned char WidthFirstChar = 0;
unsigned char WidthLastChar = 0;
