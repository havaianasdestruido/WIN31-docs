---
title: "A to Z function index · WIN31-docs"
description: "A to Z index of every documented function in WIN31-docs, grouped by initial letter, with signatures and source-file links for each function page."
keywords: ["index", "WIN31-docs", "functions"]
slug: "/a-z-index"
sidebar_label: "A–Z index"
---

# A to Z function index

## A

- [AddDefExt](/functions/calendar/adddefext) — `VOID PASCAL AddDefExt (sz) LPSTR sz;`
- [AddMinsToFt](/functions/calendar/addminstoft) — `VOID FAR PASCAL AddMinsToFt (pft, cMin) FT *pft; WORD cMin; /* Not to exceed the minutes in one day (1440). */`
- [AdjustDayScrollPos](/functions/calendar/adjustdayscrollpos) — `VOID PASCAL AdjustDayScrollPos (ctm) int ctm; /* Positive to increase thumb position (towards bottom of window), negative to decrease thumb (towards top of window). */`
- [AdjustDayScrollRange](/functions/calendar/adjustdayscrollrange) — `VOID PASCAL AdjustDayScrollRange (ctm) int ctm; /* Can be negative or positive. */`
- [AdjustOtqr](/functions/calendar/adjustotqr) — `VOID PASCAL AdjustOtqr (ln, cb) int ln; /* otqr starting with vtld [ln + 1] are adjusted. */ int cb; /* The amount to adjust the otqr by (can be negative). */`
- [AlarmCheck](/functions/calendar/alarmcheck) — `VOID FAR PASCAL AlarmCheck ()`
- [AlarmToggle](/functions/calendar/alarmtoggle) — `VOID PASCAL AlarmToggle ()`
- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [AllocDr](/functions/calendar/allocdr) — `BOOL PASCAL AllocDr ()`
- [atopix](/functions/calendar/atopix) — `int atopix(char *ptr, int pix_per_in)`

## B

- [BeginPrint](/functions/calendar/beginprint) — `int PASCAL BeginPrint ()`
- [BltByte](/functions/calendar/bltbyte) — `BYTE * PASCAL BltByte (pbSrc, pbDst, cb) BYTE *pbSrc; BYTE *pbDst; WORD cb;`
- [BoxPaint](/functions/calc/boxpaint) — `void NEAR BoxPaint (HWND)`
- [BuildMonthGrid](/functions/calendar/buildmonthgrid) — `VOID PASCAL BuildMonthGrid ()`
- [ByteTo2Digs](/functions/calendar/byteto2digs) — `VOID PASCAL ByteTo2Digs (b, pch) BYTE b; /* The byte to convert from binary to ASCII. */ char *pch; /* Pointer to output buffer (must be at least 2 chars long. */`

## C

- [CalCommand](/functions/calendar/calcommand) — `VOID PASCAL CalCommand (hwnd, idcm, lParam) HWND hwnd; int idcm; LONG lParam;`
- [CalcWndProc](/functions/calc/calcwndproc) — `long FAR PASCAL CalcWndProc (hWnd, iMessage, wParam, lParam) HWND hWnd; unsigned iMessage; WORD wParam; LONG lParam;`
- [CalGetDC](/functions/calendar/calgetdc) — `HDC PASCAL far CalGetDC (hwnd) HWND hwnd;`
- [CalInit](/functions/calendar/calinit) — `BOOL PASCAL far CalInit (hInstance, hPrevInstance, lpszCmdLine, cmdShow) HANDLE hInstance; HANDLE hPrevInstance; LPSTR lpszCmdLine; int cmdShow;`
- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) — `BOOL PASCAL CallSaveAsDialog ()`
- [CalPaint](/functions/calendar/calpaint) — `VOID PASCAL CalPaint (hwnd, hDC, fErase) HWND hwnd; HDC hDC; BOOL fErase;`
- [CalPrintAlert](/functions/calendar/calprintalert) — `VOID PASCAL CalPrintAlert(iErr) int iErr;`
- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [CalTerminate](/functions/calendar/calterminate) — `BOOL PASCAL CalTerminate(iLevel) int iLevel;`
- [CalTimer](/functions/calendar/caltimer) — `VOID FAR PASCAL CalTimer (fAdjust) BOOL fAdjust;`
- [CalWinIniChange](/functions/calendar/calwininichange) — `VOID PASCAL CalWinIniChange()`
- [CalWndProc](/functions/calendar/calwndproc) — `long FAR PASCAL CalWndProc (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;`
- [CDaysMonth](/functions/calendar/cdaysmonth) — `int PASCAL CDaysMonth (pd3) D3 *pd3;`
- [cDlgAddCorrectExtension](/functions/calendar/cdlgaddcorrectextension) — `void cDlgAddCorrectExtension(char *szEdit, WORD fSearching)`
- [cDlgCheckFilename](/functions/calendar/cdlgcheckfilename) — `BOOL PASCAL cDlgCheckFilename(pch) register char *pch;`
- [cDlgCheckOkEnable](/functions/calendar/cdlgcheckokenable) — `void PASCAL cDlgCheckOkEnable(hwnd, idEdit, message) HWND hwnd; int idEdit; unsigned message;`
- [cDlgfnOpen](/functions/calendar/cdlgfnopen) — `int far PASCAL cDlgfnOpen(hwnd, msg, wParam, lParam) HWND hwnd; unsigned msg; WORD wParam; LONG lParam;`
- [cDlgOpen](/functions/calendar/cdlgopen) — `int PASCAL cDlgOpen(hInstance, hwndParent, idDlgIn, idEditIn, idListboxIn, idPathIn, szExtIn, cbFileNameMaxIn, szFileNameIn, rgbOpenIn, pfp) HANDLE hInstance; HWND hwndParent; int idDlgIn, idEditIn, idListboxIn, idPathIn; char *szExtIn; int cbFileNameMaxIn; char *szFileNameIn; OFSTRUCT * rgbOpenIn; int *pfp;`
- [cFSearchSpec](/functions/calendar/cfsearchspec) — `BOOL PASCAL cFSearchSpec(sz) register char *sz;`
- [ChangeToPM](/functions/calendar/changetopm) — `int PASCAL ChangeToPM ( TM *)`
- [CheckButtonEnable](/functions/calendar/checkbuttonenable) — `VOID PASCAL CheckButtonEnable (hwnd, idButton, message) HWND hwnd; int idButton; unsigned message;`
- [CheckMarginNums](/functions/calendar/checkmarginnums) — `int CheckMarginNums(HWND hWnd)`
- [ChUpperCase](/functions/calendar/chuppercase) — `char PASCAL ChUpperCase (ch) char ch;`
- [cIsChLegal](/functions/calendar/cischlegal) — `BOOL PASCAL cIsChLegal(ch) int ch;`
- [CleanSlate](/functions/calendar/cleanslate) — `VOID PASCAL CleanSlate (fShowDate) BOOL fShowDate;`
- [CmdMark](/functions/calendar/cmdmark) — `VOID PASCAL CmdMark ()`
- [ColorInit](/functions/calc/colorinit) — `void NEAR ColorInit (DWORD)`
- [CompareFt](/functions/calendar/compareft) — `int FAR PASCAL CompareFt (pft1, pft2) FT *pft1; FT *pft2;`
- [Config](/functions/calc/config) — `PASCAL Config (HWND, unsigned, WORD, LONG)`
- [ConvertUpperSz](/functions/calendar/convertuppersz) — `VOID PASCAL ConvertUpperSz (char *)`
- [CopySz](/functions/calendar/copysz) — `char * PASCAL CopySz (szDst, szSrc) char *szDst; char *szSrc;`
- [CreateBrushes](/functions/calendar/createbrushes) — `BOOL PASCAL CreateBrushes ()`
- [CreateChangeFile](/functions/calendar/createchangefile) — `VOID PASCAL CreateChangeFile ()`

## D

- [DateTimeAlert](/functions/calendar/datetimealert) — `VOID PASCAL DateTimeAlert(fDate, iErr) BOOL fDate; int iErr;`
- [DayMode](/functions/calendar/daymode) — `VOID PASCAL DayMode (pd3) D3 *pd3;`
- [DayPaint](/functions/calendar/daypaint) — `VOID PASCAL DayPaint (hDC) HDC hDC;`
- [DeleteBitmaps](/functions/calendar/deletebitmaps) — `VOID PASCAL DeleteBitmaps()`
- [DeleteChangeFile](/functions/calendar/deletechangefile) — `VOID PASCAL DeleteChangeFile ()`
- [DeleteEmptyDd](/functions/calendar/deleteemptydd) — `VOID PASCAL DeleteEmptyDd (itdd) int itdd;`
- [DeletePrintHandles](/functions/calendar/deleteprinthandles) — `void NEAR PASCAL DeletePrintHandles()`
- [DeleteQr](/functions/calendar/deleteqr) — `VOID PASCAL DeleteQr (otqr) WORD otqr;`
- [DeleteSpecial](/functions/calendar/deletespecial) — `VOID PASCAL DeleteSpecial ()`
- [DestroyAbortWnd](/functions/calendar/destroyabortwnd) — `DestroyAbortWnd()`
- [DestroyBrushes](/functions/calendar/destroybrushes) — `VOID PASCAL DestroyBrushes ()`
- [DispDate](/functions/calendar/dispdate) — `VOID PASCAL far DispDate (hDC, pd3) HDC hDC; D3 *pd3;`
- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)`
- [DisplayNum](/functions/calc/displaynum) — `void DisplayNum ()`
- [DispTime](/functions/calendar/disptime) — `VOID PASCAL far DispTime (hDC) HDC hDC;`
- [DlgCheckOkEnable](/functions/calendar/dlgcheckokenable) — `far DlgCheckOkEnable(HWND, int, unsigned)`
- [DlgInitSaveAs](/functions/calendar/dlginitsaveas) — `far DlgInitSaveAs(HWND, int, int, int, POFSTRUCT)`
- [doDrop](/functions/calendar/dodrop) — `void doDrop(WORD wParam, HWND hwnd)`
- [DoOperation](/functions/calc/dooperation) — `double NEAR DoOperation (short nOperation, double fpx)`
- [DrawAlarmBell](/functions/calendar/drawalarmbell) — `VOID PASCAL DrawAlarmBell (hDC, yco) HDC hDC; int yco;`
- [DrawArrow](/functions/calendar/drawarrow) — `VOID PASCAL DrawArrow (hbm, xco) HBITMAP hbm; int xco;`
- [DrawArrowBorder](/functions/calendar/drawarrowborder) — `VOID PASCAL DrawArrowBorder (xco) int xco;`
- [DrawFinButtons](/functions/calc/drawfinbuttons) — `void FAR PASCAL DrawFinButtons (HDC hDC)`
- [DrawMark](/functions/calendar/drawmark) — `VOID PASCAL DrawMark (hDC, xcoBox, ycoText, dx, MarkedBits) HDC hDC; int xcoBox; int ycoText; int dx; int MarkedBits;`
- [DrawTheStupidThing](/functions/calc/drawthestupidthing) — `void NEAR DrawTheStupidThing(void)`
- [DrUnlock](/functions/calendar/drunlock) — `VOID PASCAL DrUnlock (idr) int idr;`
- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [DtFromPd3](/functions/calendar/dtfrompd3) — `DT PASCAL far DtFromPd3 (pd3) D3 *pd3;`

## E

- [EcNotification](/functions/calendar/ecnotification) — `VOID PASCAL EcNotification (idec, en) WORD idec; /* ID of the edit control. */ WORD en; /* The notification code. */`
- [EnableToggles](/functions/calc/enabletoggles) — `void FAR PASCAL EnableToggles(BOOL bEnable)`
- [EndPrint](/functions/calendar/endprint) — `VOID PASCAL EndPrint ()`

## F

- [FAlarm](/functions/calendar/falarm) — `BOOL PASCAL FAlarm (ln) int ln;`
- [FCalKey](/functions/calendar/fcalkey) — `BOOL PASCAL FCalKey (hwnd, kc, lParam) HWND hwnd; WORD kc; /* The virtual key code. */ LONG lParam;`
- [FCalSize](/functions/calendar/fcalsize) — `BOOL PASCAL FCalSize (hwnd, x, y, code) HWND hwnd; int x, y, code;`
- [FCheckSave](/functions/calendar/fchecksave) — `BOOL PASCAL FCheckSave (fSysModal) BOOL fSysModal;`
- [FCloseFile](/functions/calendar/fclosefile) — `BOOL PASCAL FCloseFile (idFile) int idFile; /* The id of the file to be closed. */`
- [FCondClose](/functions/calendar/fcondclose) — `BOOL PASCAL FCondClose (fClose, idFile) BOOL fClose; /* FALSE means don't close the file, TRUE means do. */ int idFile; /* The id of the file to close. */`
- [FCopyToNewFile](/functions/calendar/fcopytonewfile) — `BOOL PASCAL FCopyToNewFile (idFileSource, pdr, pddFirst, pddMax) int idFileSource; /* The id of the source file. */ DR *pdr; /* Pointer to DR to use as a buffer. */ DD *pddFirst; /* Pointer to locked tdd. */ DD *pddMax; /* Pointer beyond locked tdd. */`
- [FCreateTempFile](/functions/calendar/fcreatetempfile) — `BOOL PASCAL FCreateTempFile (idFile, iDrive) int idFile; int iDrive; /* 0 means let GetTempFileName decide where to put the temp file. Otherwise, this is the drive letter, and it should also have the TF_FORCEDRIVE bit set to make sure that the temp file is created on the specified drive. */`
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) — `BOOL PASCAL FD3FromDateSz (sz, pd3) char *sz; /* INPUT - ASCII date string. */ D3 *pd3; /* OUTPUT - converted date. Unchanged if we return FALSE. */`
- [FDeleteFile](/functions/calendar/fdeletefile) — `BOOL PASCAL FDeleteFile (idFile) int idFile;`
- [FDigit](/functions/calendar/fdigit) — `BOOL PASCAL FDigit (char)`
- [FDoDialog](/functions/calendar/fdodialog) — `BOOL PASCAL FDoDialog (idd) int idd; /* Dialog id */`
- [FDosDelete](/functions/calendar/fdosdelete) — `FDosDelete cProc \<PUBLIC, FAR\> \<si, di\>`
- [FDosRename](/functions/calendar/fdosrename) — `FDosRename cProc \<PUBLIC, FAR\> \<si, di\>`
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) — `BOOL PASCAL FFetchTargetDate ()`
- [FFlushDr](/functions/calendar/fflushdr) — `BOOL PASCAL FFlushDr ()`
- [FFreeUpDr](/functions/calendar/ffreeupdr) — `BOOL PASCAL FFreeUpDr (pdr, pdl) DR *pdr; /* Pointer to the DR to be written out. */ DL *pdl; /* OUTPUT - DL indicating where the occupant was put. */`
- [FGetDateDr](/functions/calendar/fgetdatedr) — `BOOL PASCAL FGetDateDr (dtTarget) DT dtTarget;`
- [FGetNextLd](/functions/calendar/fgetnextld) — `BOOL PASCAL FGetNextLd (tm, pld) TM tm; LD *pld;`
- [FGetPrevLd](/functions/calendar/fgetprevld) — `BOOL PASCAL FGetPrevLd (tm, pld) TM tm; LD *pld;`
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) — `int PASCAL FGetTmFromTimeSz (sz, ptm) char *sz; /* INPUT - ASCII time string. */ TM *ptm; /* OUTPUT - converted time - unchanged if we return FALSE. */`
- [FGetWord](/functions/calendar/fgetword) — `BOOL PASCAL FGetWord (ppch, pw) char **ppch; WORD *pw;`
- [FGrowTdd](/functions/calendar/fgrowtdd) — `BOOL PASCAL FGrowTdd (itdd, cdd) int itdd; /* INPUT - Where the insertion occurs. */ int cdd; /* INPUT - How many DD to insert. */`
- [FHorizScrollMonth](/functions/calendar/fhorizscrollmonth) — `BOOL PASCAL FHorizScrollMonth (code, posNew) int code; WORD posNew;`
- [FileDragOpen](/functions/calendar/filedragopen) — `void FileDragOpen(LPSTR lpstrFile)`
- [FillBuf](/functions/calendar/fillbuf) — `BYTE * PASCAL FillBuf (pb, cb, b) BYTE *pb; int cb; BYTE b;`
- [FillTld](/functions/calendar/filltld) — `VOID PASCAL FillTld (tmFirst) TM tmFirst; /* The first appointment time to display. */`
- [FinFunctions](/functions/calc/finfunctions) — `void FAR PASCAL FinFunctions (WORD wParam)`
- [FInsertQr](/functions/calendar/finsertqr) — `BOOL PASCAL FInsertQr (otqr, pqr) WORD otqr; QR *pqr;`
- [FKeyFiltered](/functions/calendar/fkeyfiltered) — `BOOL FAR PASCAL FKeyFiltered (pmsg) MSG *pmsg;`
- [FlipThePuppy](/functions/calc/flipthepuppy) — `void NEAR FlipThePuppy(WORD nID)`
- [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) — `BOOL PASCAL FMapCoToIGrid (co, pco, cco, pico) int co; /* INPUT - the coordinate to map. */ int *pco; /* INPUT - Coordinates of the grid. */ int cco; /* INPUT - Count of coordinates in the grid. */ int *pico; /* OUTPUT - the index of the grid coordinate. */`
- [FMonthNext](/functions/calendar/fmonthnext) — `BOOL PASCAL FMonthNext ()`
- [FMonthPrev](/functions/calendar/fmonthprev) — `BOOL PASCAL FMonthPrev ()`
- [FnAckAlarms](/functions/calendar/fnackalarms) — `BOOL FAR PASCAL FnAckAlarms (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;`
- [FnControls](/functions/calendar/fncontrols) — `BOOL FAR PASCAL FnControls (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;`
- [FnDate](/functions/calendar/fndate) — `BOOL FAR PASCAL FnDate (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;`
- [FnDaySettings](/functions/calendar/fndaysettings) — `BOOL FAR PASCAL FnDaySettings (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;`
- [FnDlgAbortPrint](/functions/calendar/fndlgabortprint) — `int FAR PASCAL FnDlgAbortPrint (hwnd, msg, wParam, lParam) HWND hwnd; unsigned msg; WORD wParam; LONG lParam;`
- [FnMarkDay](/functions/calendar/fnmarkday) — `BOOL FAR PASCAL FnMarkDay ( hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;`
- [FnPageSetup](/functions/calendar/fnpagesetup) — `BOOL FAR PASCAL FnPageSetup (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;`
- [FnPrint](/functions/calendar/fnprint) — `BOOL FAR PASCAL FnPrint (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;`
- [FnProcAbortPrint](/functions/calendar/fnprocabortprint) — `int FAR PASCAL FnProcAbortPrint (hDC, iReserved) HDC hDC; int iReserved;`
- [FnRemove](/functions/calendar/fnremove) — `BOOL FAR PASCAL FnRemove (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;`
- [FnSaveAs](/functions/calendar/fnsaveas) — `/* From calcmd2.c : */ BOOL FAR PASCAL FnSaveAs (HWND, unsigned, WORD, LONG)`
- [FnSpecialTime](/functions/calendar/fnspecialtime) — `BOOL FAR PASCAL FnSpecialTime (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;`
- [FReadDrFromFile](/functions/calendar/freaddrfromfile) — `BOOL PASCAL FReadDrFromFile (fOpenClose, pdr, dl) BOOL fOpenClose; /* If TRUE, the file must be opened and then closed. If FALSE, the file is already open and should be left open. */ DL dl; /* File location of date. */ DR *pdr; /* Where to read it into. */`
- [FReopenFile](/functions/calendar/freopenfile) — `BOOL PASCAL FReopenFile (idFile, wFlags) int idFile; WORD wFlags;`
- [FSaveFile](/functions/calendar/fsavefile) — `BOOL PASCAL FSaveFile (szFileSpec, fOverwrite) char *szFileSpec; /* Name of the file to save to. ANSI STRING. */ BOOL fOverwrite; /* TRUE means the old copy of the file with same name in the same directory as the new file should be overwritten by the new one if the Save is successful. */`
- [FScrollDay](/functions/calendar/fscrollday) — `BOOL PASCAL FScrollDay (code, posNew) int code; WORD posNew;`
- [FScrollMonth](/functions/calendar/fscrollmonth) — `BOOL PASCAL FScrollMonth (code, posNew) int code; WORD posNew;`
- [FSearchTdd](/functions/calendar/fsearchtdd) — `BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */`
- [FSearchTqr](/functions/calendar/fsearchtqr) — `BOOL PASCAL FSearchTqr (tm) TM tm;`
- [FWriteDrToFile](/functions/calendar/fwritedrtofile) — `BOOL PASCAL FWriteDrToFile (fOpenClose, idFile, pdr) BOOL fOpenClose; /* If TRUE, the file must be opened and then closed. If FALSE, the file is already open and should be left open. */ int idFile; /* Which file to write to. */ DR *pdr; /* Which DR to write from. */`
- [FWriteFile](/functions/calendar/fwritefile) — `BOOL PASCAL FWriteFile (FileHandle, pb, cb) int FileHandle; /* Handle of file to write to. */ BYTE *pb; /* Pointer to bytes to be writeen. */ WORD cb; /* COunt of bytes to write. */`
- [FWriteHeader](/functions/calendar/fwriteheader) — `BOOL PASCAL FWriteHeader (pddFirst) DD *pddFirst;`

## G

- [GetCurDrive](/functions/calendar/getcurdrive) — `GetCurDrive cProc \<PUBLIC, FAR\> \<si, di\>`
- [GetD3FromDt](/functions/calendar/getd3fromdt) — `VOID PASCAL GetD3FromDt (dt, pd3) DT dt; D3 *pd3;`
- [GetDashDateSel](/functions/calendar/getdashdatesel) — `VOID PASCAL GetDashDateSel (sz) char *sz;`
- [GetDateDisp](/functions/calendar/getdatedisp) — `VOID PASCAL GetDateDisp (pd3, sz) D3 *pd3; char *sz;`
- [GetDrive](/functions/calendar/getdrive) — `int PASCAL GetDrive (szFileSpec) char *szFileSpec;`
- [GetKey](/functions/calc/getkey) — `short NEAR GetKey(WORD x, WORD y)`
- [GetMarkedDays](/functions/calendar/getmarkeddays) — `VOID PASCAL GetMarkedDays ()`
- [GetNextAlarm](/functions/calendar/getnextalarm) — `VOID PASCAL far GetNextAlarm (pftStart, pftStop, fDisk, hwnd) FT *pftStart; /* Start looking at alarms \>= this. */ FT *pftStop; /* Stop when find alarm \>= this. If an alarm \>= this is found, arm it. */ BOOL fDisk; /* Ok to read from disk if this is TRUE. If FALSE, give up if the next alarm is not in memory. */ HWND hwnd; /* If not null, use this handle to send the triggered alarms to the list box in the alarm acknowledgement dialog box. */`
- [GetPrinterDC](/functions/calendar/getprinterdc) — `int PASCAL far GetPrinterDC()`
- [GetRangeOfDates](/functions/calendar/getrangeofdates) — `VOID PASCAL GetRangeOfDates (hwnd) HWND hwnd;`
- [GetTimeSz](/functions/calendar/gettimesz) — `int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */`
- [GetWeekday](/functions/calendar/getweekday) — `WORD PASCAL GetWeekday (pd3) D3 *pd3;`

## H

- [HourGlassOff](/functions/calendar/hourglassoff) — `VOID PASCAL HourGlassOff ()`
- [HourGlassOn](/functions/calendar/hourglasson) — `VOID PASCAL HourGlassOn ()`

## I

- [IdrFree](/functions/calendar/idrfree) — `int PASCAL IdrFree ()`
- [InitForms](/functions/calc/initforms) — `void FAR PASCAL InitForms (void)`
- [InitMenuItems](/functions/calendar/initmenuitems) — `VOID PASCAL InitMenuItems ()`
- [InitSciCalc](/functions/calc/initscicalc) — `void FAR PASCAL InitSciCalc (BOOL bViewChange)`
- [InitTdd](/functions/calendar/inittdd) — `VOID PASCAL InitTdd ()`
- [InsertSpecial](/functions/calendar/insertspecial) — `VOID PASCAL InsertSpecial ()`
- [Int2Ascii](/functions/calendar/int2ascii) — `far Int2Ascii (int, char *, BOOL)`
- [InvalidateMonth](/functions/calendar/invalidatemonth) — `VOID PASCAL InvalidateMonth ()`
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) — `VOID PASCAL InvalidateParentQdEc (ln) int ln;`
- [InvertDay](/functions/calendar/invertday) — `VOID PASCAL InvertDay (hDC, wDay) HDC hDC; WORD wDay;`
- [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) — `BOOL FAR PASCAL IsDefaultPrinterStillValid(lpszPrinter) LPSTR lpszPrinter;`
- [ItmFromTm](/functions/calendar/itmfromtm) — `int PASCAL ItmFromTm (tmToMap) TM tmToMap;`

## J

- [JumpDate](/functions/calendar/jumpdate) — `VOID PASCAL JumpDate (pd3) D3 *pd3;`

## L

- [_llseek](/functions/calendar/llseek) — `PASCAL _llseek( int, long, int )`
- [LnFromYco](/functions/calendar/lnfromyco) — `int PASCAL LnFromYco (yco) int yco;`
- [LoadBitmaps](/functions/calendar/loadbitmaps) — `BOOL PASCAL LoadBitmaps(hInstance) HANDLE hInstance;`
- [LoadCal](/functions/calendar/loadcal) — `VOID PASCAL LoadCal ()`
- [lstrcat](/functions/calc/lstrcat) — `PASCAL lstrcat (LPSTR, LPSTR)`
- [lstrcmp](/functions/calc/lstrcmp) — `PASCAL lstrcmp (LPSTR, LPSTR)`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`
- [lstrlen](/functions/calendar/lstrlen) — `PASCAL lstrlen (LPSTR)`

## M

- [MapDayToRect](/functions/calendar/mapdaytorect) — `VOID PASCAL MapDayToRect (wDay, prect) WORD wDay; RECT *prect;`
- [MapTmAndItm](/functions/calendar/maptmanditm) — `VOID PASCAL MapTmAndItm (ptmMap, pitmMap) TM *ptmMap; int *pitmMap;`
- [matherr](/functions/calc/matherr) — `int matherr(x) struct exception *x;`
- [MemErrorMessage](/functions/calc/memerrormessage) — `void NEAR PASCAL MemErrorMessage(void)`
- [MenuFunctions](/functions/calc/menufunctions) — `void FAR PASCAL MenuFunctions(WORD nFunc)`
- [MergeStrings](/functions/calendar/mergestrings) — `BOOL PASCAL far MergeStrings(szSrc, szMerge, szDst) char *szSrc; char *szMerge; char *szDst;`
- [MonthMode](/functions/calendar/monthmode) — `VOID PASCAL MonthMode ()`
- [MouseSelectDay](/functions/calendar/mouseselectday) — `VOID PASCAL MouseSelectDay (point, fDblClk) POINT point; /* Screen coordinates of mouse where click occurred. */ BOOL fDblClk; /* TRUE for double click. */`
- [MoveSelCurMonth](/functions/calendar/moveselcurmonth) — `VOID PASCAL MoveSelCurMonth (wDaySel) WORD wDaySel; /* The new day to select. */`
- [MoveSelNewMonth](/functions/calendar/moveselnewmonth) — `VOID PASCAL MoveSelNewMonth (wDaySel) WORD wDaySel;`
- [mylmul](/functions/calendar/mylmul) — `mylmul cProc \<PUBLIC,FAR\>`

## N

- [NewPage](/functions/calendar/newpage) — `BOOL PASCAL NewPage ()`

## O

- [OpenCal](/functions/calendar/opencal) — `VOID PASCAL OpenCal ()`
- [OpenCal](/functions/calendar/opencal-2) — `VOID PASCAL OpenCal ()`
- [OutputDebugString](/functions/calc/outputdebugstring) — `PASCAL OutputDebugString(LPSTR)`
- [OutputDebugString](/functions/calendar/outputdebugstring) — `PASCAL OutputDebugString(LPSTR)`

## P

- [PaintBack](/functions/calendar/paintback) — `VOID PASCAL PaintBack (hwnd, hDC) HWND hwnd; HDC hDC;`
- [PaintMonth](/functions/calendar/paintmonth) — `VOID PASCAL PaintMonth (hDC) HDC hDC;`
- [PaintMonthGrid](/functions/calendar/paintmonthgrid) — `VOID PASCAL PaintMonthGrid (hDC) HDC hDC;`
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) — `BYTE * PASCAL PbTqrFromPdr (pdr) DR *pdr;`
- [PbTqrLock](/functions/calendar/pbtqrlock) — `BYTE * PASCAL PbTqrLock ()`
- [PchFileName](/functions/calendar/pchfilename) — `char * PASCAL PchFileName (char *)`
- [PdrLock](/functions/calendar/pdrlock) — `DR * PASCAL PdrLock (idr) int idr;`
- [PdrLockCur](/functions/calendar/pdrlockcur) — `DR * PASCAL PdrLockCur ()`
- [PFileInPath](/functions/calendar/pfileinpath) — `char * PASCAL PFileInPath(sz) register char *sz;`
- [PositionCaret](/functions/calendar/positioncaret) — `VOID PASCAL PositionCaret ()`
- [Print](/functions/calendar/print) — `VOID FAR PASCAL Print ()`
- [PrintBlankLn](/functions/calendar/printblankln) — `int PASCAL PrintBlankLn (cln) int cln;`
- [PrintDate](/functions/calendar/printdate) — `BOOL PASCAL PrintDate (idr, dt, fPrint) int idr; DT dt; BOOL fPrint;`
- [PrintHeaderFooter](/functions/calendar/printheaderfooter) — `BOOL PASCAL PrintHeaderFooter(BOOL bHeader)`
- [PrintHeading](/functions/calendar/printheading) — `BOOL PASCAL PrintHeading (dt) DT dt;`
- [PrintLine](/functions/calendar/printline) — `BOOL PASCAL PrintLine ()`
- [ProcessAlarms](/functions/calendar/processalarms) — `VOID PASCAL far ProcessAlarms ()`
- [ProcessCommands](/functions/calc/processcommands) — `void NEAR ProcessCommands(wParam) WORD wParam;`
- [ProcessDlgText](/functions/calendar/processdlgtext) — `BOOL PASCAL ProcessDlgText(BOOL)`
- [ProcessShellOptions](/functions/calendar/processshelloptions) — `BOOL PASCAL ProcessShellOptions( LPSTR lpszCmdLine,HWND hwnd)`
- [PruneEcText](/functions/calendar/pruneectext) — `VOID PASCAL PruneEcText ()`

## R

- [ReadClock](/functions/calendar/readclock) — `ReadClock cProc \<PUBLIC, FAR\> \<si, di\>`
- [ReadTempDr](/functions/calendar/readtempdr) — `VOID PASCAL ReadTempDr (idr, dl) int idr; DL dl;`
- [Reconnect](/functions/calendar/reconnect) — `VOID PASCAL Reconnect (fSaveOk) BOOL fSaveOk; /* FALSE if Save failed, TRUE if Save succeeded. */`
- [RecordEdits](/functions/calendar/recordedits) — `VOID PASCAL RecordEdits ()`
- [Remove](/functions/calendar/remove) — `VOID PASCAL Remove ()`
- [ResizeWindow](/functions/calendar/resizewindow) — `FAR ResizeWindow ( HWND )`

## S

- [SciCalcFunctions](/functions/calc/scicalcfunctions) — `void FAR PASCAL SciCalcFunctions (WORD wOp)`
- [ScrollDownDay](/functions/calendar/scrolldownday) — `VOID PASCAL far ScrollDownDay (ctmNew, fScrollBar, fSizing) int ctmNew; BOOL fScrollBar; BOOL fSizing;`
- [ScrollDownTld](/functions/calendar/scrolldowntld) — `VOID PASCAL ScrollDownTld (cld) int cld;`
- [ScrollUpDay](/functions/calendar/scrollupday) — `VOID PASCAL far ScrollUpDay (ctmNew, fScrollBar) int ctmNew; BOOL fScrollBar;`
- [ScrollUpTld](/functions/calendar/scrolluptld) — `VOID PASCAL ScrollUpTld (cld) int cld;`
- [SetBox](/functions/calc/setbox) — `void NEAR SetBox (WORD id, BOOL bOnOff)`
- [SetDayScrollPos](/functions/calendar/setdayscrollpos) — `VOID PASCAL SetDayScrollPos (itm) register int itm;`
- [SetDayScrollRange](/functions/calendar/setdayscrollrange) — `VOID PASCAL SetDayScrollRange ()`
- [SetDefaultColors](/functions/calendar/setdefaultcolors) — `VOID PASCAL SetDefaultColors (hDC) HDC hDC;`
- [SetEcText](/functions/calendar/setectext) — `VOID PASCAL SetEcText(hwnd, sz) HWND hwnd; char * sz;`
- [SetFinComment](/functions/calc/setfincomment) — `void FAR PASCAL SetFinComment (int nComment)`
- [SetFinText](/functions/calc/setfintext) — `void FAR PASCAL SetFinText (void)`
- [SetNotesEc](/functions/calendar/setnotesec) — `VOID PASCAL SetNotesEc ()`
- [SetNumDisplay](/functions/calc/setnumdisplay) — `void NEAR SetNumDisplay (LONG lNum)`
- [SetQdEc](/functions/calendar/setqdec) — `VOID PASCAL far SetQdEc (ln) int ln;`
- [SetRadix](/functions/calc/setradix) — `void NEAR SetRadix (WORD wRadix)`
- [SetStat](/functions/calc/setstat) — `void FAR PASCAL SetStat (BOOL bOnOff)`
- [SetTitle](/functions/calendar/settitle) — `VOID PASCAL SetTitle (sz) char *sz;`
- [SetUpMonth](/functions/calendar/setupmonth) — `VOID PASCAL SetUpMonth ()`
- [ShellAbout](/functions/calendar/shellabout) — `PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon)`
- [ShowExponent](/functions/calc/showexponent) — `BOOL NEAR ShowExponent (short nDigit)`
- [ShowMonthPrevNext](/functions/calendar/showmonthprevnext) — `VOID PASCAL ShowMonthPrevNext (BOOL fNext)`
- [ShowToday](/functions/calendar/showtoday) — `VOID PASCAL ShowToday (hDC, xcoBox, ycoText, dx) HDC hDC; int xcoBox; int ycoText; int dx;`
- [ShrinkTdd](/functions/calendar/shrinktdd) — `VOID PASCAL ShrinkTdd (itdd, cdd) int itdd; /* The index of the first DD to be deleted. */ int cdd; /* The number of DD to be deleted. */`
- [SignalHandler](/functions/calc/signalhandler) — `void FAR cdecl SignalHandler ( iType, iCode) int iType, iCode ;`
- [SkipSpace](/functions/calendar/skipspace) — `VOID PASCAL SkipSpace (psz) char **psz;`
- [SpecialTimeFin](/functions/calendar/specialtimefin) — `VOID PASCAL SpecialTimeFin ()`
- [StartStopFlash](/functions/calendar/startstopflash) — `VOID PASCAL far StartStopFlash (fStart) BOOL fStart; /* FALSE means stop flashing, TRUE means start flashing. */`
- [StatAlloc](/functions/calc/statalloc) — `long NEAR StatAlloc (WORD wType, DWORD dwSize)`
- [StatBoxProc](/functions/calc/statboxproc) — `BOOL FAR PASCAL StatBoxProc (hStatBox, iMessage, wParam, lParam) HWND hStatBox; unsigned iMessage; WORD wParam; LONG lParam;`
- [StatError](/functions/calc/staterror) — `void NEAR StatError (void)`
- [StatFunctions](/functions/calc/statfunctions) — `void FAR PASCAL StatFunctions (WORD wParam)`
- [StoreNotes](/functions/calendar/storenotes) — `VOID PASCAL StoreNotes ()`
- [StoreQd](/functions/calendar/storeqd) — `VOID PASCAL StoreQd ()`
- [SwitchToDate](/functions/calendar/switchtodate) — `VOID PASCAL SwitchToDate (pd3) D3 *pd3;`

## T

- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`
- [TmFromItm](/functions/calendar/tmfromitm) — `TM PASCAL TmFromItm (itm) int itm;`
- [TmFromQr](/functions/calendar/tmfromqr) — `TM PASCAL TmFromQr (ppqrCur, pqrMax) QR **ppqrCur; /* Input - pqrCur points to the current QR. Output - pqrCur points to the next QR or is equal to pqrMax if no next QR. */ QR *pqrMax;`
- [TmNextRegular](/functions/calendar/tmnextregular) — `TM PASCAL TmNextRegular (tm) register TM tm;`
- [TranslateString](/functions/calendar/translatestring) — `short TranslateString(char *src)`

## U

- [UpdateMonth](/functions/calendar/updatemonth) — `VOID PASCAL far UpdateMonth ()`

## W

- [WinMain](/functions/calc/winmain) — `int PASCAL WinMain (hInstance, hPrevInstance, lpszCmdLine, nCmdShow) HANDLE hInstance, hPrevInstance; LPSTR lpszCmdLine; int nCmdShow;`
- [WinMain](/functions/calendar/winmain) — `int PASCAL WinMain (hInstance, hPrevInstance, lpszCmdLine, cmdShow) HANDLE hInstance, hPrevInstance; LPSTR lpszCmdLine; int cmdShow;`
- [WordToASCII](/functions/calendar/wordtoascii) — `char * PASCAL WordToASCII (w, pch, fLeadZero) WORD w; /* Word to convert. */ char *pch; /* Pointer to output buffer. */ BOOL fLeadZero; /* TRUE for leading zeroes, FALSE to suppress leading zeroes. */`

## X

- [XcoWnd1](/functions/calendar/xcownd1) — `int PASCAL XcoWnd1 ()`

## Y

- [YcoFromLn](/functions/calendar/ycofromln) — `int PASCAL YcoFromLn (ln) int ln;`
- [YcoWnd1](/functions/calendar/ycownd1) — `int PASCAL YcoWnd1 ()`
