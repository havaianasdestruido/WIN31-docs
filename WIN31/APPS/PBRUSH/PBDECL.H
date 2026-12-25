/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/* FILE: abortdlg.c */
BOOL PUBLIC AbortDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam);

/* FILE: abortprt.c */
BOOL PUBLIC AbortPrt(HDC printDC, short code);

/* FILE: airbrudp.c */
void AirBruDP(HWND hWnd, WORD code, WORD wParam, POINT newPt);

/* FILE: allocimg.c */
BOOL AllocTemp(int wid, int hgt, int planes, int pixelBits);

/* FILE: brushdlg.c */
BOOL FAR PASCAL BrushDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam);

/* FILE: brushdp.c */
void BrushDP(HWND hWnd, WORD code, WORD wParam, POINT thePt);

/* FILE: calcview.c */
void CalcView(void);

/* FILE: calcwnds.c */
void CalcWnds(int disptools, int displine, int dispcolor, int disppaint);
int recalc(REGISTER int source, REGISTER int multip);

/* FILE: cleardlg.c */
BOOL FAR PASCAL ClearDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam);

/* FILE: coleradp.c */
void ColEraDP(HWND hWnd, WORD code, WORD wParam, POINT newPt);

/* FILE: colordlg.c */
BOOL FAR PASCAL ColorDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam);

/* FILE: colorwp.c */
void DrawMonoRect(HDC hDC, int left, int top, int right, int bottom);
long FAR PASCAL ColorWP(HWND hWnd, WORD message, WORD wParam, DWORD lParam);
void PUBLIC PickupColor(void);

/* FILE: curvedp.c */
void CurveDP(HWND hWnd, WORD message, WORD wParam, POINT newPt);

/* FILE: dotparal.c */
void DotParal(HDC dc, PARAL *p);

/* FILE: dotpoly.c */
void DotPoly(HDC dc, POINT *polyPts, int numPts);

/* FILE: dotrect.c */
void DotRect(HDC dc, int x1, int y1, int x2, int y2);

/* FILE: eraserdp.c */
void EraserDP(HWND hWnd, WORD code, WORD wParam, POINT newPt);

/* FILE: filedlg.c */
WORD GetFileType(LPSTR lpFilename);
void ReplaceExtension(LPSTR lpFilename, WORD wFileType);
void SetControls(HWND hDlg, WORD wEnable);
void Collapse(HWND hDlg);
void Foldout(HWND hDlg);
BOOL FAR PASCAL FileDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam);

/* FILE: fixedpt.c */
LONG NumToPels(LONG lNum, BOOL bHoriz, BOOL bInches);
LONG PelsToNum(LONG lNum, BOOL bHoriz, BOOL bInches);
BOOL StrToNum(LPSTR num, LONG FAR *lpNum);
BOOL GetDlgItemNum(HWND hDlg, int nItemID, LONG FAR * lpNum);
BOOL NumToStr(LPSTR num, LONG lNum, BOOL bDecimal);
BOOL SetDlgItemNum(HWND hDlg, int nItemID, LONG lNum, BOOL bDecimal);

/* FILE: flippoly.c */
void FlipPoly(POINT *polyPts, int numPts, int dir, RECT *r);
void OffsetPoly(POINT *polyPts, int numPts, int xOffset, int yOffset);

/* FILE: freeimg.c */
void FreeTemp(void);

/* FILE: freepick.c */
void FreePick(void);

/* FILE: fullwp.c */
long FAR PASCAL FullWP(HWND hWnd, WORD message, WORD wParam, DWORD lParam);

/* FILE: getaspct.c */
void GetAspct(int size, int *h, int *v);

/* FILE: getinfo.c */
BOOL GetInfo(HWND hWnd);
BOOL GetFileInfo(HWND hWnd, NPSTR npszFileName);
BOOL GetBitmapFileInfo(HWND hWnd, NPSTR npszFileName);
BOOL GetBitmap1FileInfo(HWND hWnd, PSTR npszFileName);
BOOL GetBitmapInfo(HWND hWnd);

/* FILE: getprtdc.c */
HDC GetPrtDC(void);
HDC GetDisplayDC(HWND hWnd);

/* FILE: gettanpt.c */
void GetTanPt(int wid, int hgt, int delX, int delY, RECT *tan);

/* FILE: hidecsr.c */
void HideCsr(HDC dc, HWND hWnd, int csr);

/* FILE: infodlg.c */
BOOL FAR PASCAL InfoDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam);

/* FILE: initglob.c */
void SetupFileVars(
    LPSTR szPath);
LPSTR lstrtok(LPSTR lpStr, LPSTR lpDelim);
BOOL WndInitGlob(HANDLE hInst, LPSTR lpCmdLine, int cmdShow);

/* FILE: lcundodp.c */
void LcUndoDP(HWND hWnd, WORD code, WORD wParam, POINT thePt);

/* FILE: linedp.c */
void LineDP(HWND hWnd, WORD message, WORD wParam, POINT newPt);

/* FILE: loadbit.c */
BOOL LoadBitmapFile(HWND hWnd, LPSTR lpFilename, LPBITMAPINFO lpInfoHeader);

/* FILE: loadcolr.c */
BOOL LoadColr(HWND hWnd, char *fileName);

/* FILE: loadimg.c */
BOOL BuildPalette(int fh, LPBITMAPINFO lpDIBinfo, DHDR hdr, int nPlanes);
void PlanarToChunky(LPSTR lpDIBits, LPSTR lpRedBuf, LPSTR lpGreenBuf, LPSTR lpBlueBuf, LPSTR lpIntBuf, int bpline);
void Decode2Buf(unsigned char *where, LPSTR src, int many);
BOOL LoadMSP2Img(HWND hWnd);
BOOL LoadMSPImg(HWND hWnd);
BOOL LoadImg(HWND hWnd, LPSTR lpFilename);
BOOL GetMSPInfo(HWND hWnd);

/* FILE: menucmd.c */
void PUBLIC EnablePaintMenuItems(HMENU hMenu, BOOL bEnable);
void PUBLIC Help(HWND hWnd, WORD wCommand, LONG lParam);
BOOL FAR PASCAL NullWP(HWND hWnd, WORD message, WORD wParam, DWORD lParam);
void PUBLIC MenuCmd(HWND hWnd, int item);
void PUBLIC Terminatewnd(void);
int PUBLIC GetImageFileType(int Pixels);
BOOL SaveFileNameOK(char szPath[], char szFile[]);
BOOL FAR PASCAL ObjectUpdateDlgProc(HWND hDlg, WORD message, WORD wParam, DWORD lParam);

/* FILE: message.c */
WORD SimpleMessage(WORD StringId, LPSTR lpText, WORD style);
void PbrushOkError(WORD StringId, WORD style);
#ifdef BLOCKONMSG
void EnterMsgMode(void);
#endif

/* FILE: metafile.c */
BOOL GetMFDimensions(HANDLE hMF, HDC hDC, int *pWidth, int *pHeight);
BOOL PlayMetafileIntoDC(HANDLE hMF, RECT *pRect, HDC hDC);

/* FILE: mousedlg.c */
BOOL FAR PASCAL MouseDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam);

/* FILE: newpick.c */
AlocPick(HDC hDC);
void EnablePickMenu(BOOL bEnable);
void BuildMask(int mode);
int FAR PASCAL DrawDotRect(HDC dstDC, LPRECT lprBounds, WORD wParam);
int FAR PASCAL DrawShrGroRect(HDC dstDC, LPRECT lprBounds, WORD wParam);
int FAR PASCAL DrawDotPoly(HDC dstDC, LPRECT lprBounds, WORD wParam);
int FAR PASCAL DragProc(HDC dstDC, LPRECT lprBounds, WORD wParam);
void EnableOutline(BOOL bEnable);
BOOL IsInSelection(POINT pt);
void FillBkgd(HDC hDC, int x, int y, int dx, int dy);
void ClearPickArea(void);
int PickDP(HWND hWnd, WORD code, WORD wParam, POINT newPt);

/* FILE: offspoly.c */
void OffsPoly(POINT *polyPts, int numPts, int x, int y);

/* FILE: ovaldp.c */
int FAR PASCAL DrawOval(HDC dstDC, LPRECT lprBounds, WORD wParam);
void OvalDP(HWND hWnd, WORD message, WORD wParam, POINT newPt);

/* FILE: packbuff.c */
BOOL PackBuff(BYTE *buff, int row, int byteWid, int fh);

/* FILE: paintwp.c */
void SetNewproc(int (*newproc)());
long FAR PASCAL PaintWP(HWND hWnd, WORD message, WORD wParam, DWORD lParam);

/* FILE: parentwp.c */
long FAR PASCAL ParentWP(HWND hWnd, WORD message, WORD wParam, LONG lParam);
BOOL FAR SaveAsNeeded(void);

/* FILE: polydp.c */
int FAR PASCAL DrawPoly(HDC dstDC, LPRECT lprBounds, WORD wParam);
void PolyDP(HWND hWnd, WORD message, WORD wParam, POINT newPt);

/* FILE: polyrect.c */
void PolyRect(LPPOINT polyPts, int numPts, LPRECT dstRect);

/* FILE: polyto.c */
void PolyTo(HDC dc, POINT fromPt, POINT toPt, int wid, int hgt);

/* FILE: printdlg.c */
LPSTR lstrstr(LPSTR lpStr1, LPSTR lpStr2);
BOOL GetPrintParms(HDC printDC);
void PUBLIC ComputePrintRect(NPRECT lpImageRect, NPRECT lpPrintRect, NPRECT lpHeaderRect, NPRECT lpFooterRect);
#ifndef PRINTERDLG
BOOL FAR PASCAL PrintFileDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam);
#endif
BOOL FAR PASCAL PrinterSetDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam);
BOOL FAR PASCAL PageSetDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam);

/* FILE: printdp.c */
int FAR PASCAL DrawPrint(HDC dstDC, LPRECT lprBounds, WORD wParam);
void PrintDP(HWND hWnd, WORD code, WORD wParam, POINT thePt);

/* FILE: printimg.c */
void PrintImg(NPRECT imageRect, BOOL draft, int copies);
LPSTR PFileInPath(LPSTR sz);

/* FILE: ptools.c */
HBITMAP PUBLIC CropBitmap(HBITMAP hbm, PRECT prc, BOOL fScale);
HBITMAP PUBLIC CopyBitmap(HBITMAP hbm);
HPALETTE PUBLIC CopyPalette(HPALETTE hPal);
BOOL PUBLIC DumpBitmapToClipboard(HDC hDC, WORD cmd, RECT Rect);
HBITMAP PUBLIC CreatePatternBM(HDC hDC, DWORD color);
void PUBLIC ConstrainRect(LPRECT lprBounds, LPRECT lprConst, WORD wParam);
void PUBLIC ConstrainBrush(LPRECT lprBounds, WORD wParam, int *dir);
int PUBLIC DoDialog(int id, HWND hwnd, FARPROC theProc);
void PUBLIC CenterWindow(HWND hWnd);
int PUBLIC changeDiskDir(char *newDir);
BOOL PUBLIC bFileExists(LPSTR lpFilename);
BOOL PUBLIC bValidFilename(LPSTR lpFilename);
void PUBLIC DlgCheckOkEnable(HWND hwnd, int idEdit, WORD message);
void PUBLIC MakeValidFilename(LPSTR s, LPSTR lpszDefExtension);
BOOL PUBLIC IsReadOnly(LPSTR lpFilename);
WORD PUBLIC PaletteSize(VOID FAR * pv);
HPALETTE PUBLIC CreateDibPalette(HANDLE hbi);
HPALETTE PUBLIC CreateBIPalette(LPBITMAPINFOHEADER lpbi);
WORD PUBLIC DibNumColors(VOID FAR * pv);
void PUBLIC TripleToQuad(LPBITMAPINFO lpDIBinfo, BOOL bSwap);
HPALETTE PUBLIC MakeImagePalette(HPALETTE hPal, HANDLE hDIBinfo, WORD FAR *wUsage);
void PUBLIC NormalizeRect(LPRECT lpRect);
BOOL PUBLIC MaskBlt(HDC hDCD, int x, int y, int dx, int dy, HDC hDCS, HDC hDCSMask, int x0, int y0);
BOOL PUBLIC MaskStretchBlt(HDC hDCD, int x, int y, int dx, int dy, HDC hDCS, HDC hDCSMask, int x0, int y0, int dx0, int dy0);
void PUBLIC EnableMenuItems(HMENU hMenu, int MenuItems[], WORD wFlags);

/* FILE: qutil.asm */
int RepeatMove(LPSTR, LPSTR, WORD);
int RepeatFill(LPSTR, BYTE, WORD);
int SetCurrentDrive(int);
int getcwd(LPSTR, int);
int chdir(LPSTR);
int DeleteFile(LPSTR);
int GetTime(TIME *);
int GetDate(DATE *);

/* Common printer setup dialog vars */
PRINTDLG PD;

BOOL bFileLoaded;

/* FILE: rectdp.c */
int FAR PASCAL DrawRect(HDC dstDC, LPRECT lprBounds, WORD wParam);
void RectDP(HWND hWnd, WORD message, WORD wParam, POINT newPt);

/* FILE: rndrctdp.c */
int FAR PASCAL DrawRndRct(HDC dstDC, LPRECT lprBounds, WORD wParam);
void RndRctDP(HWND hWnd, WORD message, WORD wParam, POINT newPt);

/* FILE: rollerdp.c */
void RollerDP(HWND hWnd, WORD code, WORD mouseKeys, POINT newPt);

/* FILE: savebit.c */
BOOL SaveBitmapFile(HWND hWnd, int xoff, int yoff, int width, int height, HDC srcDC);

/* FILE: saveclip.c */
BOOL SaveClip(HDC srcDC, HBITMAP srcBM, int wid, int hgt);
BOOL SavePcxClip(HDC srcDC, BITMAP *srcBM, int wid, int hgt, int bmformat);

/* FILE: savecolr.c */
BOOL SaveColr(HWND hWnd, char *fileName);

/* FILE: saveimg.c */
BOOL SaveImg(HWND hWnd, int xoff, int yoff, int width, int height, 
             int bytewid, HDC srcDC);

/* FILE: scrolimg.c */
void ScrolImg(HWND hWnd, WORD message, WORD wParam, DWORD lParam);

/* FILE: scrolmag.c */
void ScrolMag(HWND hWnd, WORD message, WORD wParam, DWORD lParam);

/* FILE: setcurs.c */
int SetCursorOn(void);
BOOL SetCursorOff(void);
LPSTR szPbCursor(int curnum);
HCURSOR PbCreateCursor(int wtool, int wbrush);
void PbSetCursor(LPSTR curwho);

/* FILE: settitle.c */
void SetTitle(char *pstr);

/* FILE: shapelib.c */
BOOL IsBMDiscarded(HBITMAP hBM);
HDC LockDiscardableBM(LPDBM lpDBM, int width, int height);
BOOL UnlockDiscardableBM(LPDBM lpDBM);
void InitDiscardableBM(LPDBM lpDBM, BOOL bColor);
void DeleteDiscardableBM(LPDBM lpDBM);
void InitShapeLibrary(void);
void TerminateShapeLibrary(void);
void PBRectangle(HDC hDC, int left, int top, int right, int bottom);
void PBRoundRect(HDC hDC, int left, int top, int right, int bottom, int ovalWidth, int ovalHeight);
void PBEllipse(HDC hDC, int left, int top, int right, int bottom);
void PBMoveTo(HDC hDC, int x, int y);
void PBLineTo(HDC hDC, int x, int y);
void PBPolygon(HDC hDC, LPPOINT lpPoly, int nCount);
void PBPolyline(HDC hDC, LPPOINT lpPoly, int nCount);
void PBExtFloodFill(HDC hDC, int x, int y, DWORD rgbColor, WORD wFillStyle);
DWORD PBGetNearestColor(HDC hDC, DWORD rgbColor);

/* FILE: shrgrodp.c */
void ShrGroDP(HWND hWnd, WORD code, WORD wParam, POINT newPt);

/* FILE: sizewp.c */
long FAR PASCAL SizeWP(HWND hWnd, WORD message, WORD wParam, DWORD lParam);

/* FILE: textdp.c */
void Text2DP(HWND hWnd, WORD code, WORD wParam, POINT newPt);
int PasteTextFromClipbrd(void);

/* FILE: tiltblt.c */
void FAR PASCAL TiltBlt(short x, short y, LPHANDLE dc);

/* FILE: tiltdp.c */
int FAR PASCAL DrawDotParal(HDC dstDC, LPRECT lprBounds, WORD wParam);
void TiltDP(HWND hWnd, WORD code, WORD wParam, POINT newPt);

/* FILE: toolwp.c */
void InvertButton(HDC hdc, int tool);
void xToolPaint(LPPAINTSTRUCT ps);
long FAR PASCAL ToolWP(HWND hWnd, WORD message, WORD wParam, LONG lParam);

/* FILE: trcktool.c */
BOOL TrackTool(HWND hWnd, FARPROC lpfnDrawTool, LPRECT lprReturn, WORD *wParam, HDC paintDC);

/* FILE: unpkbuff.c */
BOOL InitFileBuffer(void);
void DeleteFileBuffer(void);
BYTE bgetc(int fh);
BOOL UnpkBuff(char *buff, int row, DHDR hdr, int nPlanes, int fh);

/* FILE: updatimg.c */
void UpdatImg(void);
void UndoImg(void);
void UpdFlag(int how);

/* FILE: validhdr.c */
BOOL ValidHdr(HWND hWnd, DHDR *hdr, LPSTR name);

/* FILE: vtools.c */
void UnionWithRect(LPRECT lprDst, LPRECT lprSrc);
void UnionWithPt(LPRECT lprDst, POINT thePt);
DWORD TotalMemoryAvailable(void);
WORD AllocImg(int wid, int hgt, int planes, int pixelBits, BOOL erase);
void FreeImg(void);
int ClearImg(void);
void CopyToWork(int left, int top, int width, int height);
void CopyFromWork(int left, int top, int width, int height);
void PasteDownRect(int left, int top, int width, int height);
void WorkImageExchange(void);
void UndoRect(int left, int top, int width, int height);
void SuspendCopy(void);
void ResumeCopy(void);

/* FILE: winmain.c */
char *GetTableString(int stringid);
char far *GetFarString(int stringid);
BOOL BetaChecks(int hPrevInstance);
int PASCAL WinMain(HANDLE hInstance, HANDLE hPrevInstance, LPSTR lpCmdLine, int cmdShow);

/* FILE: wndinit.c */
BOOL WndInit(HANDLE hInstance);

/* FILE: xorcsr.c */
void XorCsr(HDC dc, POINT pt, int type);
int SizeCsr(int wtool, int wbrush);
int DrawpbCsr(HDC dc, POINT pt, int wtool, int wbrush);

/* FILE: zoomindp.c */
void ZoomInDP(HWND hWnd, WORD code, WORD mouseKeys, POINT newPt);
int FAR PASCAL DrawZoomedIn(HDC dstDC, LPRECT lprBounds, WORD wParam);
int FAR PASCAL DrawZoomedInC(HDC dstDC, LPRECT lprBounds, WORD wParam);
void ZoomedInDP(HWND hWnd, WORD code, WORD wParam, POINT thePt);

/* FILE: zoominwp.c */
long ZoomInWP(HWND hWnd, WORD message, WORD wParam, DWORD lParam);

/* FILE: zoomotwp.c */
BOOL MyPtInRect(LPRECT lprect, POINT pt);
void ClipPointToRect(LPPOINT lppt, LPRECT lprect);
void ComputeZoomRect(LPRECT lprWind, LPRECT lprZoom);
long FAR PASCAL ZoomOtWP(HWND hWnd, WORD message, WORD wParam, LONG lParam);

/* FILE: newdlg.c */
BOOL PUBLIC InitNewDialogs(HANDLE hInst);
BOOL PUBLIC DoFileDialog(int id, HWND hwnd);    /* Wrap for New dialogs */
BOOL FAR PASCAL FileDialog(HWND, WORD, WORD, DWORD);

#ifdef DEBUG
void FAR PASCAL OutputDebugString(LPSTR);

#define  WinAssert(exp)                               \
         {                                            \
            if (!(exp))                               \
            {                                         \
               char szBuffer[40];                     \
               sprintf(szBuffer, "%s(%d)", \
                       __FILE__, __LINE__);           \
               MessageBox(NULL, szBuffer,             \
                          "Assertion Error",          \
                          MB_OK | MB_ICONHAND);       \
            }                                         \
         }
#endif

void FAR InitDecimal(LPSTR szkey);
void FAR ChangeCutCopy(HMENU hMenu, WORD wEnable);

void FAR PASCAL FreePrintHandles(void);

BOOL FAR PASCAL  GetDefaultPort(void);

