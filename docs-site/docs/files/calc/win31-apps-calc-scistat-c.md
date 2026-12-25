---
title: "SCISTAT.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALC/SCISTAT.C in the calc module of WIN31-docs: 401 lines, C (tree-sitter), documenting 6 function definitions and prototypes with"
keywords: ["SCISTAT.C", "calc", "C", "WIN31-docs"]
slug: "/files/calc/win31-apps-calc-scistat-c"
sidebar_label: "SCISTAT.C"
---

# `WIN31/APPS/CALC/SCISTAT.C`

No file-header comment was detected in WIN31/APPS/CALC/SCISTAT.C.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 401 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [SetStat](/functions/calc/setstat) | function | 55–89 |
| [StatBoxProc](/functions/calc/statboxproc) | function | 95–206 |
| [StatFunctions](/functions/calc/statfunctions) | function | 212–356 |
| [SetNumDisplay](/functions/calc/setnumdisplay) | function | 361–368 |
| [StatAlloc](/functions/calc/statalloc) | function | 372–387 |
| [StatError](/functions/calc/staterror) | function | 390–401 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `fpNum` | 37 | `extern double fpNum;` |
| `hgWnd` | 38 | `extern HWND hgWnd, hStatBox, hListBox, hEdit;` |
| `bInv` | 39 | `extern BOOL bInv;` |
| `szfpNum` | 40 | `extern char szfpNum[50], szBlank[6], *rgpsz[CSTRINGS];` |
| `hInst` | 41 | `extern HANDLE hInst;` |
| `nTempCom` | 42 | `extern short nTempCom;` |
| `nInitShowWindow` | 43 | `extern short nInitShowWindow;` |
| `hgMem` | 45 | `GLOBALHANDLE hgMem, hMem;` |
| `bFocus` | 46 | `BOOL bFocus=TRUE;` |
| `lStatNum` | 47 | `LONG lStatNum=0, /* Number of data. */ lReAllocCount;` |
| `lpfpStatNum` | 49 | `double FAR * lpfpStatNum, /* Holding place for stat data. */ FAR * lTemp;` |
| `FAR` | 55 | `void FAR` |
| `FAR` | 95 | `BOOL FAR` |
| `FAR` | 212 | `void FAR` |
| `lTemp` | 50 | `FAR * lTemp; /* Temp pointer for some arithmetic. */` |
| `hStatBox` | 96 | `HWND hStatBox;` |
| `iMessage` | 97 | `unsigned iMessage;` |
| `wParam` | 98 | `WORD wParam;` |
| `lParam` | 99 | `LONG lParam;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.

| Macro | Line | Replacement |
| --- | --- | --- |
| `GMEMCHUNK` | 35 | `96L /* Amount of memory to allocate at a time. */` |
