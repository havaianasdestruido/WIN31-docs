---
title: "CALDATA.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALDATA.C in the calendar module of WIN31-docs: 262 lines, C (tree-sitter), documenting 0 function definitions and prototypes"
keywords: ["CALDATA.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-caldata-c"
sidebar_label: "CALDATA.C"
---

# `WIN31/APPS/CALENDAR/CALDATA.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 262 |
| Parse method | tree-sitter |
| Degraded parse | no |
| Source | [WIN31/APPS/CALENDAR/CALDATA.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDATA.C) |

## Functions and prototypes

No functions were detected in this file.

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `fInitComplete` | 31 | `BYTE fInitComplete = FALSE;` |
| `vrgcDaysMonth` | 33 | `BYTE vrgcDaysMonth [12] = \{31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31\};` |
| `vfDayMode` | 36 | `BOOL vfDayMode = FALSE;` |
| `vhInstance` | 42 | `HANDLE vhInstance;` |
| `vhbrBorder` | 44 | `HBRUSH vhbrBorder = 0;` |
| `vhbrBackMain` | 47 | `HBRUSH vhbrBackMain = 0;` |
| `vhbrBackSub` | 50 | `HBRUSH vhbrBackSub = 0;` |
| `vhcsrArrow` | 54 | `HCURSOR vhcsrArrow;` |
| `vhcsrIbeam` | 55 | `HCURSOR vhcsrIbeam;` |
| `vhcsrWait` | 56 | `HCURSOR vhcsrWait;` |
| `vcxFont` | 58 | `int vcxFont;` |
| `vcxFontMax` | 59 | `int vcxFontMax;` |
| `vcyFont` | 60 | `int vcyFont;` |
| `vcyDescent` | 61 | `int vcyDescent;` |
| `vcyExtLead` | 62 | `int vcyExtLead;` |
| `vcyLineToLine` | 68 | `int vcyLineToLine;` |
| `vcxBorder` | 72 | `int vcxBorder;` |
| `vcxVScrollBar` | 73 | `int vcxVScrollBar;` |
| `vcyBorder` | 74 | `int vcyBorder;` |
| `vcxHScrollBar` | 75 | `int vcxHScrollBar;` |
| `vcyHScrollBar` | 76 | `int vcyHScrollBar;` |
| `vcyWnd1` | 81 | `int vcyWnd1;` |
| `vcyWnd2A` | 82 | `int vcyWnd2A;` |
| `vcyWnd2BTop` | 83 | `int vcyWnd2BTop;` |
| `vcyWnd2BBot` | 84 | `int vcyWnd2BBot;` |
| `vcyWnd2B` | 85 | `int vcyWnd2B;` |
| `vcxWnd1` | 90 | `int vcxWnd1;` |
| `vcxWnd2A` | 91 | `int vcxWnd2A;` |
| `vcxWnd2B` | 92 | `int vcxWnd2B;` |
| `vxcoBell` | 94 | `int vxcoBell;` |
| `vcxBell` | 95 | `int vcxBell;` |
| `vcyBell` | 96 | `int vcyBell;` |
| `vxcoApptTime` | 97 | `int vxcoApptTime;` |
| `vxcoAmPm` | 98 | `int vxcoAmPm;` |
| `vxcoQdFirst` | 101 | `int vxcoQdFirst;` |
| `vxcoQdMax` | 102 | `int vxcoQdMax;` |
| `vycoQdFirst` | 103 | `int vycoQdFirst;` |
| `vycoQdMax` | 104 | `int vycoQdMax;` |
| `vxcoDate` | 106 | `int vxcoDate;` |
| `vycoNotesBox` | 113 | `int vycoNotesBox;` |
| `vxcoWnd2C` | 116 | `int vxcoWnd2C;` |
| `vycoWnd2C` | 117 | `int vycoWnd2C;` |
| `vcln` | 119 | `int vcln;` |
| `vlnLast` | 122 | `int vlnLast;` |
| `vtld` | 124 | `LD vtld [25];` |
| `vhwnd0` | 126 | `HWND vhwnd0;` |
| `vhwnd1` | 127 | `HWND vhwnd1;` |
| `vhwnd2A` | 128 | `HWND vhwnd2A;` |
| `vhwnd2B` | 129 | `HWND vhwnd2B;` |
| `vhwnd2C` | 130 | `HWND vhwnd2C;` |
| `vhwnd3` | 131 | `HWND vhwnd3;` |
| `hEditHide` | 132 | `HWND hEditHide;` |
| `vhScrollWnd` | 134 | `HWND vhScrollWnd;` |
| `vd3Cur` | 137 | `D3 vd3Cur;` |
| `vftCur` | 138 | `FT vftCur;` |
| `vcMinEarlyRing` | 142 | `WORD vcMinEarlyRing;` |
| `vfSound` | 143 | `BOOL vfSound;` |
| `vfHour24` | 144 | `BOOL vfHour24;` |
| `vmdInterval` | 147 | `int vmdInterval;` |
| `viMarkSymbol` | 152 | `int viMarkSymbol = 0;` |
| `vfOpenFileReadOnly` | 153 | `BOOL vfOpenFileReadOnly = FALSE;` |
| `vcMinInterval` | 155 | `int vcMinInterval;` |
| `vtmStart` | 156 | `TM vtmStart;` |
| `vrglpfnDialog` | 158 | `FARPROC vrglpfnDialog [CIDD] = \{ 0, /* FnSaveAs, removed by L.Raman 12/12/90 (common dlg. support) */ FnPrint, FnRemove, FnDate, FnControls, FnSpecialTime, FnDa` |
| `lpfnMark` | 172 | `FARPROC lpfnMark;` |
| `vlnCur` | 174 | `int vlnCur;` |
| `vftAlarmNext` | 176 | `FT vftAlarmNext;` |
| `vftAlarmFirst` | 179 | `FT vftAlarmFirst;` |
| `vfFlashing` | 183 | `BOOL vfFlashing = FALSE;` |
| `vcAlarmBeeps` | 187 | `int vcAlarmBeeps = 0;` |
| `vfInsert` | 191 | `BOOL vfInsert;` |
| `vtmSpecial` | 194 | `TM vtmSpecial;` |
| `vfNoGrabFocus` | 198 | `BOOL vfNoGrabFocus;` |
| `vhAccel` | 206 | `HANDLE vhAccel;` |
| `viAMorPM` | 207 | `int viAMorPM = IDCN_AM;` |
| `vhwndDialog` | 226 | `HWND vhwndDialog = (HWND)NULL;` |
| `vfMustSyncAlarm` | 232 | `BOOL vfMustSyncAlarm = FALSE;` |
| `chPageText` | 236 | `char chPageText[6][PT_LEN];` |
| `szDec` | 237 | `char szDec[5];` |
| `szPrinter` | 238 | `char szPrinter[128];` |
| `szComma` | 239 | `char szComma[] = ",";` |
| `bPrinterSetupDone` | 240 | `BOOL bPrinterSetupDone=FALSE;` |
| `viLeftMarginLen` | 242 | `int viLeftMarginLen;` |
| `viRightMarginLen` | 243 | `int viRightMarginLen;` |
| `viTopMarginLen` | 244 | `int viTopMarginLen;` |
| `viBotMarginLen` | 245 | `int viBotMarginLen;` |
| `viCurrentPage` | 247 | `int viCurrentPage = 0;` |
| `vOFN` | 249 | `OPENFILENAME vOFN;` |
| `vFilterIndex` | 252 | `int vFilterIndex = 1;` |
| `vPD` | 255 | `PRINTDLG vPD;` |
| `vHlpMsg` | 256 | `int vHlpMsg;` |
| `cchTimeMaxDBCS` | 261 | `int cchTimeMaxDBCS;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
