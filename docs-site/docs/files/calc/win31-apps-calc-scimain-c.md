---
title: "SCIMAIN.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALC/SCIMAIN.C in the calc module of WIN31-docs: 449 lines, C (tree-sitter), documenting 2 function definitions and prototypes with"
keywords: ["SCIMAIN.C", "calc", "C", "WIN31-docs"]
slug: "/files/calc/win31-apps-calc-scimain-c"
sidebar_label: "SCIMAIN.C"
---

# `WIN31/APPS/CALC/SCIMAIN.C`

No file-header comment was detected in WIN31/APPS/CALC/SCIMAIN.C.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 449 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALC/SCIMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| `SignalHandler` | prototype | 205–205 |
| [WinMain](/functions/calc/winmain) | function | 228–343 |
| [InitSciCalc](/functions/calc/initscicalc) | function | 347–449 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `nCalc` | 27 | `short nCalc=0, /* 0=Scientific, 1=Simple. */ nTrig=0, /* Current Deg/Rad/Grad or Dword/Word/Byte mode.*/ nRadix=10, /* Chars in display and current radix. */ xL` |
| `hgWnd` | 54 | `HWND hgWnd, /* Global handle to main window. */ hEdit, /* Handle to Clipboard I/O edit control. */ hStatBox, /* Global handle to statistics box. */ hListBox;` |
| `hAccel` | 59 | `HANDLE hAccel, /* Accelerator handle. */ hInst;` |
| `hBrushBk` | 62 | `HBRUSH hBrushBk=NULL;` |
| `bHyp` | 64 | `BOOL bHyp=FALSE, /* Hyperbolic on/off flag. */ bInv=FALSE, /* Inverse on/off flag. */ bError=FALSE, /* Error flag. */ bDecp=FALSE, /* Flag for decimal point on/` |
| `fpNum` | 72 | `double fpNum=0.0, /* Currently displayed number used everywhere. */ fpParNum[25], /* Holding array for parenthasis values. */ fpPrecNum[25], /* Holding array fo` |
| `szfpNum` | 85 | `char szfpNum[50]="0.", /* Holding string for current display.*/ szAppName[10]="SciCalc", /* Application name. */ szBack[12]="background", /* WIN.INI special str` |
| `tm` | 95 | `TEXTMETRIC tm;` |
| `rect` | 96 | `RECT rect;` |
| `dwBk` | 100 | `DWORD dwBk = -1, dwChop=-1;` |
| `color` | 106 | `DWORD color[8]=\{RGB(255,0,0), /* Red */ RGB(0,128,128), /* Dark Green. */ RGB(0,0,255), /* Blue */ RGB(0,0,255), /* Yellow--changed to blue. */ RGB(255,0,255),` |
| `rgpsz` | 120 | `char *rgpsz[CSTRINGS];` |
| `keys` | 126 | `KEY keys[NUMKEYS]=\{1,7,2, STAT, 1,7,2, AVE , 1,7,2, SUM , 1,7,2, DEV , 1,7,2, DATA, 1,7,1, FE , 1,7,1, DMS , 1,7,1, SIN , 1,7,1, COS , 1,7,1, TAN , 1,7,7, 40 ,` |
| `FAR` | 205 | `void FAR` |
| `FAR` | 347 | `void FAR` |
| `lpszCmdLine` | 230 | `LPSTR lpszCmdLine;` |
| `nCmdShow` | 231 | `int nCmdShow;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
