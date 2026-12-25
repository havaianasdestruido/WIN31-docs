//-----------------------------------------------------------------------------
// Brute routines from GDI
//-----------------------------------------------------------------------------

short	far PASCAL  dmBitblt(LPBITMAP, short, short, BITMAP far *, short, short,
			    short, short, long, long, LPDRAWMODE);
long	far PASCAL  dmColorInfo(LPBITMAP, long, long);
short	far PASCAL  dmEnumDFonts(LPBITMAP, LPSTR, FARPROC, long);
short	far PASCAL  dmEnumObj(LPBITMAP, short, long, long);
short	far PASCAL  dmOutput(LPBITMAP, short, short, LPPOINT, long, long, long, LPRECT);
short	far PASCAL  dmPixel(LPBITMAP, short, short, long,long);
short	far PASCAL  dmRealizeObject(LPBITMAP, short, LPSTR, LPSTR, LPTEXTXFORM);
LONG	far PASCAL  dmStrBlt(LPBITMAP, short, short, LPRECT, LPSTR, short, LPFONTINFO, LPDRAWMODE, LPTEXTXFORM);
short	far PASCAL  dmScanLR(LPBITMAP, short, short, long, short);

long	far  PASCAL dmExtTextOut(LPBITMAP, short, short, LPRECT, LPSTR, short, LPFONTINFO,
			LPDRAWMODE, LPTEXTXFORM, LPSHORT, LPRECT, WORD);
long	far  PASCAL dmGetCharWidth(LPBITMAP, LPSHORT, BYTE, BYTE, LPFONTINFO,
			LPDRAWMODE, LPTEXTXFORM);

WORD	FAR PASCAL AllocSelector(WORD);
WORD	FAR PASCAL FreeSelector(WORD);

// local dmEnable routine to get fake GDIINFO for DIB driver
short	FAR  PASCAL dmEnable(LPGDIINFO, short, LPSTR, LPSTR, LPDM);

//-----------------------------------------------------------------------------
//  OUTPUT segment: physical.c
//-----------------------------------------------------------------------------

short	NEAR PASCAL RelXMoveto(LPDV, short);
short	FAR  PASCAL JustifyX(LPDV, short);
short	FAR  PASCAL YMoveto(LPDV, short, short);
short	FAR  PASCAL XMoveto(LPDV, short, short);
short	FAR  PASCAL XYMoveto(LPDV, short, short);

short	NEAR PASCAL FineXMoveto(LPDV, short);
short	FAR  PASCAL SendCmd(LPDV, LPCD, LPSHORT);

LPBITMAP FAR  PASCAL fake(LPDV, LPSHORT, LPSHORT);
LPDV	FAR  PASCAL FixDeviceBlock(LPDV);
// short   FAR	PASCAL WriteSpoolBuf(LPDV, LPSTR, WORD);
short	FAR  PASCAL FlushSpoolBuf(LPDV);
short	FAR  cdecl  WriteChannel(LPDV, WORD, ...);
short	FAR  PASCAL itoa(LPSTR, short);
short	FAR  PASCAL MasterToDevice(LPDV, short, LPDEVICECMD);

short	FAR  PASCAL SelectColor(LPDV, short);
short	FAR  PASCAL SelectTextColor(LPDV, short);
short	FAR  PASCAL WriteDialogBuf(LPDV, short);

//-----------------------------------------------------------------------------
//  DIMAPS segment : dibtorgb.c
//-----------------------------------------------------------------------------

int NEAR PASCAL DibToRGBdevice(LPDV, WORD, WORD, WORD, WORD, WORD, WORD,
        WORD, WORD, LPSTR, LPBITMAPINFOHEADER, LPDRAWMODE, LPRECT);


//-----------------------------------------------------------------------------
//  DUMP segment : dump.c
//-----------------------------------------------------------------------------

VOID	FAR  PASCAL Dump(LPDV);
VOID    NEAR PASCAL DotMatrixDibDump(LPDV);
short	FAR  PASCAL BlockOut(LPDV, short, short, LPSTR, short, short);
//short NEAR PASCAL Invert(LPSTR, short);
//short	NEAR PASCAL ResetAdjacent(LPSTR, short, short);
//short NEAR PASCAL SetBound(LPDV, LPSTR FAR *, LPSHORT);
//short   NEAR PASCAL FindBoundingRect(LPBITMAP, short, short, LPRECT);  8/8/90
//short   NEAR PASCAL SetInterlace(LPDV, LPSTR, short);     8/8/90 removed LinS
//short	NEAR PASCAL shiftbits(LPDV, BYTE FAR *, short);
//VOID	FAR  PASCAL UnInterlace(LPBITMAP, short, short, short);
VOID	FAR  PASCAL Transpose(LPDV, LPSTR, WORD);
VOID	NEAR PASCAL LaserDump(LPDV);
VOID	NEAR PASCAL LaserDibDump(LPDV);

// dumputil.asm:
DWORD   FAR  PASCAL  l_mul(WORD x, WORD y);
LPSTR	FAR  PASCAL GetScanAdr(LPBITMAP, WORD);
LPBYTE	FAR  PASCAL GetNextSegment(LPBYTE, WORD);
BOOL    FAR  PASCAL TransposeBitmap(LPSTR, LPSTR, WORD, WORD, WORD, WORD);
VOID	FAR  PASCAL bmTranspose(LPSTR, LPSTR, short, short);
VOID	FAR  PASCAL bmUnInterlace(LPBYTE, WORD, WORD, WORD, WORD, WORD, WORD, WORD);
BOOL	FAR  PASCAL IsHorizBandWhite(LPBYTE, WORD);
BOOL	FAR  PASCAL IsVertBandWhite(LPBYTE, WORD, WORD, WORD, WORD, WORD, WORD);
VOID	FAR  PASCAL ConvertColor(LPBITMAP, LPBYTE, LPBYTE, WORD, WORD, WORD, WORD);
VOID	FAR  PASCAL RemoveBlack(LPBYTE, LPBYTE, WORD, WORD);
short	FAR  PASCAL SetBound(LPBYTE FAR *, LPSHORT, WORD, WORD);
short	FAR  PASCAL FindLeftBound(LPBYTE, WORD, WORD);
VOID	FAR  PASCAL Invert(LPBYTE, WORD);
VOID    FAR  PASCAL ResetAdjacent(LPBYTE, WORD, WORD);
VOID    FAR  PASCAL shiftbits(LPDV, LPBYTE, WORD);
WORD    FAR  PASCAL LJ_IIP_Comp(LPBYTE, LPBYTE, WORD);
short   FAR  PASCAL NewSetBound (LPBYTE FAR *, LPSHORT, WORD, WORD);
WORD	NEAR PASCAL stripBlanks(WORD, PWORD, WORD);

//-----------------------------------------------------------------------------
//  DUMP segment : hchump.c
//-----------------------------------------------------------------------------
VOID	FAR  PASCAL HcDump(LPDV);

//-----------------------------------------------------------------------------
//  DUMP segment : lhump.c
//-----------------------------------------------------------------------------
void NEAR PASCAL LaserBlockOut(LPDV, short, short, LPSTR, short, short,LPSTR);


//-----------------------------------------------------------------------------
//  INIT segment : enable.c
//-----------------------------------------------------------------------------

HANDLE	FAR  PASCAL LoadCTT(LPDV, short);
HANDLE	FAR  PASCAL LoadData(HANDLE, short, short);
VOID	FAR  PASCAL GetPaperFormat(LPPF, LPDM, LPDH);
VOID	NEAR PASCAL BuildCommandTable(LPDV, LPDH, LPDM);
LPSTR	NEAR PASCAL GetTableInfo(LPDH, short, LPDM);
LPSTR	FAR  PASCAL FarGetTableInfo(LPDH, short, LPDM);
VOID	FAR  PASCAL FontInfoToTextMetric(LPTEXTMETRIC, LPFONTINFO, short, short);
VOID	NEAR PASCAL FillDispatchTab(HANDLE, LPDH, LPFARPROC);
VOID	NEAR PASCAL swap(LPSHORT, LPSHORT);
VOID	NEAR PASCAL SetGdiInfo(LPGDIINFO, short, short, short, short);
short	NEAR PASCAL hypoteneous(short, short);
short	NEAR PASCAL InitPQ(LPDV);
short	NEAR PASCAL InitOutputCtl(LPDV, LPDM);
VOID	NEAR PASCAL GetMinPaperMargins(LPDH, LPDM, LPRECT);
short	FAR  PASCAL InitTTFunc(VOID);
BOOL	NEAR PASCAL SupportTIFF(LPDV, LPDH, LPDM);
short	NEAR PASCAL GetBruteFormat(LPDH, LPMODELDATA, LPSHORT, LPSHORT);
short	NEAR PASCAL FillBrute(LPFNBRUTE, short, short);
VOID	NEAR PASCAL ComputeMinXMoveUnits(LPDV, LPDH);

//-----------------------------------------------------------------------------
//  Escape segment: bandsize.c
//-----------------------------------------------------------------------------
BOOL	FAR  PASCAL GetBandFormat(LPDV);
VOID	FAR  PASCAL FreeBandBuffers(LPDV);

//-----------------------------------------------------------------------------
//  Text segment: disable.c
//-----------------------------------------------------------------------------

short	NEAR PASCAL FreePQ(LPDV);
BOOL	NEAR PASCAL CopyProfileSection(LPSTR, LPSTR);


//-----------------------------------------------------------------------------
//  Text segment: utils.asm
//-----------------------------------------------------------------------------

LONG	FAR  PASCAL UMulDiv(short, short, short);
VOID	FAR  PASCAL Copy(LPSTR, LPSTR, WORD);
VOID	FAR  PASCAL CopyWord(LPSHORT, LPSHORT, WORD);
VOID	FAR  PASCAL SetByteValue(LPSTR, WORD, WORD);
VOID	FAR  PASCAL SetWordValue(LPSHORT, WORD, WORD);
short	FAR  PASCAL MyLocalInit();
LPRECT	FAR  PASCAL OffsetClipRect(LPRECT, LPRECT, short, short);
LPSTR	FAR  PASCAL InitBitmap(LPBITMAP);
VOID	FAR  PASCAL TransformClipRect(LPRECT, short);
BYTE	FAR  PASCAL bRand(LPDWORD);
DWORD	FAR  PASCAL GetFreeMemInfo();

//----------------------------------------------------------------------------
//  Realize segment: realize.c
//----------------------------------------------------------------------------

short	NEAR PASCAL RealizeFont(LPDV, LPLOGFONT, LPFONTINFO, LPTEXTXFORM);
short	NEAR PASCAL udDeleteFont(LPDV, LPFONTINFO);
VOID	NEAR PASCAL TmToStruct(LPTEXTMETRIC, LPSTR, short);
VOID	NEAR PASCAL ScaleFont(LPDV, LPFONTINFO, LPTEXTMETRIC);
short	NEAR PASCAL RealizeBrush(LPDV, LPBITMAP, LPLOGBRUSH, LPSTR);
short	NEAR PASCAL RealizePen(LPDV, LPBITMAP, LPLOGPEN, LPSTR);
VOID	NEAR PASCAL BuildHalftoneBrush(LPBYTE, LPBITMAP, short);
BYTE	NEAR PASCAL Intensity(BYTE, short);
short	NEAR PASCAL BuildEngineFontMap(LPDV, LPFONTMAP, LPLOGFONT);
VOID	NEAR PASCAL SelectCTT(LPDV, short);
short	FAR PASCAL AdjustSpotDi(short, short, short);

//----------------------------------------------------------------------------
//  TextOut segment: textout.c
//----------------------------------------------------------------------------

VOID	NEAR PASCAL chPosition(LPDV, LPSTR, short, LPFONTINFO, LPDRAWMODE,
			LPSHORT, LPSHORT, LPSHORT, short);
long	NEAR PASCAL bmTextOut(LPDV, short, short, LPRECT, LPSTR, short, LPFONTINFO,
			LPDRAWMODE, LPTEXTXFORM, LPSHORT, LPRECT, WORD);
short	NEAR PASCAL SendText(LPDV, short, short, LPSTR, short, LPSHORT, LPSHORT,
			short, LPTEXTXFORM, LPFONTINFO, LPDRAWMODE);
short	NEAR PASCAL GraphicsToText(LPRECT, LPDV);
VOID NEAR PASCAL DrawLines(LPDV, short, short, short, LPFONTINFO);
VOID NEAR PASCAL SimulateUnderline(LPDV, short, short, LPRECT, LPSTR, short, LPFONTINFO,
			LPDRAWMODE, LPTEXTXFORM, LPSHORT, LPRECT, WORD);


//----------------------------------------------------------------------------
// Tos.c
//----------------------------------------------------------------------------


typedef short (NEAR PASCAL *LPInsertTOS)(LPDV, short, short, LPSTR, short, LPSHORT, LPSHORT,
			short, LPTEXTXFORM, LPFONTINFO, LPDRAWMODE);
short	NEAR PASCAL InsertTOS(LPDV, short, short, LPSTR, short, LPSHORT, LPSHORT,
			short, LPTEXTXFORM, LPFONTINFO, LPDRAWMODE);
short	NEAR PASCAL IsJustified(LPSHORT, short);
BOOL	FAR  PASCAL HeapInit(LPHEAP, short);
short	FAR  PASCAL HeapAlloc(LPHEAP, short);
VOID	FAR  PASCAL HeapDestroy(LPHEAP);
VOID	FAR  PASCAL HeapFree(LPHEAP);
LPSTR	NEAR PASCAL HeapLock(LPHEAP, short);
VOID	NEAR PASCAL HeapUnlock(LPHEAP);
BOOL	FAR  PASCAL chLineOut(LPDV, short);
VOID	NEAR PASCAL SetStyle(LPDV, short, short);
VOID	NEAR PASCAL StrOut(LPDV, LPTOSCRIPT, short);
VOID	NEAR PASCAL TOSOut(LPDV, LPTOSCRIPT, short);
BOOL	FAR  PASCAL SelectTOSFont(LPDV, short, short);
LPSTR	NEAR PASCAL GetMem(LPDV, DWORD);
VOID	NEAR PASCAL FreeMem(LPDV);
BOOL	NEAR PASCAL OutputLookAhead(LPDV, short);


//----------------------------------------------------------------------------
// Fontutil.c
//----------------------------------------------------------------------------

short	FAR  PASCAL GetFntInfo(LPFONTINFO, WORD);
short	FAR  PASCAL SetFntInfo(LPFONTINFO, WORD, WORD);
BOOL	NEAR PASCAL udSelectFont(LPDV, LPFONTINFO);
VOID	NEAR PASCAL udUnSelectFont(LPDV, LPFONTINFO);
short	NEAR PASCAL DownLoadChars(LPDV, LPSTR, short, LPFONTINFO);
//VOID	  FAR  PASCAL Translate(LPDV, LPSTR, short);
VOID	NEAR PASCAL OutputChar(LPDV, LPSTR, short);
VOID	FAR  PASCAL FilterChar(LPSTR, short, LPFONTINFO);
BOOL	NEAR PASCAL DownloadSoftFont(LPDV, LPFONTMAP);
VOID	NEAR PASCAL SendFontData(LPDV, int);
BOOL	NEAR PASCAL IsCharDown(LPTTFONTINFO, WORD);
short	NEAR PASCAL SetCharDown(LPTTFONTINFO, WORD);
LPSFDL	FAR  PASCAL TTLockFont(LPDV, LPFONTINFO);
VOID	FAR  PASCAL TTUnlockFont(LPSFDL);
VOID	FAR  PASCAL DL_EraseDLFontList(LPDLCTL);
ATOM	NEAR PASCAL GetTTAtom(LPDV, LPFONTINFO);
BOOL	NEAR PASCAL TTBitmap(LPDV, LPFONTINFO);
short	NEAR PASCAL TTDownLoadID(LPDV, LPFONTINFO);

#if 0
HWND FAR PASCAL CreateStringList(HANDLE);
HANDLE FAR PASCAL AddString(HWND, LPSTR, WORD);
WORD FAR PASCAL FindStringData(HWND, LPSTR);
short NEAR PASCAL FindStringIndex(HWND, LPSTR);
BOOL FAR PASCAL DeleteString(HWND, LPSTR);
void FAR PASCAL DeleteStringList(HWND);
#endif

VOID  NEAR PASCAL RegisterFontUse(LPDV, short);
BOOL  NEAR PASCAL DL_IsFontDown(LPDV, short);
LPSFDL NEAR PASCAL DL_AddFont(LPDV);
BOOL  NEAR PASCAL DL_DeleteFont(LPDV);
LPSFDL	NEAR PASCAL DL_GetSFDL(LPDV, ATOM);
BOOL  NEAR PASCAL DL_GetFontData(LPDV, WORD, LPSFDL);


//----------------------------------------------------------------------------
// DIBMAPS segment
//----------------------------------------------------------------------------
void	NEAR PASCAL BuildGrayMap(LPBITMAPINFOHEADER, LPBYTE);
int	NEAR PASCAL HalfToneToDevice( LPDV,
			    WORD, WORD, WORD, WORD, WORD, WORD, WORD, WORD,
			    LPSTR, LPBITMAPINFOHEADER, LPDRAWMODE, LPRECT);
int	NEAR PASCAL newDIBtoRGBbitmap( LPDV,
			    WORD, WORD, WORD, WORD, WORD, WORD, WORD, WORD,
			    LPSTR, LPBITMAPINFOHEADER, LPDRAWMODE, LPRECT, LPSTR, WORD);
#if 0
int	FAR PASCAL DIBToDevice(LPDV, WORD, WORD, WORD, WORD, LPRECT,
			    LPDRAWMODE, LPSTR, LPBITMAPINFOHEADER,
			    LPSTR);

short	FAR  PASCAL  DeviceBitmapBits(LPBITMAP, short, short, short, short,
			    short, short, short, short, short, short, LPSTR,
			    LPBITMAPINFOHEADER, LPDRAWMODE, LPSTR, short);

int	FAR PASCAL StretchDIB(LPDV, WORD, short, short, short, short, short, short,
			    short, short, LPSTR, LPBITMAPINFOHEADER, LPSTR,
			    DWORD, LPSTR, LPDRAWMODE, LPRECT);
#endif
//----------------------------------------------------------------------------
// Devmode segment
//----------------------------------------------------------------------------
// near calls
#ifdef PRINTER_MODELS
short NEAR PASCAL GetModelNameID(LPSTR, HANDLE, HANDLE, LPSTR, LPSTR);
#else
short NEAR PASCAL GetModelNameID(LPSTR, HANDLE, HANDLE, LPSTR);
#endif
VOID  NEAR PASCAL GetMaxPaperMargins(LPDH, LPDM, LPRECT);
VOID  NEAR PASCAL ModifyDeviceMode(LPDM, LPDM, HANDLE);
VOID  NEAR PASCAL UpdateProfile(LPSTR, LPDM, LPDM, LPSTR);
short NEAR PASCAL CheckLegalResValue(LPDH, LPMODELDATA, short, short);
short NEAR PASCAL GetOneProfileInRange(LPSTR, LPSTR, LPSTR, short, short, short);
short NEAR PASCAL GetOneProfileInResList(LPSTR, LPSTR, LPDH, LPDM, LPMODELDATA, short);
BOOL  NEAR PASCAL CheckLegalPrintQuality(LPDH, short, short, short);
BOOL  NEAR PASCAL IsCountryUSA();
BOOL  FAR  PASCAL IsValidUnidrvVersion(HANDLE, HANDLE);

// far calls
VOID FAR PASCAL GetMinPaperSize(LPDH, LPMODELDATA, LPPOINT, short);
VOID FAR PASCAL GetMaxPaperSize(LPDH, LPMODELDATA, LPPOINT, short);
int  FAR PASCAL GetDeviceMode(LPDM, LPSTR, LPSTR, LPSTR, HANDLE, short);
BOOL FAR PASCAL CheckLegalMargins(LPDH, LPDM, LPRECT, BOOL);
VOID FAR PASCAL UpdateOneProfile(short, LPSTR, LPSTR, LPSTR);

//-----------------------------------------------------------------------------
// dmdlg.c
//-----------------------------------------------------------------------------
BOOL FAR PASCAL DevModeDlgProc(HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL PaperSizeDlgProc(HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL AboutDlgProc(HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL UserMarginDlgProc(HWND, unsigned, WORD, LONG);
VOID FAR PASCAL GetHelpFileName(HANDLE, LPSTR, int);
BOOL FAR PASCAL PrntSelectDlgProc(HWND, unsigned, WORD, LONG);
VOID FAR PASCAL SetUpComboBox(HWND, short, LPDH, LPDM);
VOID FAR PASCAL SetUpNullComboBox(HWND, short);

VOID NEAR PASCAL LoadResourceStr(short, short, short, LPSTR, int);
VOID NEAR PASCAL WriteResolutionStr(LPSTR, LPSTR, short, short, WORD);
VOID NEAR PASCAL SetOrientation(HWND, short);
short NEAR PASCAL GetOneUserPaperSize(HWND, int, short, short, unsigned);
VOID NEAR PASCAL ShiftForwardByOne(LPSHORT, short);
BOOL NEAR PASCAL SetUpMemoryComboBox(HWND, LPDM, LPINT);
BOOL NEAR PASCAL GetMemDisplayStr(LPMEMMAP, int, LPSTR);

VOID  NEAR PASCAL HighlightCartSels(HWND, short, LPSHORT);
short NEAR PASCAL ShowExternalCarts(HWND, LPDM, short, short, LPSHORT, LPSHORT);

BOOL  FAR  PASCAL PageErrDlgProc(HWND, unsigned, WORD, LONG);
BOOL  NEAR PASCAL GetPageErrMsgId(WORD);

HANDLE	NEAR PASCAL GetWinCartHandle(VOID);
BOOL	NEAR PASCAL CheckPrintableRegion(HWND, LPDH, LPDM);

//
// control.c
//
VOID NEAR PASCAL GetPaperMetrics(LPDH, LPPAPERSIZE, LPPOINT, LPSTR);
BOOL NEAR PASCAL IsMemLow(LPDV);
BOOL NEAR PASCAL EnoughMemForOnePage(LPDV);
short NEAR PASCAL GetNumDevFontsUsed(LPDV);
BOOL NEAR PASCAL EnoughMemForNonTT(LPDV);
BOOL NEAR PASCAL EnoughMemForFullPageGrx(LPDV);
short NEAR PASCAL GetExtendedStuff(LPDV, short, LPEXTTEXTDATA, LPSTR);
short NEAR PASCAL ControlNextBand(LPDV, LPPOINT, LPRECT);
short NEAR PASCAL DrawPatternRect(LPDV, LPDRAWPATRECT);
VOID PASCAL SetPageErrs(LPDV);
VOID PASCAL LogPageErrs(LPDV);
VOID NEAR PASCAL ReportPageErrs(LPDV);

//
// AdvDMDlg.c
//
BOOL FAR  PASCAL AdvancedSetUpDlgProc(HWND, unsigned, WORD, LONG);
VOID NEAR PASCAL SetDuplexPrinting(HWND, short, short);
short NEAR PASCAL DisplayDitherBrush(HWND, LPRESOLUTION);
int  FAR PASCAL MessageFilter(int, WORD, MSG FAR *);


//-----------------------------------------------------------------------------
// SoftFont.c (SOFTFONT segment)
//-----------------------------------------------------------------------------
short	FAR  PASCAL GetNumCartFonts(LPDH, LPDM, LPSTR);
short	FAR  PASCAL BuildCartFontFM(LPDV, LPDH, LPDM, LPSTR, short, short,
				    LPFONTMAP);
short	FAR  PASCAL BuildSoftFontFM(LPDV, LPDM, LPSTR, short, short, LPFONTMAP);
short	FAR  PASCAL ConvertToGPCFontMetrics(int, LPDV, short, short, short,
					   LPFONTMAP, LPSTR, WORD);

//-----------------------------------------------------------------------------
// SFUtils.c (SOFTFONT segment)
//-----------------------------------------------------------------------------
HANDLE FAR PASCAL InitWinSF(LPSTR);
int    FAR PASCAL NextWinSF(HANDLE, LPSTR, WORD);
int    FAR PASCAL NextWinCart(HANDLE, LPSTR, WORD);
int    FAR PASCAL EndWinSF(HANDLE);

//-------------------------------------------------------------------------------
// FontMap.c (segment: ENABLE)
//------------------------------------------------------------------------------
HANDLE	FAR  PASCAL BuildFontMapTable(LPDV, HANDLE, LPDH, LPDM, short, short, BOOL);
//short   NEAR PASCAL CountFonts(LPSHORT);
short	NEAR PASCAL MergeFonts(LPSHORT, LPSHORT, LPSHORT);
short	NEAR PASCAL GetResFontIDs(LPDV, LPDH, LPDM, LPSHORT);
short	FAR  PASCAL MakeAppName(LPSTR, LPSTR, short);
short	NEAR PASCAL BuildResFontFM(LPDV, HANDLE, short, LPSHORT, short, short,
				   LPFONTMAP);
VOID	FAR  PASCAL FontInfoToFontMap(LPDV, LPFONTINFO, LPFONTMAP, short,short);
BOOL	FAR  PASCAL FontMapToFontInfo(LPDV, LPFONTMAP, LPFONTINFO);
OCD	NEAR PASCAL CopyFont(LPDV, LPFONTINFO, short);

//-------------------------------------------------------------------------------
// FontSum.c (segment: ENABLE)
//------------------------------------------------------------------------------
short FAR PASCAL GetShortModuleName(HANDLE, LPSTR, short);
VOID FAR PASCAL MakeFontSumName(HANDLE, LPDM, LPSTR, short, BOOL);
int  NEAR PASCAL CheckValidFontSum(LPSTR, LPDM, short, short, WORD, ATOM,
				   LPSHORT, LPSHORT);
BOOL NEAR PASCAL FontSumToFontMap(int, LPFONTMAP, LPDV, BOOL);
BOOL NEAR PASCAL SaveFontSum(LPSTR, LPDM, LPFONTMAP, LPDV, short, short,
			     WORD, ATOM);
VOID FAR  PASCAL DeleteFontSum(LPSTR);
BOOL NEAR PASCAL FontSumStrToAtom(LPSTR, LPSTR);
WORD NEAR PASCAL FontSumAtomToStr(int, WORD, LPSTR, LPAOPAIR);

//------------------------------------------------------------------------------
// enumobj.c
//------------------------------------------------------------------------------

short NEAR PASCAL FontMapToLogFont(LPFONTMAP, FARPROC, LONG);
BOOL  NEAR PASCAL BuildFontFaceList(LPDV);

//----------------------------------------------------------------------------
// devcaps.c
//-----------------------------------------------------------------------------
VOID FAR  PASCAL GetBinNames(HANDLE, HANDLE, short, LPDH, LPSHORT, LPSTR);
VOID NEAR PASCAL GetPaperNames(HANDLE, HANDLE, LPPAPERSIZE, LPSTR);


//---------------------------------------------------------------------------
// djfont.c
//-----------------------------------------------------------------------------
short  FAR PASCAL  DJ_PermutateResFont(LPDV, LPFONTMAP);
short  FAR PASCAL  DJ_PermutateSoftFont(LPDV, LPFONTMAP, LPSTR);
BOOL   NEAR PASCAL DJ_DuplicateFont(LPDV, LPFONTMAP, LPFONTMAP, LPSTR, LPSTR,
				    LPSTR, int, WORD);
VOID   NEAR PASCAL DJ_AdjustFontInfo(LPFONTINFO, LPFONTMAP);
WORD   NEAR PASCAL DJ_GetPermInfo(int, LPSTR);
BYTE   NEAR PASCAL ReadNum(int, LPINT);
short  NEAR PASCAL ConvertFontSizeToStr(short, LPSTR);

//------------------------------------------------------------------------------
// sort.c
//------------------------------------------------------------------------------
HANDLE FAR PASCAL CreatePQ(short);
short  FAR PASCAL MinPQ(HANDLE);
short  FAR PASCAL ExtractPQ(HANDLE);
HANDLE FAR PASCAL SizePQ(HANDLE, short);
void   FAR PASCAL DeletePQ(HANDLE);
short  FAR PASCAL InsertPQ(HANDLE, short, short);

short  NEAR PASCAL  GetMin(HANDLE, short);

//------------------------------------------------------------------------------
// message.c
//------------------------------------------------------------------------------
VOID FAR PASCAL WriteMsgStr(LPSTR, LPSTR, int);
int  FAR PASCAL PrintMsg(ATOM, HANDLE, WORD, HWND, WORD);
int  FAR PASCAL PrintMsgParam(HANDLE, WORD, int, HWND, WORD);
VOID FAR PASCAL _DBMSG(LPSTR);
VOID FAR PASCAL _DBMSG_P(LPSTR, int);
//int  FAR PASCAL WarningMsg(HANDLE, WORD, WORD);
//int  FAR PASCAL WarningMsgParam(HANDLE, WORD, int, WORD);
//VOID FAR PASCAL WriteMessageStr(LPSTR, LPSTR, LPSTR);

BOOL FAR PASCAL IsVer31(VOID);
