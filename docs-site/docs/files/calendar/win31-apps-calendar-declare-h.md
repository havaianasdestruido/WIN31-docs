---
title: "DECLARE.H file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/DECLARE.H in the calendar module of WIN31-docs: 445 lines, C (tree-sitter+regex-fallback (merged)), documenting 0 function"
keywords: ["DECLARE.H", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-declare-h"
sidebar_label: "DECLARE.H"
---

# `WIN31/APPS/CALENDAR/DECLARE.H`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft. ***** declare.h

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 445 |
| Parse method | tree-sitter+regex-fallback (merged) |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| `FCalSize` | prototype | 162–162 |
| `CalWndProc` | prototype | 163–163 |
| `XcoWnd1` | prototype | 164–164 |
| `YcoWnd1` | prototype | 165–165 |
| `CalSetFocus` | prototype | 166–166 |
| `InitMenuItems` | prototype | 167–167 |
| `CalWinIniChange` | prototype | 168–168 |
| `CalPaint` | prototype | 172–172 |
| `DrawArrow` | prototype | 173–173 |
| `DrawArrowBorder` | prototype | 174–174 |
| `DispTime` | prototype | 175–175 |
| `GetTimeSz` | prototype | 176–176 |
| `ByteTo2Digs` | prototype | 177–177 |
| `CopySz` | prototype | 178–178 |
| `DispDate` | prototype | 179–179 |
| `GetDateDisp` | prototype | 180–180 |
| `FillBuf` | prototype | 181–181 |
| `WordToASCII` | prototype | 182–182 |
| `GetDashDateSel` | prototype | 183–183 |
| `FGetTmFromTimeSz` | prototype | 184–184 |
| `SkipSpace` | prototype | 185–185 |
| `FGetWord` | prototype | 186–186 |
| `ChUpperCase` | prototype | 187–187 |
| [FDigit](/functions/calendar/fdigit) | prototype | 188–188 |
| `FD3FromDateSz` | prototype | 189–189 |
| `GetD3FromDt` | prototype | 190–190 |
| `SetEcText` | prototype | 191–191 |
| `CreateBrushes` | prototype | 195–195 |
| `DestroyBrushes` | prototype | 196–196 |
| `PaintBack` | prototype | 197–197 |
| `CalGetDC` | prototype | 198–198 |
| `SetDefaultColors` | prototype | 199–199 |
| `DrawAlarmBell` | prototype | 200–200 |
| `GetWeekday` | prototype | 204–204 |
| `CDaysMonth` | prototype | 205–205 |
| `SetUpMonth` | prototype | 206–206 |
| `BuildMonthGrid` | prototype | 207–207 |
| `PaintMonthGrid` | prototype | 208–208 |
| `PaintMonth` | prototype | 209–209 |
| `DrawMark` | prototype | 210–210 |
| `ShowToday` | prototype | 211–211 |
| `InvertDay` | prototype | 212–212 |
| `PositionCaret` | prototype | 213–213 |
| `MapDayToRect` | prototype | 214–214 |
| `FMapCoToIGrid` | prototype | 215–215 |
| `DtFromPd3` | prototype | 216–216 |
| `GetMarkedDays` | prototype | 217–217 |
| `MonthMode` | prototype | 218–218 |
| `FMonthPrev` | prototype | 222–222 |
| `FMonthNext` | prototype | 223–223 |
| `ShowMonthPrevNext` | prototype | 224–224 |
| `UpdateMonth` | prototype | 225–225 |
| `MouseSelectDay` | prototype | 226–226 |
| `FScrollMonth` | prototype | 227–227 |
| `FHorizScrollMonth` | prototype | 228–228 |
| `FCalKey` | prototype | 229–229 |
| `MoveSelCurMonth` | prototype | 230–230 |
| `InvalidateMonth` | prototype | 231–231 |
| `MoveSelNewMonth` | prototype | 232–232 |
| `JumpDate` | prototype | 233–233 |
| `FFetchTargetDate` | prototype | 234–234 |
| `DayMode` | prototype | 238–238 |
| `SwitchToDate` | prototype | 239–239 |
| `DayPaint` | prototype | 240–240 |
| `FillTld` | prototype | 241–241 |
| `ScrollDownTld` | prototype | 242–242 |
| `FGetNextLd` | prototype | 243–243 |
| `FGetPrevLd` | prototype | 244–244 |
| `FScrollDay` | prototype | 245–245 |
| `ScrollUpDay` | prototype | 246–246 |
| `ScrollDownDay` | prototype | 247–247 |
| `InvalidateParentQdEc` | prototype | 248–248 |
| `YcoFromLn` | prototype | 249–249 |
| `LnFromYco` | prototype | 250–250 |
| `SetQdEc` | prototype | 251–251 |
| `SetDayScrollRange` | prototype | 255–255 |
| `AdjustDayScrollRange` | prototype | 256–256 |
| `SetDayScrollPos` | prototype | 257–257 |
| `AdjustDayScrollPos` | prototype | 258–258 |
| `ItmFromTm` | prototype | 259–259 |
| `TmFromItm` | prototype | 260–260 |
| `MapTmAndItm` | prototype | 261–261 |
| `TmFromQr` | prototype | 262–262 |
| `TmNextRegular` | prototype | 263–263 |
| `FSearchTqr` | prototype | 268–268 |
| `StoreQd` | prototype | 269–269 |
| `AdjustOtqr` | prototype | 270–270 |
| `DeleteQr` | prototype | 271–271 |
| `FInsertQr` | prototype | 272–272 |
| `PbTqrLock` | prototype | 273–273 |
| `PdrLockCur` | prototype | 274–274 |
| `DrUnlockCur` | prototype | 275–275 |
| `PdrLock` | prototype | 276–276 |
| `DrUnlock` | prototype | 277–277 |
| `PbTqrFromPdr` | prototype | 278–278 |
| `StoreNotes` | prototype | 279–279 |
| `SetNotesEc` | prototype | 280–280 |
| `EcNotification` | prototype | 281–281 |
| `PruneEcText` | prototype | 282–282 |
| `FnRemove` | prototype | 285–286 |
| `Remove` | prototype | 287–287 |
| `HourGlassOn` | prototype | 288–288 |
| `HourGlassOff` | prototype | 289–289 |
| `CalCommand` | prototype | 292–293 |
| `FDoDialog` | prototype | 294–294 |
| [FnSaveAs](/functions/calendar/fnsaveas) | prototype | 297–298 |
| `GetRangeOfDates` | prototype | 299–299 |
| `FnDate` | prototype | 300–300 |
| `FnControls` | prototype | 301–301 |
| `FnSpecialTime` | prototype | 302–302 |
| `FnPageSetup` | prototype | 303–303 |
| [ProcessDlgText](/functions/calendar/processdlgtext) | prototype | 304–304 |
| [ChangeToPM](/functions/calendar/changetopm) | prototype | 305–305 |
| `FnDaySettings` | prototype | 306–306 |
| `FnMarkDay` | prototype | 307–307 |
| `cIsChLegal` | prototype | 308–308 |
| `cFSearchSpec` | prototype | 309–309 |
| `AlertBox` | prototype | 310–310 |
| [ConvertUpperSz](/functions/calendar/convertuppersz) | prototype | 311–311 |
| `AddDefExt` | prototype | 312–312 |
| `CheckButtonEnable` | prototype | 313–313 |
| `FCheckSave` | prototype | 314–314 |
| `RecordEdits` | prototype | 315–315 |
| `DateTimeAlert` | prototype | 316–316 |
| `MergeStrings` | prototype | 317–317 |
| `CallSaveAsDialog` | prototype | 318–318 |
| `CmdMark` | prototype | 323–323 |
| `InitTdd` | prototype | 327–327 |
| `FSearchTdd` | prototype | 328–328 |
| `FGrowTdd` | prototype | 329–329 |
| `ShrinkTdd` | prototype | 330–330 |
| `BltByte` | prototype | 331–331 |
| `DeleteEmptyDd` | prototype | 332–332 |
| `TddLock` | prototype | 333–333 |
| `TddUnlock` | prototype | 334–334 |
| `CreateChangeFile` | prototype | 338–338 |
| `DeleteChangeFile` | prototype | 339–339 |
| `FCreateTempFile` | prototype | 340–340 |
| `FFreeUpDr` | prototype | 341–341 |
| `FWriteDrToFile` | prototype | 342–342 |
| `FReadDrFromFile` | prototype | 343–343 |
| `FGetDateDr` | prototype | 344–344 |
| `FCopyToNewFile` | prototype | 348–348 |
| `FSaveFile` | prototype | 349–349 |
| `Reconnect` | prototype | 350–350 |
| `GetDrive` | prototype | 351–351 |
| [PchFileName](/functions/calendar/pchfilename) | prototype | 352–352 |
| `FFlushDr` | prototype | 353–353 |
| `FCloseFile` | prototype | 354–354 |
| `FWriteHeader` | prototype | 355–355 |
| `FWriteFile` | prototype | 356–356 |
| `FDeleteFile` | prototype | 357–357 |
| `FReopenFile` | prototype | 358–358 |
| `SetTitle` | prototype | 359–359 |
| `FCondClose` | prototype | 360–360 |
| `CleanSlate` | prototype | 361–361 |
| `OpenCal` | prototype | 362–362 |
| `LoadCal` | prototype | 363–363 |
| `FAlarm` | prototype | 368–368 |
| `AlarmToggle` | prototype | 369–369 |
| `ProcessAlarms` | prototype | 370–370 |
| `FnAckAlarms` | prototype | 371–371 |
| `GetNextAlarm` | prototype | 372–372 |
| `IdrFree` | prototype | 373–373 |
| `ReadTempDr` | prototype | 374–374 |
| `StartStopFlash` | prototype | 375–375 |
| `InsertSpecial` | prototype | 380–380 |
| `DeleteSpecial` | prototype | 381–381 |
| `SpecialTimeFin` | prototype | 382–382 |
| `FnPrint` | prototype | 386–386 |
| `Print` | prototype | 387–387 |
| `PrintDate` | prototype | 388–388 |
| `PrintHeading` | prototype | 389–389 |
| `PrintBlankLn` | prototype | 390–390 |
| `PrintLine` | prototype | 391–391 |
| `NewPage` | prototype | 392–392 |
| `PrintHeaderFooter` | prototype | 393–393 |
| `BeginPrint` | prototype | 394–394 |
| `EndPrint` | prototype | 395–395 |
| `FnProcAbortPrint` | prototype | 396–396 |
| `FnDlgAbortPrint` | prototype | 397–397 |
| `CalPrintAlert` | prototype | 398–398 |
| `atopix` | prototype | 399–399 |
| `CalInit` | prototype | 403–403 |
| `AllocDr` | prototype | 404–404 |
| `CalTerminate` | prototype | 405–405 |
| `LoadBitmaps` | prototype | 406–406 |
| `DeleteBitmaps` | prototype | 407–407 |
| `WinMain` | prototype | 412–412 |
| `FKeyFiltered` | prototype | 413–413 |
| `CalTimer` | prototype | 414–414 |
| `AlarmCheck` | prototype | 415–415 |
| `AddMinsToFt` | prototype | 416–416 |
| `CompareFt` | prototype | 417–417 |
| `ReadClock` | prototype | 421–421 |
| `FDosDelete` | prototype | 422–422 |
| `FDosRename` | prototype | 423–423 |
| `GetCurDrive` | prototype | 424–424 |
| `mylmul` | prototype | 425–425 |
| [lstrlen](/functions/calendar/lstrlen) | prototype | 430–430 |
| `cDlgOpen` | prototype | 436–437 |
| `cDlgCheckFileName` | prototype | 439–439 |
| [DlgCheckOkEnable](/functions/calendar/dlgcheckokenable) | prototype | 440–440 |
| `GetPrinterDC` | prototype | 441–441 |
| [DlgInitSaveAs](/functions/calendar/dlginitsaveas) | prototype | 442–442 |
| `PFileInPath` | prototype | 443–443 |
| [Int2Ascii](/functions/calendar/int2ascii) | prototype | 444–444 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `fInitComplete` | 13 | `extern BYTE fInitComplete;` |
| `vrgcDaysMonth` | 14 | `extern BYTE vrgcDaysMonth [];` |
| `vfDayMode` | 15 | `extern BOOL vfDayMode;` |
| `vhInstance` | 16 | `extern HANDLE vhInstance;` |
| `vhbrBorder` | 17 | `extern HBRUSH vhbrBorder;` |
| `vhbrBackMain` | 18 | `extern HBRUSH vhbrBackMain;` |
| `vhbrBackSub` | 19 | `extern HBRUSH vhbrBackSub;` |
| `vhcsrArrow` | 20 | `extern HCURSOR vhcsrArrow;` |
| `vhcsrIbeam` | 21 | `extern HCURSOR vhcsrIbeam;` |
| `vhcsrWait` | 22 | `extern HCURSOR vhcsrWait;` |
| `vcxFont` | 23 | `extern int vcxFont;` |
| `vcxFontMax` | 24 | `extern int vcxFontMax;` |
| `vcyFont` | 25 | `extern int vcyFont;` |
| `vcyDescent` | 26 | `extern int vcyDescent;` |
| `vcyExtLead` | 27 | `extern int vcyExtLead;` |
| `vcyLineToLine` | 28 | `extern int vcyLineToLine;` |
| `vcxBorder` | 29 | `extern int vcxBorder;` |
| `vcxVScrollBar` | 30 | `extern int vcxVScrollBar;` |
| `vcyBorder` | 31 | `extern int vcyBorder;` |
| `vcxHScrollBar` | 32 | `extern int vcxHScrollBar;` |
| `vcyHScrollBar` | 33 | `extern int vcyHScrollBar;` |
| `vcyWnd1` | 34 | `extern int vcyWnd1;` |
| `vcyWnd2A` | 35 | `extern int vcyWnd2A;` |
| `vcyWnd2BTop` | 36 | `extern int vcyWnd2BTop;` |
| `vcyWnd2BBot` | 37 | `extern int vcyWnd2BBot;` |
| `vcyWnd2B` | 38 | `extern int vcyWnd2B;` |
| `vcxWnd1` | 39 | `extern int vcxWnd1;` |
| `vcxWnd2A` | 40 | `extern int vcxWnd2A;` |
| `vcxWnd2B` | 41 | `extern int vcxWnd2B;` |
| `vxcoBell` | 42 | `extern int vxcoBell;` |
| `vcxBell` | 43 | `extern int vcxBell;` |
| `vcyBell` | 44 | `extern int vcyBell;` |
| `vxcoApptTime` | 45 | `extern int vxcoApptTime;` |
| `vxcoAmPm` | 46 | `extern int vxcoAmPm;` |
| `vxcoQdFirst` | 47 | `extern int vxcoQdFirst;` |
| `vxcoQdMax` | 48 | `extern int vxcoQdMax;` |
| `vycoQdFirst` | 49 | `extern int vycoQdFirst;` |
| `vycoQdMax` | 50 | `extern int vycoQdMax;` |
| `vxcoDate` | 51 | `extern int vxcoDate;` |
| `vycoNotesBox` | 52 | `extern int vycoNotesBox;` |
| `vxcoWnd2C` | 53 | `extern int vxcoWnd2C;` |
| `vycoWnd2C` | 54 | `extern int vycoWnd2C;` |
| `vcln` | 55 | `extern int vcln;` |
| `vlnLast` | 56 | `extern int vlnLast;` |
| `vtld` | 57 | `extern LD vtld [];` |
| `vhwnd0` | 58 | `extern HWND vhwnd0;` |
| `vhwnd1` | 59 | `extern HWND vhwnd1;` |
| `vhwnd2A` | 60 | `extern HWND vhwnd2A;` |
| `vhwnd2B` | 61 | `extern HWND vhwnd2B;` |
| `vhwnd2C` | 62 | `extern HWND vhwnd2C;` |
| `vhwnd3` | 63 | `extern HWND vhwnd3;` |
| `vhScrollWnd` | 65 | `extern HWND vhScrollWnd;` |
| `vd3Cur` | 67 | `extern D3 vd3Cur;` |
| `vftCur` | 68 | `extern FT vftCur;` |
| `vcMinEarlyRing` | 69 | `extern WORD vcMinEarlyRing;` |
| `vfSound` | 70 | `extern BOOL vfSound;` |
| `vfHour24` | 71 | `extern BOOL vfHour24;` |
| `vmdInterval` | 72 | `extern int vmdInterval;` |
| `vcMinInterval` | 73 | `extern int vcMinInterval;` |
| `vtmStart` | 74 | `extern TM vtmStart;` |
| `vrglpfnDialog` | 75 | `extern FARPROC vrglpfnDialog [];` |
| `lpfnMark` | 76 | `extern FARPROC lpfnMark;` |
| `vlnCur` | 77 | `extern int vlnCur;` |
| `vftAlarmNext` | 78 | `extern FT vftAlarmNext;` |
| `vftAlarmFirst` | 79 | `extern FT vftAlarmFirst;` |
| `vfFlashing` | 80 | `extern BOOL vfFlashing;` |
| `vcAlarmBeeps` | 81 | `extern int vcAlarmBeeps;` |
| `vfInsert` | 82 | `extern BOOL vfInsert;` |
| `vtmSpecial` | 83 | `extern TM vtmSpecial;` |
| `vfNoGrabFocus` | 84 | `extern BOOL vfNoGrabFocus;` |
| `vhAccel` | 85 | `extern HANDLE vhAccel;` |
| `vhwndDialog` | 86 | `extern HWND vhwndDialog;` |
| `vfMustSyncAlarm` | 87 | `extern BOOL vfMustSyncAlarm;` |
| `viLeftMarginLen` | 88 | `extern int viLeftMarginLen;` |
| `viRightMarginLen` | 89 | `extern int viRightMarginLen;` |
| `viTopMarginLen` | 90 | `extern int viTopMarginLen;` |
| `viBotMarginLen` | 91 | `extern int viBotMarginLen;` |
| `viCurrentPage` | 92 | `extern int viCurrentPage;` |
| `viAMorPM` | 93 | `extern int viAMorPM;` |
| `chPageText` | 94 | `extern char chPageText[6][PT_LEN];` |
| `szDec` | 95 | `extern char szDec[5];` |
| `szPrinter` | 96 | `extern char szPrinter[128];` |
| `bPrinterSetupDone` | 97 | `extern BOOL bPrinterSetupDone;` |
| `vOFN` | 98 | `extern OPENFILENAME vOFN;` |
| `vPD` | 99 | `extern PRINTDLG vPD;` |
| `vFilterIndex` | 100 | `extern int vFilterIndex;` |
| `vHlpMsg` | 101 | `extern int vHlpMsg;` |
| `vrgsz` | 107 | `extern char *vrgsz [];` |
| `vd3Sel` | 108 | `extern D3 vd3Sel;` |
| `vwDaySticky` | 109 | `extern WORD vwDaySticky;` |
| `vrgbMonth` | 110 | `extern int vrgbMonth [];` |
| `vcDaysMonth` | 111 | `extern int vcDaysMonth;` |
| `vcWeeksMonth` | 112 | `extern int vcWeeksMonth;` |
| `vwWeekdayFirst` | 113 | `extern WORD vwWeekdayFirst;` |
| `vrgxcoGrid` | 114 | `extern int vrgxcoGrid [];` |
| `vrgycoGrid` | 115 | `extern int vrgycoGrid [];` |
| `votqrPrev` | 116 | `extern WORD votqrPrev;` |
| `votqrCur` | 117 | `extern WORD votqrCur;` |
| `votqrNext` | 118 | `extern WORD votqrNext;` |
| `vidrCur` | 119 | `extern int vidrCur;` |
| `vrghlmDr` | 120 | `extern LOCALHANDLE vrghlmDr [];` |
| `vhlmTdd` | 121 | `extern LOCALHANDLE vhlmTdd;` |
| `vcddAllocated` | 122 | `extern int vcddAllocated;` |
| `vcddUsed` | 123 | `extern int vcddUsed;` |
| `vdtFrom` | 124 | `extern DT vdtFrom;` |
| `vd3To` | 125 | `extern D3 vd3To;` |
| `vdtTo` | 126 | `extern DT vdtTo;` |
| `vitddFirst` | 127 | `extern int vitddFirst;` |
| `vitddMax` | 128 | `extern int vitddMax;` |
| `vhwndFocus` | 129 | `extern HWND vhwndFocus;` |
| `hFile` | 130 | `extern int hFile [];` |
| `OFStruct` | 131 | `extern OFSTRUCT OFStruct [];` |
| `vfChangeFile` | 132 | `extern BOOL vfChangeFile;` |
| `vobkEODChange` | 133 | `extern int vobkEODChange;` |
| `vszFileSpec` | 134 | `extern char vszFileSpec [];` |
| `vfOriginalFile` | 135 | `extern BOOL vfOriginalFile;` |
| `vobkEODNew` | 136 | `extern int vobkEODNew;` |
| `vfDirty` | 137 | `extern BOOL vfDirty;` |
| `vrgbMagic` | 138 | `extern BYTE vrgbMagic [];` |
| `vhDCMemory` | 139 | `extern HDC vhDCMemory;` |
| `vhbmLeftArrow` | 140 | `extern HBITMAP vhbmLeftArrow;` |
| `vhbmRightArrow` | 141 | `extern HBITMAP vhbmRightArrow;` |
| `vhbmBell` | 142 | `extern HBITMAP vhbmBell;` |
| `vxcoLeftArrowFirst` | 143 | `extern int vxcoLeftArrowFirst;` |
| `vxcoLeftArrowMax` | 144 | `extern int vxcoLeftArrowMax;` |
| `vxcoRightArrowFirst` | 145 | `extern int vxcoRightArrowFirst;` |
| `vxcoRightArrowMax` | 146 | `extern int vxcoRightArrowMax;` |
| `wMerge` | 147 | `extern unsigned wMerge;` |
| `vmScrollPos` | 149 | `extern int vmScrollPos;` |
| `vmScrollInc` | 150 | `extern int vmScrollInc;` |
| `vmScrollMax` | 151 | `extern int vmScrollMax;` |
| `hmScrollPos` | 152 | `extern int hmScrollPos;` |
| `hmScrollMax` | 153 | `extern int hmScrollMax;` |
| `hmScrollInc` | 154 | `extern int hmScrollInc;` |
| `viMarkSymbol` | 155 | `extern int viMarkSymbol;` |
| `vfOpenFileReadOnly` | 156 | `extern BOOL vfOpenFileReadOnly;` |
| `vszFilterSpec` | 157 | `extern char vszFilterSpec [];` |
| `vszCustFilterSpec` | 158 | `extern char vszCustFilterSpec [];` |
| `szLastDir` | 159 | `extern char szLastDir[];` |
| `PASCAL` | 166 | `VOID PASCAL` |
| `PASCAL` | 175 | `VOID PASCAL` |
| `CopySz` | 178 | `char * PASCAL CopySz (char *, char *);` |
| `PASCAL` | 179 | `VOID PASCAL` |
| `WordToASCII` | 182 | `char * PASCAL WordToASCII (WORD, char *, BOOL);` |
| `PASCAL` | 198 | `HDC PASCAL` |
| `PASCAL` | 216 | `DT PASCAL` |
| `PASCAL` | 225 | `VOID PASCAL` |
| `PASCAL` | 246 | `VOID PASCAL` |
| `PASCAL` | 247 | `VOID PASCAL` |
| `PASCAL` | 251 | `VOID PASCAL` |
| `FAR` | 306 | `BOOL FAR` |
| `FAR` | 307 | `BOOL FAR` |
| `PASCAL` | 317 | `BOOL PASCAL` |
| `PchFileName` | 352 | `char * PASCAL PchFileName (char *);` |
| `PASCAL` | 370 | `VOID PASCAL` |
| `FAR` | 371 | `BOOL FAR` |
| `PASCAL` | 372 | `VOID PASCAL` |
| `PASCAL` | 375 | `VOID PASCAL` |
| `FAR` | 386 | `BOOL FAR` |
| `FAR` | 387 | `VOID FAR` |
| `FAR` | 396 | `int FAR` |
| `FAR` | 397 | `int FAR` |
| `PASCAL` | 403 | `BOOL PASCAL` |
| `FAR` | 413 | `BOOL FAR` |
| `FAR` | 414 | `VOID FAR` |
| `FAR` | 415 | `VOID FAR` |
| `FAR` | 416 | `VOID FAR` |
| `FAR` | 417 | `int FAR` |
| `PASCAL` | 421 | `VOID PASCAL` |
| `PASCAL` | 425 | `LONG PASCAL` |
| `far` | 430 | `int far` |
| `PASCAL` | 436 | `int PASCAL` |
| `PASCAL` | 439 | `BOOL PASCAL` |
| `PASCAL` | 440 | `void PASCAL` |
| `PASCAL` | 441 | `int PASCAL` |
| `PASCAL` | 442 | `VOID PASCAL` |
| `PASCAL` | 443 | `char * PASCAL` |
| `PASCAL` | 444 | `char * PASCAL` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.

| Macro | Line | Replacement |
| --- | --- | --- |
| `PT_LEN` | 10 | `50 /* Maximum of Page Setup strings in dialog. */` |
