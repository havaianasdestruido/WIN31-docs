/*
 *   Windows Calendar
 *   Copyright (c) 1985 by Microsoft Corporation, all rights reserved.
 *   Written by Mark L. Chamberlin, consultant to Microsoft.
 *
 *   ***** declare.h
 *
 */

#define PT_LEN 50  /* Maximum of Page Setup strings in dialog. */

/* From caldata.c : */
extern BYTE		fInitComplete;
extern BYTE     vrgcDaysMonth [];
extern BOOL     vfDayMode;
extern HANDLE   vhInstance;
extern HBRUSH   vhbrBorder;
extern HBRUSH   vhbrBackMain;
extern HBRUSH   vhbrBackSub;
extern HCURSOR  vhcsrArrow;
extern HCURSOR  vhcsrIbeam;
extern HCURSOR  vhcsrWait;
extern int      vcxFont;
extern int      vcxFontMax;
extern int      vcyFont;
extern int      vcyDescent;
extern int      vcyExtLead;
extern int      vcyLineToLine;
extern int      vcxBorder;
extern int      vcxVScrollBar;
extern int      vcyBorder;
extern int      vcxHScrollBar;
extern int      vcyHScrollBar;
extern int      vcyWnd1;
extern int      vcyWnd2A;
extern int      vcyWnd2BTop;
extern int      vcyWnd2BBot;
extern int      vcyWnd2B;
extern int      vcxWnd1;
extern int      vcxWnd2A;
extern int      vcxWnd2B;
extern int      vxcoBell;
extern int      vcxBell;
extern int      vcyBell;
extern int      vxcoApptTime;
extern int      vxcoAmPm;
extern int      vxcoQdFirst;
extern int      vxcoQdMax;
extern int      vycoQdFirst;
extern int      vycoQdMax;
extern int      vxcoDate;
extern int      vycoNotesBox;
extern int      vxcoWnd2C;
extern int      vycoWnd2C;
extern int      vcln;
extern int      vlnLast;
extern LD       vtld [];
extern HWND     vhwnd0;
extern HWND     vhwnd1;
extern HWND     vhwnd2A;
extern HWND     vhwnd2B;
extern HWND     vhwnd2C;
extern HWND     vhwnd3;
#ifndef BUG_8560
extern HWND	vhScrollWnd;
#endif
extern D3       vd3Cur;
extern FT       vftCur;
extern WORD     vcMinEarlyRing;
extern BOOL     vfSound;
extern BOOL     vfHour24;
extern int      vmdInterval;
extern int      vcMinInterval;
extern TM       vtmStart;
extern FARPROC  vrglpfnDialog [];
extern FARPROC  lpfnMark;
extern int      vlnCur;
extern FT       vftAlarmNext;
extern FT       vftAlarmFirst;
extern BOOL     vfFlashing;
extern int      vcAlarmBeeps;
extern BOOL     vfInsert;
extern TM       vtmSpecial;
extern BOOL     vfNoGrabFocus;
extern HANDLE   vhAccel;
extern HWND     vhwndDialog;
extern BOOL     vfMustSyncAlarm;
extern int      viLeftMarginLen;
extern int      viRightMarginLen;
extern int      viTopMarginLen;
extern int      viBotMarginLen;
extern int      viCurrentPage;
extern int      viAMorPM;
extern char     chPageText[6][PT_LEN];
extern char     szDec[5];
extern char     szPrinter[128];
extern BOOL     bPrinterSetupDone;
extern OPENFILENAME vOFN;
extern PRINTDLG     vPD;
extern int	vFilterIndex;
extern int	vHlpMsg;



/* From caldata2.c : */

extern char     *vrgsz [];
extern D3       vd3Sel;
extern WORD     vwDaySticky;
extern int      vrgbMonth [];
extern int      vcDaysMonth;
extern int      vcWeeksMonth;
extern WORD     vwWeekdayFirst;
extern int      vrgxcoGrid [];
extern int      vrgycoGrid [];
extern WORD     votqrPrev;
extern WORD     votqrCur;
extern WORD     votqrNext;
extern int      vidrCur;
extern LOCALHANDLE vrghlmDr [];
extern LOCALHANDLE vhlmTdd;
extern int      vcddAllocated;
extern int      vcddUsed;
extern DT       vdtFrom;
extern D3       vd3To;
extern DT       vdtTo;
extern int      vitddFirst;
extern int      vitddMax;
extern HWND     vhwndFocus;
extern int      hFile [];
extern OFSTRUCT      OFStruct [];
extern BOOL     vfChangeFile;
extern int      vobkEODChange;
extern char     vszFileSpec [];
extern BOOL     vfOriginalFile;
extern int      vobkEODNew;
extern BOOL     vfDirty;
extern BYTE     vrgbMagic [];
extern HDC      vhDCMemory;
extern HBITMAP  vhbmLeftArrow;
extern HBITMAP  vhbmRightArrow;
extern HBITMAP  vhbmBell;
extern int      vxcoLeftArrowFirst;
extern int      vxcoLeftArrowMax;
extern int      vxcoRightArrowFirst;
extern int      vxcoRightArrowMax;
extern unsigned wMerge;

extern int      vmScrollPos;
extern int      vmScrollInc;
extern int      vmScrollMax;
extern int      hmScrollPos;
extern int      hmScrollMax;
extern int      hmScrollInc;
extern int      viMarkSymbol;
extern BOOL     vfOpenFileReadOnly;
extern char	vszFilterSpec [];
extern char	vszCustFilterSpec [];
extern char	szLastDir[];

/* From cal.c : */
BOOL PASCAL     FCalSize (HWND, int, int, int);
long FAR PASCAL CalWndProc (HWND, unsigned, WORD, LONG);
int  PASCAL     XcoWnd1 (VOID);
int  PASCAL     YcoWnd1 (VOID);
VOID PASCAL     far CalSetFocus (HWND);
VOID PASCAL     InitMenuItems (VOID);
VOID PASCAL     CalWinIniChange(VOID);


/* From cal2.c : */
VOID PASCAL     CalPaint (HWND, HDC, BOOL);
VOID PASCAL     DrawArrow (HBITMAP, int);
VOID PASCAL     DrawArrowBorder (int);
VOID PASCAL far DispTime (HDC);
int  PASCAL     GetTimeSz (TM, char *);
VOID PASCAL     ByteTo2Digs (BYTE, char *);
char * PASCAL   CopySz (char *, char *);
VOID PASCAL far DispDate (HDC, D3 *);
VOID PASCAL     GetDateDisp (D3 *, char *);
BYTE * PASCAL   FillBuf (BYTE *, int, BYTE);
char * PASCAL   WordToASCII (WORD, char *, BOOL);
VOID PASCAL     GetDashDateSel (char *);
BOOL PASCAL     FGetTmFromTimeSz (char *, TM *);
VOID PASCAL     SkipSpace (char **);
BOOL PASCAL     FGetWord (char **, WORD *);
char PASCAL     ChUpperCase (char);
BOOL PASCAL     FDigit (char);
BOOL PASCAL     FD3FromDateSz (char *, D3 *);
VOID PASCAL     GetD3FromDt (DT, D3 *);
VOID PASCAL     SetEcText(HWND, char *);


/* From calcolor.c : */
BOOL PASCAL     CreateBrushes (VOID);
VOID PASCAL     DestroyBrushes (VOID);
VOID PASCAL     PaintBack (HWND, HDC);
HDC  PASCAL far CalGetDC (HWND);
VOID PASCAL     SetDefaultColors (HDC);
VOID PASCAL     DrawAlarmBell (HDC, int);


/* From calmonth.c : */
WORD PASCAL     GetWeekday (D3 *);
int  PASCAL     CDaysMonth (D3 *);
VOID PASCAL     SetUpMonth (VOID);
VOID PASCAL     BuildMonthGrid (VOID);
VOID PASCAL     PaintMonthGrid (HDC);
VOID PASCAL     PaintMonth (HDC);
VOID PASCAL     DrawMark (HDC, int, int, int, int);
VOID PASCAL     ShowToday (HDC, int, int, int);
VOID PASCAL     InvertDay (HDC, WORD);
VOID PASCAL     PositionCaret (VOID);
VOID PASCAL     MapDayToRect (WORD, RECT *);
BOOL PASCAL     FMapCoToIGrid (int, int *, int, int *);
DT PASCAL far   DtFromPd3 (D3 *);
VOID PASCAL     GetMarkedDays (VOID);
VOID PASCAL     MonthMode (VOID);


/* From calmon2.c : */
BOOL PASCAL     FMonthPrev (VOID);
BOOL PASCAL     FMonthNext (VOID);
VOID PASCAL     ShowMonthPrevNext (BOOL);
VOID PASCAL     far UpdateMonth (VOID);
VOID PASCAL     MouseSelectDay (POINT, BOOL);
BOOL PASCAL     FScrollMonth (int, WORD);
BOOL PASCAL     FHorizScrollMonth (int, WORD); /* added 11/3/88 for hscroll */
BOOL PASCAL     FCalKey (HWND, WORD, LONG);
VOID PASCAL     MoveSelCurMonth (WORD);
VOID PASCAL     InvalidateMonth (VOID);
VOID PASCAL     MoveSelNewMonth (WORD);
VOID PASCAL     JumpDate (D3 *);
BOOL PASCAL     FFetchTargetDate (VOID);


/* From calday.c : */
VOID PASCAL     DayMode (D3 *);
VOID PASCAL     SwitchToDate (D3 *);
VOID PASCAL     DayPaint (HDC);
VOID PASCAL     FillTld (TM);
VOID PASCAL     ScrollDownTld (int);
BOOL PASCAL     FGetNextLd (TM, LD *);
BOOL PASCAL     FGetPrevLd (TM, LD *);
BOOL PASCAL     FScrollDay (int, WORD);
VOID PASCAL far ScrollUpDay (int, BOOL);
VOID PASCAL far ScrollDownDay (int, BOOL, BOOL);
VOID PASCAL     InvalidateParentQdEc (int);
int  PASCAL     YcoFromLn (int);
int  PASCAL     LnFromYco (int);
VOID PASCAL far SetQdEc (int);


/* From calday2.c : */
VOID PASCAL     SetDayScrollRange (VOID);
VOID PASCAL     AdjustDayScrollRange (int);
VOID PASCAL     SetDayScrollPos (int);
VOID PASCAL     AdjustDayScrollPos (int);
int  PASCAL     ItmFromTm (TM);
TM   PASCAL     TmFromItm (int);
VOID PASCAL     MapTmAndItm (TM *, int *);
TM   PASCAL     TmFromQr (QR **, QR *);
TM   PASCAL     TmNextRegular (TM);


/* From caltqr.c : */

BOOL PASCAL     FSearchTqr (TM);
VOID PASCAL     StoreQd (VOID);
VOID PASCAL     AdjustOtqr (int, int);
VOID PASCAL     DeleteQr (WORD);
BOOL PASCAL     FInsertQr (WORD, QR *);
BYTE * PASCAL   PbTqrLock (VOID);
DR   * PASCAL   PdrLockCur (VOID);
VOID PASCAL     DrUnlockCur (VOID);
DR   * PASCAL   PdrLock (int);
VOID PASCAL     DrUnlock (int);
BYTE * PASCAL   PbTqrFromPdr (DR *);
VOID PASCAL     StoreNotes (VOID);
VOID PASCAL     SetNotesEc (VOID);
VOID PASCAL     EcNotification (WORD, WORD);
VOID PASCAL     PruneEcText (VOID);


/* From calrem.c : */
BOOL FAR PASCAL FnRemove (HWND, unsigned, WORD, LONG);
VOID PASCAL     Remove (VOID);
VOID PASCAL     HourGlassOn (VOID);
VOID PASCAL     HourGlassOff (VOID);


/* From calcmd.c : */
VOID PASCAL     CalCommand (HWND, int, LONG);
BOOL PASCAL     FDoDialog (int);


/* From calcmd2.c : */
BOOL FAR PASCAL FnSaveAs (HWND, unsigned, WORD, LONG);
VOID PASCAL     GetRangeOfDates (HWND);
BOOL FAR PASCAL FnDate (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnControls (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnSpecialTime (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnPageSetup (HWND, unsigned, WORD, LONG);
BOOL PASCAL     ProcessDlgText(BOOL);
int  PASCAL     ChangeToPM ( TM *);
BOOL FAR PASCAL FnDaySettings (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnMarkDay ( HWND, unsigned, WORD, LONG); /* added 11/8/88 */
BOOL PASCAL     cIsChLegal (int);
BOOL PASCAL     cFSearchSpec (char *);
int  PASCAL     AlertBox (char *, char *, WORD);
VOID PASCAL     ConvertUpperSz (char *);
VOID PASCAL     AddDefExt (LPSTR);
VOID PASCAL     CheckButtonEnable (HWND, int, unsigned);
BOOL PASCAL     FCheckSave (BOOL);
VOID PASCAL     RecordEdits (VOID);
VOID PASCAL     DateTimeAlert(BOOL, int);
BOOL PASCAL     far MergeStrings();
BOOL PASCAL	CallSaveAsDialog ();



/* From calmark.c : */
VOID PASCAL     CmdMark (VOID);


/* From caltdd.c : */
VOID PASCAL     InitTdd (VOID);
BOOL PASCAL     FSearchTdd (DT, int *);
BOOL PASCAL     FGrowTdd (int, int);
VOID PASCAL     ShrinkTdd (int, int);
BYTE * PASCAL   BltByte (BYTE *, BYTE *, WORD);
VOID PASCAL     DeleteEmptyDd (int);
DD   * PASCAL   TddLock (VOID);
VOID PASCAL     TddUnlock (VOID);


/* From calfile.c : */
VOID PASCAL     CreateChangeFile (VOID);
VOID PASCAL     DeleteChangeFile (VOID);
BOOL PASCAL     FCreateTempFile (int, int);
BOOL PASCAL     FFreeUpDr (DR *, DL *);
BOOL PASCAL     FWriteDrToFile (BOOL, int, DR *);
BOOL PASCAL     FReadDrFromFile (BOOL, DR *, DL);
BOOL PASCAL     FGetDateDr (DT);


/* From calfile2.c : */
BOOL PASCAL     FCopyToNewFile (int, DR *, DD *, DD *);
BOOL PASCAL     FSaveFile (char *, BOOL);
VOID PASCAL     Reconnect (BOOL);
int  PASCAL     GetDrive (char *);
char * PASCAL   PchFileName (char *);
BOOL PASCAL     FFlushDr (VOID);
BOOL PASCAL     FCloseFile (int);
BOOL PASCAL     FWriteHeader (DD *);
BOOL PASCAL     FWriteFile (int, BYTE *, WORD);
BOOL PASCAL     FDeleteFile (int);
BOOL PASCAL     FReopenFile (int, WORD);
VOID PASCAL     SetTitle (char *);
BOOL PASCAL     FCondClose (BOOL, BOOL);
VOID PASCAL     CleanSlate (BOOL);
VOID PASCAL     OpenCal (VOID);
VOID PASCAL     LoadCal (VOID);



/* From calalarm.c : */
BOOL PASCAL     FAlarm (int);
VOID PASCAL     AlarmToggle (VOID);
VOID PASCAL far ProcessAlarms (VOID);
BOOL FAR PASCAL FnAckAlarms (HWND, unsigned, WORD, LONG);
VOID PASCAL far GetNextAlarm (FT *, FT *, BOOL, HWND);
int  PASCAL     IdrFree (VOID);
VOID PASCAL     ReadTempDr (int, DL);
VOID PASCAL far StartStopFlash (BOOL);



/* From calspecl.c : */
VOID PASCAL     InsertSpecial (VOID);
VOID PASCAL     DeleteSpecial (VOID);
VOID PASCAL     SpecialTimeFin (VOID);


/* From calprint.c : */
BOOL FAR PASCAL FnPrint (HWND, unsigned, WORD, LONG);
VOID FAR PASCAL Print (VOID);
BOOL PASCAL     PrintDate (int, DT, BOOL);
BOOL PASCAL     PrintHeading (DT);
BOOL PASCAL     PrintBlankLn (int);
BOOL PASCAL     PrintLine (VOID);
BOOL PASCAL     NewPage (VOID);
BOOL PASCAL     PrintHeaderFooter(BOOL);
int  PASCAL     BeginPrint (VOID);
VOID PASCAL     EndPrint (VOID);
int  FAR PASCAL FnProcAbortPrint (HDC, int);
int  FAR PASCAL FnDlgAbortPrint (HWND, unsigned, WORD, LONG);
VOID PASCAL     CalPrintAlert(int);
int             atopix(char *, int);


/* From calinit.c : */
BOOL PASCAL far CalInit (HANDLE, HANDLE, LPSTR, int);
BOOL PASCAL     AllocDr ();
BOOL PASCAL     CalTerminate(int);
BOOL PASCAL     LoadBitmaps(HANDLE);
VOID PASCAL     DeleteBitmaps(VOID);



/* From calmain.c */
int  PASCAL     WinMain (HANDLE, HANDLE, LPSTR, int);
BOOL FAR PASCAL FKeyFiltered (MSG *);
VOID FAR PASCAL CalTimer (BOOL);
VOID FAR PASCAL AlarmCheck (VOID);
VOID FAR PASCAL AddMinsToFt (FT *, WORD);
int  FAR PASCAL CompareFt (FT *, FT *);


/* From callib.asm : */
VOID PASCAL far ReadClock (D3 *, TM *);
BOOL PASCAL     FDosDelete (char *);
BOOL PASCAL     FDosRename (char *, char *);
int  PASCAL     GetCurDrive (VOID);
LONG PASCAL far mylmul(int, int);



/* From winexp.h : */
int far PASCAL lstrlen (LPSTR);


/* From common.h */
/* include file for common routines */

int PASCAL far cDlgOpen(HANDLE, HWND, int, int, int, int,
		char *, int, char *, OFSTRUCT *, int *);

BOOL PASCAL   far cDlgCheckFileName(char *);
void PASCAL   far DlgCheckOkEnable(HWND, int, unsigned);
int  PASCAL   far GetPrinterDC(VOID);
VOID PASCAL   far DlgInitSaveAs(HWND, int, int, int, POFSTRUCT);
char * PASCAL far PFileInPath(char *);
char * PASCAL far Int2Ascii (int, char *, BOOL);

