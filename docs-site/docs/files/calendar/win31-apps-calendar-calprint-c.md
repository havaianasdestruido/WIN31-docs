---
title: "CALPRINT.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALPRINT.C in the calendar module of WIN31-docs: 1223 lines, C (tree-sitter+regex-fallback (merged)), documenting 18 function"
keywords: ["CALPRINT.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-calprint-c"
sidebar_label: "CALPRINT.C"
---

# `WIN31/APPS/CALENDAR/CALPRINT.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 1223 |
| Parse method | tree-sitter+regex-fallback (merged) |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| `TranslateString` | prototype | 30–30 |
| [FnPrint](/functions/calendar/fnprint) | function | 98–137 |
| [Print](/functions/calendar/print) | function | 144–327 |
| [atopix](/functions/calendar/atopix) | function | 336–360 |
| [PrintDate](/functions/calendar/printdate) | function | 370–550 |
| [PrintHeading](/functions/calendar/printheading) | function | 557–585 |
| [PrintBlankLn](/functions/calendar/printblankln) | function | 592–601 |
| [PrintLine](/functions/calendar/printline) | function | 608–632 |
| [PrintHeaderFooter](/functions/calendar/printheaderfooter) | function | 650–670 |
| [TranslateString](/functions/calendar/translatestring) | function | 707–876 |
| [NewPage](/functions/calendar/newpage) | function | 882–894 |
| [BeginPrint](/functions/calendar/beginprint) | function | 902–943 |
| [EndPrint](/functions/calendar/endprint) | function | 950–970 |
| [FnProcAbortPrint](/functions/calendar/fnprocabortprint) | function | 977–994 |
| [FnDlgAbortPrint](/functions/calendar/fndlgabortprint) | function | 1001–1034 |
| [DestroyAbortWnd](/functions/calendar/destroyabortwnd) | function | 1037–1042 |
| [CalPrintAlert](/functions/calendar/calprintalert) | function | 1045–1062 |
| [GetPrinterDC](/functions/calendar/getprinterdc) | function | 1077–1119 |
| [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) | function | 1142–1219 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `PFileInPath` | 31 | `char * PASCAL PFileInPath( char *sz);` |
| `hHeadFoot` | 35 | `HANDLE hHeadFoot=NULL;` |
| `szHeadFoot` | 36 | `LPSTR szHeadFoot;` |
| `xCharPage` | 37 | `short xCharPage, dyHeadFoot;` |
| `dyTop` | 38 | `short dyTop,dyBottom,dxLeft ,dxRight;` |
| `CharPrintWidth` | 39 | `short CharPrintWidth, CharPrintHeight;` |
| `vhDCPrint` | 40 | `HDC vhDCPrint;` |
| `vfAbortPrint` | 41 | `BOOL vfAbortPrint;` |
| `vhwndAbortPrint` | 42 | `HWND vhwndAbortPrint;` |
| `vcyPrintLineToLine` | 44 | `int vcyPrintLineToLine;` |
| `xPrintRes` | 45 | `int xPrintRes, yPrintRes, xPixInch, yPixInch;` |
| `hChars` | 46 | `int hChars;` |
| `vclnPage` | 47 | `int vclnPage;` |
| `nSpace` | 48 | `int nSpace;` |
| `vclnPrinted` | 49 | `int vclnPrinted;` |
| `vclnDate` | 50 | `int vclnDate;` |
| `vlnFooter` | 51 | `int vlnFooter;` |
| `vlnBottom` | 52 | `int vlnBottom;` |
| `vlnTop` | 53 | `int vlnTop;` |
| `vfPrint` | 54 | `BOOL vfPrint;` |
| `szCurDateBuf` | 55 | `char szCurDateBuf[9];` |
| `szcurDptr` | 56 | `char *szcurDptr = szCurDateBuf;` |
| `iCurDateLength` | 57 | `int iCurDateLength ;` |
| `CurDD` | 58 | `DOSDATE CurDD;` |
| `vpchPrintBuf` | 60 | `char *vpchPrintBuf;` |
| `FAR` | 98 | `BOOL FAR` |
| `FAR` | 144 | `VOID FAR` |
| `FAR` | 977 | `int FAR` |
| `FAR` | 1001 | `int FAR` |
| `PASCAL` | 1077 | `int PASCAL` |
| `FAR` | 1142 | `BOOL FAR` |
| `hwnd` | 99 | `HWND hwnd;` |
| `message` | 100 | `unsigned message;` |
| `wParam` | 101 | `WORD wParam;` |
| `lParam` | 102 | `LONG lParam;` |
| `idr` | 371 | `int idr;` |
| `dt` | 372 | `DT dt;` |
| `fPrint` | 373 | `BOOL fPrint;` |
| `dt` | 558 | `DT dt;` |
| `cln` | 593 | `int cln;` |
| `hDC` | 979 | `HDC hDC;` |
| `iReserved` | 980 | `int iReserved;` |
| `hwnd` | 1003 | `HWND hwnd;` |
| `msg` | 1004 | `unsigned msg;` |
| `wParam` | 1005 | `WORD wParam;` |
| `lParam` | 1006 | `LONG lParam;` |
| `iErr` | 1046 | `int iErr;` |
| `lpszPrinter` | 1144 | `LPSTR lpszPrinter;` |

## Types and macros

- Structs/classes: `tm`.
- Enums: none detected.

| Macro | Line | Replacement |
| --- | --- | --- |
| `USECOMMON` | 28 | `1` |
| `CLNHEADING` | 62 | `1` |
| `CLNAFTERHEADING` | 63 | `1` |
| `CLNAFTERAPPOINTMENTS` | 64 | `1` |
| `CLNBETWEENDATES` | 65 | `2` |
| `CCHPRINTBUF` | 79 | `(1 + 1 + CCHTIMESZ + CCHQDMAX + 1 + CCHDATEDISP)` |
