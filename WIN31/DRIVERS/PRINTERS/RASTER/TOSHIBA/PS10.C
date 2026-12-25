#include "printer.h"
#include "gdidefs.inc"
#include "..\epson\epson.h"
#include "..\device.h"

char FntFile[] = "ps10.fnt";

char DeviceName[] = "Toshiba 24 Pins";	/* see dfDevice */

char FaceName[] = "Proportional";	/* see dfFace */

char EscapeBFont[] = "\033*3";		/* lins 10/6/89 */
char EscapeEFont[] = "\033*2";		/* lins 10/6/89 */


FONTINFO FontInfo = {
	0x80,	/* dfType (0x0080 is device font) */
	12,	/* dfPoints (in 1/72") */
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
	0,	/* dfPixWidth */
	27,	/* dfPixHeight */
	0x21,	/* dfPitchAndFamily
		 * low bit is variable pitch flag
		 *    0 => FF_DONTCARE
		 *    1 => FF_ROMAN
		 *    2 => FF_SWISS
		 *    3 => FF_MODERN
		 *    4 => FF_SCRIPT
		 *    5 => FF_DECORATIVE
		 */
	18,	/* dfAvgWidth */
	18,	/* dfMaxWidth */
	0x20,	/* dfFirstChar */
	0xff,	/* dfLastChar */
	0x2e,	/* dfDefaultChar + dfFirstChar */
	0x20,	/* dfBreakChar + dfFirstChar */
	0,	/* dfWidthBytes ( = 0 ) */
	0x41,	/* dfDevice - see DeviceName */
	0x4e,	/* dfFace - see FaceName */
	0x0,	/* dfBitsPointer ( = 0 ) */
	0x0,	/* dfBitsOffset ( = 0 ) */
};

PRDFONTINFO PrdFontInfo = {	/* Driver Specific Info */
	"",	/* dfFont */
	0,	/* wheel */
		/* bfont: */
	0,		/* offset */
	00,		/* mod */
	03,		/* length */
		/* efont: */
	0,		/* offset */
	00,		/* mod */
	03,		/* length */
	0x5b,	/* widthtable - see WidthTable */
};

int bWidthTable = TRUE;
short WidthTable[] = {
	18,	/* 0x20 */
	9,	/* 0x21 */
	13,	/* 0x22 */
	18,	/* 0x23 */
	16,	/* 0x24 */
	17,	/* 0x25 */
	17,	/* 0x26 */
	7,	/* 0x27 */
	10,	/* 0x28 */
	10,	/* 0x29 */
	14,	/* 0x2a */
	17,	/* 0x2b */
	8,	/* 0x2c */
	16,	/* 0x2d */
	8,	/* 0x2e */
	14,	/* 0x2f */
	16,	/* 0x30 */
	16,	/* 0x31 */
	16,	/* 0x32 */
	16,	/* 0x33 */
	16,	/* 0x34 */
	16,	/* 0x35 */
	16,	/* 0x36 */
	16,	/* 0x37 */
	16,	/* 0x38 */
	16,	/* 0x39 */
	9,	/* 0x3a */
	9,	/* 0x3b */
	15,	/* 0x3c */
	17,	/* 0x3d */
	15,	/* 0x3e */
	14,	/* 0x3f */
	17,	/* 0x40 */
	18,	/* 0x41 */
	17,	/* 0x42 */
	17,	/* 0x43 */
	17,	/* 0x44 */
	17,	/* 0x45 */
	17,	/* 0x46 */
	17,	/* 0x47 */
	18,	/* 0x48 */
	14,	/* 0x49 */
	16,	/* 0x4a */
	18,	/* 0x4b */
	17,	/* 0x4c */
	18,	/* 0x4d */
	18,	/* 0x4e */
	17,	/* 0x4f */
	17,	/* 0x50 */
	17,	/* 0x51 */
	18,	/* 0x52 */
	17,	/* 0x53 */
	17,	/* 0x54 */
	17,	/* 0x55 */
	18,	/* 0x56 */
	18,	/* 0x57 */
	18,	/* 0x58 */
	18,	/* 0x59 */
	16,	/* 0x5a */
	11,	/* 0x5b */
	14,	/* 0x5c */
	11,	/* 0x5d */
	13,	/* 0x5e */
	18,	/* 0x5f */
	13,	/* 0x60 */
	17,	/* 0x61 */
	17,	/* 0x62 */
	16,	/* 0x63 */
	17,	/* 0x64 */
	17,	/* 0x65 */
	14,	/* 0x66 */
	17,	/* 0x67 */
	18,	/* 0x68 */
	13,	/* 0x69 */
	13,	/* 0x6a */
	18,	/* 0x6b */
	13,	/* 0x6c */
	18,	/* 0x6d */
	18,	/* 0x6e */
	17,	/* 0x6f */
	18,	/* 0x70 */
	18,	/* 0x71 */
	16,	/* 0x72 */
	17,	/* 0x73 */
	14,	/* 0x74 */
	18,	/* 0x75 */
	18,	/* 0x76 */
	18,	/* 0x77 */
	18,	/* 0x78 */
	18,	/* 0x79 */
	17,	/* 0x7a */
	11,	/* 0x7b */
	8,	/* 0x7c */
	11,	/* 0x7d */
	13,	/* 0x7e */
	0,	/* 0x7f */
	0,	/* 0x80 */
	0,	/* 0x81 */
	0,	/* 0x82 */
	0,	/* 0x83 */
	0,	/* 0x84 */
	0,	/* 0x85 */
	0,	/* 0x86 */
	0,	/* 0x87 */
	0,	/* 0x88 */
	0,	/* 0x89 */
	0,	/* 0x8a */
	0,	/* 0x8b */
	0,	/* 0x8c */
	0,	/* 0x8d */
	0,	/* 0x8e */
	0,	/* 0x8f */
	0,	/* 0x90 */
	0,	/* 0x91 */
	0,	/* 0x92 */
	0,	/* 0x93 */
	0,	/* 0x94 */
	0,	/* 0x95 */
	0,	/* 0x96 */
	0,	/* 0x97 */
	0,	/* 0x98 */
	0,	/* 0x99 */
	0,	/* 0x9a */
	0,	/* 0x9b */
	0,	/* 0x9c */
	0,	/* 0x9d */
	0,	/* 0x9e */
	0,	/* 0x9f */
	13,	/* 0xa0 */
	17,	/* 0xa1 */
	16,	/* 0xa2 */
	16,	/* 0xa3 */
	13,	/* 0xa4 */
	17,	/* 0xa5 */
	11,	/* 0xa6 */
	12,	/* 0xa7 */
	14,	/* 0xa8 */
	15,	/* 0xa9 */
	17,	/* 0xaa */
	17,	/* 0xab */
	18,	/* 0xac */
	18,	/* 0xad */
	18,	/* 0xae */
	16,	/* 0xaf */
	16,	/* 0xb0 */
	18,	/* 0xb1 */
	17,	/* 0xb2 */
	17,	/* 0xb3 */
	14,	/* 0xb4 */
	15,	/* 0xb5 */
	17,	/* 0xb6 */
	17,	/* 0xb7 */
	18,	/* 0xb8 */
	16,	/* 0xb9 */
	18,	/* 0xba */
	17,	/* 0xbb */
	18,	/* 0xbc */
	17,	/* 0xbd */
	13,	/* 0xbe */
	15,	/* 0xbf */
};

unsigned char WidthFirstChar = 0x20;
unsigned char WidthLastChar = 0xbf;
