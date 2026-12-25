---
title: "CDLGOPEN.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CDLGOPEN.C in the calendar module of WIN31-docs: 556 lines, C (tree-sitter), documenting 7 function definitions and prototypes"
keywords: ["CDLGOPEN.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-cdlgopen-c"
sidebar_label: "CDLGOPEN.C"
---

# `WIN31/APPS/CALENDAR/CDLGOPEN.C`

** This file contains routines required to display a standard open dialog box. Apps can directly link to object file or modify this source for slightly different dialog box. Note - in order to use these routines, the application must export DlgfnOpen(). Also, an app that uses these routines must be running ss=ds, since they use near pointers into stack.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 556 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| `cDlgAddCorrectExtension` | prototype | 40–40 |
| [cDlgOpen](/functions/calendar/cdlgopen) | function | 84–112 |
| [cDlgfnOpen](/functions/calendar/cdlgfnopen) | function | 116–310 |
| [cDlgCheckOkEnable](/functions/calendar/cdlgcheckokenable) | function | 315–323 |
| [cDlgAddCorrectExtension](/functions/calendar/cdlgaddcorrectextension) | function | 327–369 |
| [cDlgCheckFilename](/functions/calendar/cdlgcheckfilename) | function | 373–505 |
| [cIsChLegal](/functions/calendar/cischlegal) | function | 509–532 |
| [cFSearchSpec](/functions/calendar/cfsearchspec) | function | 536–551 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `szLastDir` | 21 | `char szLastDir[120];` |
| `idEditSave` | 23 | `int idEditSave;` |
| `idListboxSave` | 24 | `int idListboxSave;` |
| `idPathSave` | 25 | `int idPathSave;` |
| `szExtSave` | 26 | `char * szExtSave;` |
| `szFileNameSave` | 27 | `char * szFileNameSave;` |
| `pfpSave` | 28 | `int *pfpSave;` |
| `rgbOpenSave` | 29 | `OFSTRUCT * rgbOpenSave;` |
| `cbRootNameMax` | 30 | `int cbRootNameMax;` |
| `rgchNg` | 32 | `char rgchNg[CCHNG] = \{'"', '\\\\', '/', '[', ']', ':', '\|', '\<', '\>', '+', '=', ';', ',', ' ', 0\};` |
| `far` | 116 | `int far` |
| `ss` | 7 | `be running ss=ds, since they use near pointers into stack.` |
| `hInstance` | 86 | `HANDLE hInstance;` |
| `hwndParent` | 87 | `HWND hwndParent;` |
| `szExtIn` | 89 | `char *szExtIn;` |
| `cbFileNameMaxIn` | 90 | `int cbFileNameMaxIn;` |
| `szFileNameIn` | 91 | `char *szFileNameIn;` |
| `rgbOpenIn` | 92 | `OFSTRUCT * rgbOpenIn;` |
| `pfp` | 93 | `int *pfp;` |
| `hwnd` | 117 | `HWND hwnd;` |
| `msg` | 118 | `unsigned msg;` |
| `wParam` | 119 | `WORD wParam;` |
| `lParam` | 120 | `LONG lParam;` |
| `hwnd` | 316 | `HWND hwnd;` |
| `idEdit` | 317 | `int idEdit;` |
| `message` | 318 | `unsigned message;` |
| `pch` | 374 | `register char *pch;` |
| `cchFN` | 384 | `int cchFN;` |
| `cchT` | 385 | `register int cchT;` |
| `pchIn` | 386 | `char *pchIn;` |
| `pchFirst` | 387 | `char *pchFirst;` |
| `pchSave` | 388 | `char *pchSave;` |
| `s` | 389 | `int s;` |
| `fBackSlash` | 390 | `BOOL fBackSlash;` |
| `TRUE` | 504 | `return TRUE;` |
| `pch` | 512 | `register char *pch = rgchNg;` |
| `ich` | 513 | `register int ich = 0;` |
| `FALSE` | 516 | `return FALSE;` |
| `FALSE` | 550 | `return FALSE;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.

| Macro | Line | Replacement |
| --- | --- | --- |
| `ATTRDIRLIST` | 15 | `0xC010 /* include directories and drives in listbox */` |
| `ATTRFILELIST` | 16 | `0x0000` |
| `ID_LISTBOX` | 17 | `10` |
| `ID_EDIT` | 18 | `11` |
| `CBEXTMAX` | 19 | `6 /* Number of bytes in "\\*.txt" */` |
| `CCHNG` | 31 | `15` |
