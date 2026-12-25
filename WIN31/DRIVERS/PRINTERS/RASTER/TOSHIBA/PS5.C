#include "printer.h"
#include "gdidefs.inc"
#include "..\epson\epson.h"
#include "..\device.h"

char FntFile[] = "ps5.fnt";

char DeviceName[] = "Toshiba 24 Pins";	/* see dfDevice */

char FaceName[] = "Proportional Expanded";

char EscapeBFont[] = "\033*3\033!";	/* lins 10/6/89 */
char EscapeEFont[] = "\033\"\033*2";	/* lins 10/6/89 */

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
	36,	/* dfAvgWidth */
	36,	/* dfMaxWidth */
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
	05,		/* length */
		/* efont: */
	0,		/* offset */
	00,		/* mod */
	05,		/* length */
	0x64,	/* widthtable - see WidthTable */
};

int bWidthTable = TRUE;
short WidthTable[] = {
	36,	/* 0x20 */
	18,	/* 0x21 */
	26,	/* 0x22 */
	36,	/* 0x23 */
	32,	/* 0x24 */
	34,	/* 0x25 */
	34,	/* 0x26 */
	14,	/* 0x27 */
	20,	/* 0x28 */
	20,	/* 0x29 */
	28,	/* 0x2a */
	34,	/* 0x2b */
	16,	/* 0x2c */
	32,	/* 0x2d */
	16,	/* 0x2e */
	28,	/* 0x2f */
	32,	/* 0x30 */
	32,	/* 0x31 */
	32,	/* 0x32 */
	32,	/* 0x33 */
	32,	/* 0x34 */
	32,	/* 0x35 */
	32,	/* 0x36 */
	32,	/* 0x37 */
	32,	/* 0x38 */
	32,	/* 0x39 */
	18,	/* 0x3a */
	18,	/* 0x3b */
	30,	/* 0x3c */
	34,	/* 0x3d */
	30,	/* 0x3e */
	28,	/* 0x3f */
	34,	/* 0x40 */
	36,	/* 0x41 */
	34,	/* 0x42 */
	34,	/* 0x43 */
	34,	/* 0x44 */
	34,	/* 0x45 */
	34,	/* 0x46 */
	34,	/* 0x47 */
	36,	/* 0x48 */
	28,	/* 0x49 */
	32,	/* 0x4a */
	36,	/* 0x4b */
	34,	/* 0x4c */
	36,	/* 0x4d */
	36,	/* 0x4e */
	34,	/* 0x4f */
	34,	/* 0x50 */
	34,	/* 0x51 */
	36,	/* 0x52 */
	34,	/* 0x53 */
	34,	/* 0x54 */
	34,	/* 0x55 */
	36,	/* 0x56 */
	36,	/* 0x57 */
	36,	/* 0x58 */
	36,	/* 0x59 */
	32,	/* 0x5a */
	22,	/* 0x5b */
	28,	/* 0x5c */
	22,	/* 0x5d */
	26,	/* 0x5e */
	36,	/* 0x5f */
	26,	/* 0x60 */
	34,	/* 0x61 */
	34,	/* 0x62 */
	32,	/* 0x63 */
	34,	/* 0x64 */
	34,	/* 0x65 */
	28,	/* 0x66 */
	34,	/* 0x67 */
	36,	/* 0x68 */
	26,	/* 0x69 */
	26,	/* 0x6a */
	36,	/* 0x6b */
	26,	/* 0x6c */
	36,	/* 0x6d */
	36,	/* 0x6e */
	34,	/* 0x6f */
	36,	/* 0x70 */
	36,	/* 0x71 */
	32,	/* 0x72 */
	34,	/* 0x73 */
	28,	/* 0x74 */
	36,	/* 0x75 */
	36,	/* 0x76 */
	36,	/* 0x77 */
	36,	/* 0x78 */
	36,	/* 0x79 */
	34,	/* 0x7a */
	22,	/* 0x7b */
	16,	/* 0x7c */
	22,	/* 0x7d */
	26,	/* 0x7e */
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
	26,	/* 0xa0 */
	34,	/* 0xa1 */
	32,	/* 0xa2 */
	32,	/* 0xa3 */
	26,	/* 0xa4 */
	34,	/* 0xa5 */
	22,	/* 0xa6 */
	24,	/* 0xa7 */
	28,	/* 0xa8 */
	30,	/* 0xa9 */
	34,	/* 0xaa */
	34,	/* 0xab */
	36,	/* 0xac */
	36,	/* 0xad */
	36,	/* 0xae */
	32,	/* 0xaf */
	32,	/* 0xb0 */
	36,	/* 0xb1 */
	34,	/* 0xb2 */
	34,	/* 0xb3 */
	28,	/* 0xb4 */
	30,	/* 0xb5 */
	34,	/* 0xb6 */
	34,	/* 0xb7 */
	36,	/* 0xb8 */
	32,	/* 0xb9 */
	36,	/* 0xba */
	34,	/* 0xbb */
	36,	/* 0xbc */
	34,	/* 0xbd */
	26,	/* 0xbe */
	30,	/* 0xbf */
};

unsigned char WidthFirstChar = 0x20;
unsigned char WidthLastChar = 0xbf;
