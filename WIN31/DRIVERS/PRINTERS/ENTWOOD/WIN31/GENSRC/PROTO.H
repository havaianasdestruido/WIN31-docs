/* Function prototypes used by generic Windows printer driver */

/* Modification history (start 10-24-90 GP): "proto.h"
	date		by	reason
	10-26-90	GP	make 10-24 chg conditional to WIN30EXTDEV definition
	10-24-90	GP	chg LPDEVMODE to LPGENDEVMODE
	*********************************************************
*/
/* Windows functions */

HANDLE  FAR PASCAL LockSegment( WORD );
HANDLE  FAR PASCAL UnlockSegment( WORD );
HANDLE  FAR PASCAL LoadLibrary( LPSTR );
HANDLE  FAR PASCAL FreeLibrary( HANDLE );

int     FAR PASCAL SetRect(LPRECT, int, int, int, int);
int     FAR PASCAL SetRectEmpty(LPRECT);
int     FAR PASCAL CopyRect(LPRECT, LPRECT);
int     FAR PASCAL InflateRect(LPRECT, int, int);
int     FAR PASCAL IntersectRect(LPRECT, LPRECT, LPRECT);
int     FAR PASCAL UnionRect(LPRECT, LPRECT, LPRECT);
int     FAR PASCAL OffsetRect(LPRECT, int, int);
BOOL    FAR PASCAL IsRectEmpty(LPRECT);
BOOL    FAR PASCAL PtInRect(LPRECT, LPPOINT);

int     FAR PASCAL GetProfileInt(LPSTR, LPSTR, int);
FARPROC far PASCAL GetProcAddress(HANDLE, FARP);
int     FAR PASCAL LoadString(HANDLE, unsigned, LPSTR, int);
void    far pascal MessageBox(HANDLE, LPSTR, LPSTR, short);

/* Windows Brute functions */

	  far PASCAL dmBitblt(LPDEVICE, short, short, BITMAP far *, short, short, short, short, long, long, long);
LONG  far PASCAL dmColorInfo(LPDEVICE, long, long);
	  far PASCAL dmEnumDFonts(LPDEVICE, long, long, long);
	  far PASCAL dmEnumObj(LPDEVICE, short, long, long);
	  far PASCAL dmOutput(LPDEVICE, short, short, LPPOINT, long, long, long, long );
LONG  far PASCAL dmPixel(LPDEVICE, short, short, long,long);
	  far PASCAL dmRealizeObject(LPDEVICE, short, LPSTR, LPSTR, LPSTR);
	  far PASCAL dmScanLR(LPDEVICE, short, short, long, short);
	  far PASCAL dmTranspose(LPSTR, LPSTR, short);
LONG  far PASCAL dmStrBlt(LPDEVICE, short, short, LPRECT, LPSTR, short, LPFONTINFO, LPDRAWMODE, LPTEXTXFORM);

/* color library entry points */

	 far PASCAL cBitblt(LPDEVICE, short, short, BITMAP far *, short, short, short, short, long, long, long);
LONG far PASCAL cColorInfo(LPDEVICE, long, long);
	 far PASCAL cOutput(LPDEVICE, short, short, LPPOINT, long, long, long, long );
LONG far PASCAL cPixel(LPDEVICE, short, short, long, long);
LONG far PASCAL cPixel2(LPDEVICE, short, short, long, long);
	 far PASCAL cRealizeObject(LPDEVICE, short, LPSTR, LPSTR, LPSTR);
	 far PASCAL cScanLR(LPDEVICE, short, short, long, short);

/* Generic driver entry points */

long  far PASCAL GdStrBlt(LPDEVICE, short, short, LPRECT,  LPSTR, short, LPFONTINFO, LPDRAWMODE, LPTEXTXFORM);
long  far PASCAL GdExtTextOut(LPDEVICE, short, short, LPRECT, LPSTR, short,
				 LPFONTINFO, LPDRAWMODE, LPTEXTXFORM, short far *, LPRECT, WORD);
	  far PASCAL GdGetCharWidth(LPDEVICE, short far *, BYTE, BYTE, LPFONTINFO,
				 LPDRAWMODE, LPTEXTXFORM);

/* font installer */

short       FAR PASCAL AddFontResource( LPSTR);
void        FAR PASCAL RemoveFontResource( LPSTR );

/* driver internal functions */

void  FAR  PASCAL Copy(LPSTR, LPSTR, short);
short FAR  PASCAL OffsetClipRect(LPRECT, short, short);
long  far  PASCAL StrBlt(LPDEVICE, short, short, LPRECT,  LPSTR, short, LPFONTINFO, LPDRAWMODE, LPTEXTXFORM);
	  FAR  PASCAL myWrite(LPDEVICE, LPSTR, short);
	  FAR  PASCAL myWriteDecimal(LPDEVICE, short);
	  FAR  PASCAL myWriteDecimalPair(LPDEVICE, short, char, short);
	  FAR  PASCAL myWriteHex(LPDEVICE, short);
short FAR  PASCAL myWriteSpool(LPDEVICE);
	  FAR  PASCAL dump(LPDEVICE);
	  FAR  PASCAL sstrip(LPSTR, short);
short FAR  PASCAL fake(LPDEVICE far *, short far *, short far *);
	  FAR  PASCAL line_out(LPDEVICE, LPSTR, short, short, char);
	  FAR  PASCAL YMoveTo(LPDEVICE, short);
	  FAR  PASCAL XMoveTo(LPDEVICE, short, short);
	  FAR  PASCAL XYMoveTo(LPDEVICE, short, short);
long  far  PASCAL chStrBlt(LPDEVICE, short, short, LPSTR, short, LPFONTINFO,
					LPDRAWMODE, LPTEXTXFORM, LPRECT, short far *);
short far  PASCAL chRealizeObject(LPDEVICE, short, LPLOGFONT, LPFONTINFO, LPTEXTXFORM);
	  FAR  PASCAL ch_line_out(LPDEVICE, short);
	  FAR  PASCAL heapinit(LPDEVICE);
long  FAR  PASCAL str_out(LPDEVICE, LPSTR, short, LPFONTINFO, LPDRAWMODE,
						  LPTEXTXFORM, short far *);
short FAR  PASCAL StartStyle(LPDEVICE, LPFONTINFO, LPTEXTXFORM);
short FAR  PASCAL EndStyle(LPDEVICE, LPFONTINFO, LPTEXTXFORM);
	  FAR  PASCAL InsertString(LPDEVICE, short, short, short, short, long);
	  FAR  PASCAL char_out(LPDEVICE, LPFONTINFO, unsigned char, short, short);
	  FAR  PASCAL myFree(LPDEVICE, short);
	  FAR  PASCAL myAlloc(LPDEVICE, short);
	  FAR  PASCAL SelectColor(LPDEVICE, short);
	  FAR  PASCAL SelectTextColor(LPDEVICE, LPDRAWMODE);
	  FAR  PASCAL SelectFont(LPDEVICE, short, short);
	  FAR  PASCAL chSetup(LPDEVICE, LPFONTINFO);
short FAR  PASCAL DeltaX(LPDEVICE, short);
short FAR  PASCAL SetCharExtra(LPDEVICE, short);
	  FAR  PASCAL TextXYadjust(LPDEVICE, short far *, short far *, LPFONTINFO);
FARPROC FAR PASCAL GetFnAddress(LPDEVICE, FNADDRESS *, short);
unsigned char FAR PASCAL CheckChar(LPDEVICE, LPFONTINFO, unsigned char);
	  far  cdecl  SendCommand(LPDEVICE, short,...);
	  FAR  PASCAL IsCommand(LPDEVICE, short);
void  FAR         Fnt_Fct(LPDEVICE, short, short);
void  FAR         Fnt_Hp(LPDEVICE, short, short);
BOOL  FAR  PASCAL GetResourceData(HANDLE, short, unsigned);
void  FAR  PASCAL HexaBox(LPSTR, short);

#ifdef	WIN30EXTDEV		/* GP 10-26-90 */
void  FAR  PASCAL GetDeviceMode(LPSTR, LPGENDEVMODE, HANDLE);
void  FAR  PASCAL SaveDeviceMode(LPSTR, LPGENDEVMODE, HANDLE);
void  FAR  PASCAL BuildDeviceMode(LPSTR, LPGENDEVMODE, HANDLE);
#else		/* now old defs (10-26-90 GP ) */
void  FAR  PASCAL GetDeviceMode(LPSTR, LPDEVMODE, HANDLE);
void  FAR  PASCAL SaveDeviceMode(LPSTR, LPDEVMODE, HANDLE);
void  FAR  PASCAL BuildDeviceMode(LPSTR, LPDEVMODE, HANDLE);
#endif
BOOL  FAR  PASCAL GdDialogFn(HWND, unsigned, WORD, LONG);
BOOL  FAR  PASCAL GdNationFn(HWND, unsigned, WORD, LONG);
short             FillListBox(HWND, short);
void              UpdateCartNum(HWND, short);
short             GetWinItemValue(LPSTR);
void              SaveWinItemValue(LPSTR, LPSTR, LPSTR, short);
BYTE  far PASCAL  Special(LPDEVICE, short, BYTE);
short FAR PASCAL  Scale(LPDEVICE, short, short, short);
	  FAR PASCAL  ScaleWidths(LPDEVICE, LPFONTINFO, short, short);

int   far PASCAL lstrcmp( LPSTR, LPSTR );
LPSTR far PASCAL lstrcpy( LPSTR, LPSTR );

/* Entwood functions - for testing with Entwood drivers */
	  FAR  PASCAL Initialize(LPDEVICE);
	  FAR  PASCAL Terminate(LPDEVICE);
BOOL  far  PASCAL FontOK(LPDEVICE, LPSTR);
LPSTR far  PASCAL lpPfmExtension(LPSTR);
	  FAR  PASCAL GetAllFontInfo(LPDEVICE, LPSTR);
	  FAR  PASCAL DownloadFont(LPDEVICE, short);

