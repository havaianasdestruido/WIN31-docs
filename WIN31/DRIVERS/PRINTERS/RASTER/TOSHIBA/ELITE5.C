#include "printer.h"
#include "gdidefs.inc"
#include "..\epson\epson.h"
#include "..\device.h"

char FntFile[] = "elite5.fnt";

char DeviceName[] = "Toshiba 24 Pins";	  /* see dfDevice */

char FaceName[] = "Elite Expanded";	/* see dfFace */

char EscapeBFont[] = "\033*1\033!\033E10";     /* lins 10/6/89 */
char EscapeEFont[] = "\033*2\033\"\033E12";    /* lins 10/6/89 */

FONTINFO FontInfo = {
	0x80,	/* dfType (0x0080 is device font) */
	16,	/* dfPoints (in 1/72") */
	180,	/* dfVertRes */
	180,	/* dfHorizRes */
	21,	/* dfAscent */
	0,	/* dfInternalLeading */
	9,	/* dfExternalLeading */
	0,	/* dfItalic */
	0,	/* dfUnderline */
	0,	/* dfStrikeOut */
	400,	/* dfWeight */
	0,	/* dfCharSet */
	30,	/* dfPixWidth */
	27,	/* dfPixHeight */
	0x30,	/* dfPitchAndFamily
		 * low bit is variable pitch flag
		 *    0 => FF_DONTCARE
		 *    1 => FF_ROMAN
		 *    2 => FF_SWISS
		 *    3 => FF_MODERN
		 *    4 => FF_SCRIPT
		 *    5 => FF_DECORATIVE
		 */
	30,	/* dfAvgWidth */
	30,	/* dfMaxWidth */
	0x20,	/* dfFirstChar */
	0xff,	/* dfLastChar */
	0x2e,	/* dfDefaultChar + dfFirstChar */
	0x20,	/* dfBreakChar + dfFirstChar */
	0,	/* dfWidthBytes ( = 0 ) */
	0x41,	/* dfDevice - see DeviceName */
	0x4f,	/* dfFace - see FaceName */
	0x0,	/* dfBitsPointer ( = 0 ) */
	0x0,	/* dfBitsOffset ( = 0 ) */
};

PRDFONTINFO PrdFontInfo = {	/* Driver Specific Info */
	"",	/* dfFont */
	0,	/* wheel */
		/* bfont: */
	0,	       /* offset */
	00,		/* mod */
	9,	       /* length */
		/* efont: */
	0,	       /* offset */
	00,		/* mod */
	9,	       /* length */
	0x0,	/* widthtable - see WidthTable */
};

/* No Width Table */
int bWidthTable = FALSE;
short WidthTable[] = {
	0,
};
unsigned char WidthFirstChar = 0;
unsigned char WidthLastChar = 0;
