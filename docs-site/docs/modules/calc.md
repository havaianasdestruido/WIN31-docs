---
title: "calc module · WIN31-docs"
description: "The calc module of WIN31-docs documents 14 source files and 30 function definitions plus prototypes, with callers, callees, signatures and full source for"
keywords: ["calc", "WIN31-docs", "Windows 3.1"]
slug: "/modules/calc"
sidebar_label: "calc"
---

# Module `calc`

This module is generated from the source under the calc directory. Function definitions found: 30; prototypes: 31; files: 14.

## Files

| File | Functions |
| --- | --- |
| [WIN31/APPS/CALC/SCICALC.H](/files/calc/win31-apps-calc-scicalc-h) | 30 |
| [WIN31/APPS/CALC/SCICOMM.C](/files/calc/win31-apps-calc-scicomm-c) | 1 |
| [WIN31/APPS/CALC/SCIDISP.C](/files/calc/win31-apps-calc-scidisp-c) | 1 |
| [WIN31/APPS/CALC/SCIDRAW.C](/files/calc/win31-apps-calc-scidraw-c) | 2 |
| [WIN31/APPS/CALC/SCIEXP.C](/files/calc/win31-apps-calc-sciexp-c) | 1 |
| [WIN31/APPS/CALC/SCIFIN.C](/files/calc/win31-apps-calc-scifin-c) | 5 |
| [WIN31/APPS/CALC/SCIFUNC.C](/files/calc/win31-apps-calc-scifunc-c) | 5 |
| [WIN31/APPS/CALC/SCIKEYS.C](/files/calc/win31-apps-calc-scikeys-c) | 1 |
| [WIN31/APPS/CALC/SCIMAIN.C](/files/calc/win31-apps-calc-scimain-c) | 3 |
| [WIN31/APPS/CALC/SCIMENU.C](/files/calc/win31-apps-calc-scimenu-c) | 2 |
| [WIN31/APPS/CALC/SCIOPER.C](/files/calc/win31-apps-calc-scioper-c) | 1 |
| [WIN31/APPS/CALC/SCIPROC.C](/files/calc/win31-apps-calc-sciproc-c) | 1 |
| [WIN31/APPS/CALC/SCISET.C](/files/calc/win31-apps-calc-sciset-c) | 2 |
| [WIN31/APPS/CALC/SCISTAT.C](/files/calc/win31-apps-calc-scistat-c) | 6 |

## Functions

- `CalcWndProc` — `#define XV tmx/4 /* Some quickie definitions to save typing tmx/4 and */ #define YV tmy/8 /* tmy/8 everywhere. Converts dialog box coordinates */ /* to client coordinates. tmx/tmy from GetTextMetrics. */ /* Function prototypes. */ /* Exports. */ long FAR PASCAL CalcWndProc (HWND, unsigned, WORD, LONG)` (WIN31/APPS/CALC/SCICALC.H:217)
- `CalcWndProc` — `long FAR PASCAL CalcWndProc (HWND, unsigned, WORD, LONG)` (WIN31/APPS/CALC/SCICALC.H:225)
- [Config](/functions/calc/config) — `PASCAL Config (HWND, unsigned, WORD, LONG)` (WIN31/APPS/CALC/SCICALC.H:226)
- `StatBoxProc` — `PASCAL StatBoxProc (HWND, unsigned, WORD, LONG)` (WIN31/APPS/CALC/SCICALC.H:227)
- `DisplayError` — `PASCAL DisplayError (short)` (WIN31/APPS/CALC/SCICALC.H:230)
- `EnableToggles` — `PASCAL EnableToggles(BOOL bEnable)` (WIN31/APPS/CALC/SCICALC.H:231)
- `InitSciCalc` — `PASCAL InitSciCalc (BOOL)` (WIN31/APPS/CALC/SCICALC.H:232)
- `MenuFunctions` — `PASCAL MenuFunctions(WORD)` (WIN31/APPS/CALC/SCICALC.H:233)
- `SciCalcFunctions` — `PASCAL SciCalcFunctions (WORD)` (WIN31/APPS/CALC/SCICALC.H:234)
- `SetStat` — `PASCAL SetStat (BOOL)` (WIN31/APPS/CALC/SCICALC.H:235)
- `StatFunctions` — `PASCAL StatFunctions (WORD)` (WIN31/APPS/CALC/SCICALC.H:236)
- `DisplayNum` — `void DisplayNum (void)` (WIN31/APPS/CALC/SCICALC.H:238)
- [BoxPaint](/functions/calc/boxpaint) — `void NEAR BoxPaint (HWND)` (WIN31/APPS/CALC/SCICALC.H:241)
- [ColorInit](/functions/calc/colorinit) — `void NEAR ColorInit (DWORD)` (WIN31/APPS/CALC/SCICALC.H:242)
- `DoOperation` — `double NEAR DoOperation (short, double)` (WIN31/APPS/CALC/SCICALC.H:243)
- `DrawTheStupidThing` — `void NEAR DrawTheStupidThing(void)` (WIN31/APPS/CALC/SCICALC.H:244)
- `FlipThePuppy` — `void NEAR FlipThePuppy(WORD)` (WIN31/APPS/CALC/SCICALC.H:245)
- `GetKey` — `short NEAR GetKey(WORD, WORD)` (WIN31/APPS/CALC/SCICALC.H:246)
- `ProcessCommands` — `void NEAR ProcessCommands(WORD)` (WIN31/APPS/CALC/SCICALC.H:248)
- `SetBox` — `void NEAR SetBox (WORD, BOOL)` (WIN31/APPS/CALC/SCICALC.H:249)
- `SetNumDisplay` — `void NEAR SetNumDisplay(LONG)` (WIN31/APPS/CALC/SCICALC.H:250)
- `SetRadix` — `void NEAR SetRadix (WORD)` (WIN31/APPS/CALC/SCICALC.H:251)
- `ShowExponent` — `BOOL NEAR ShowExponent (short)` (WIN31/APPS/CALC/SCICALC.H:252)
- `StatAlloc` — `long NEAR StatAlloc (WORD, DWORD)` (WIN31/APPS/CALC/SCICALC.H:253)
- `StatError` — `void NEAR StatError (void)` (WIN31/APPS/CALC/SCICALC.H:254)
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)` (WIN31/APPS/CALC/SCICALC.H:259)
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)` (WIN31/APPS/CALC/SCICALC.H:260)
- [lstrcat](/functions/calc/lstrcat) — `PASCAL lstrcat (LPSTR, LPSTR)` (WIN31/APPS/CALC/SCICALC.H:261)
- [lstrcmp](/functions/calc/lstrcmp) — `PASCAL lstrcmp (LPSTR, LPSTR)` (WIN31/APPS/CALC/SCICALC.H:262)
- [OutputDebugString](/functions/calc/outputdebugstring) — `PASCAL OutputDebugString(LPSTR)` (WIN31/APPS/CALC/SCICALC.H:264)
- [ProcessCommands](/functions/calc/processcommands) — `void NEAR ProcessCommands(wParam) WORD wParam;` (WIN31/APPS/CALC/SCICOMM.C:85)
- [DisplayNum](/functions/calc/displaynum) — `void DisplayNum ()` (WIN31/APPS/CALC/SCIDISP.C:70)
- [FlipThePuppy](/functions/calc/flipthepuppy) — `void NEAR FlipThePuppy(WORD nID)` (WIN31/APPS/CALC/SCIDRAW.C:30)
- [DrawTheStupidThing](/functions/calc/drawthestupidthing) — `void NEAR DrawTheStupidThing(void)` (WIN31/APPS/CALC/SCIDRAW.C:87)
- [ShowExponent](/functions/calc/showexponent) — `BOOL NEAR ShowExponent (short nDigit)` (WIN31/APPS/CALC/SCIEXP.C:34)
- [InitForms](/functions/calc/initforms) — `void FAR PASCAL InitForms (void)` (WIN31/APPS/CALC/SCIFIN.C:31)
- [DrawFinButtons](/functions/calc/drawfinbuttons) — `void FAR PASCAL DrawFinButtons (HDC hDC)` (WIN31/APPS/CALC/SCIFIN.C:89)
- [SetFinText](/functions/calc/setfintext) — `void FAR PASCAL SetFinText (void)` (WIN31/APPS/CALC/SCIFIN.C:131)
- [SetFinComment](/functions/calc/setfincomment) — `void FAR PASCAL SetFinComment (int nComment)` (WIN31/APPS/CALC/SCIFIN.C:228)
- [FinFunctions](/functions/calc/finfunctions) — `void FAR PASCAL FinFunctions (WORD wParam)` (WIN31/APPS/CALC/SCIFIN.C:299)
- [SciCalcFunctions](/functions/calc/scicalcfunctions) — `void FAR PASCAL SciCalcFunctions (WORD wOp)` (WIN31/APPS/CALC/SCIFUNC.C:52)
- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)` (WIN31/APPS/CALC/SCIFUNC.C:272)
- [matherr](/functions/calc/matherr) — `int matherr(x) struct exception *x;` (WIN31/APPS/CALC/SCIFUNC.C:291)
- [SignalHandler](/functions/calc/signalhandler) — `void FAR cdecl SignalHandler ( iType, iCode) int iType, iCode ;` (WIN31/APPS/CALC/SCIFUNC.C:306)
- [EnableToggles](/functions/calc/enabletoggles) — `void FAR PASCAL EnableToggles(BOOL bEnable)` (WIN31/APPS/CALC/SCIFUNC.C:333)
- [GetKey](/functions/calc/getkey) — `short NEAR GetKey(WORD x, WORD y)` (WIN31/APPS/CALC/SCIKEYS.C:27)
- `SignalHandler` — `cdecl SignalHandler (int,int)` (WIN31/APPS/CALC/SCIMAIN.C:205)
- [WinMain](/functions/calc/winmain) — `int PASCAL WinMain (hInstance, hPrevInstance, lpszCmdLine, nCmdShow) HANDLE hInstance, hPrevInstance; LPSTR lpszCmdLine; int nCmdShow;` (WIN31/APPS/CALC/SCIMAIN.C:228)
- [InitSciCalc](/functions/calc/initscicalc) — `void FAR PASCAL InitSciCalc (BOOL bViewChange)` (WIN31/APPS/CALC/SCIMAIN.C:347)
- [MemErrorMessage](/functions/calc/memerrormessage) — `void NEAR PASCAL MemErrorMessage(void)` (WIN31/APPS/CALC/SCIMENU.C:41)
- [MenuFunctions](/functions/calc/menufunctions) — `void FAR PASCAL MenuFunctions(WORD nFunc)` (WIN31/APPS/CALC/SCIMENU.C:47)
- [DoOperation](/functions/calc/dooperation) — `double NEAR DoOperation (short nOperation, double fpx)` (WIN31/APPS/CALC/SCIOPER.C:25)
- [CalcWndProc](/functions/calc/calcwndproc) — `long FAR PASCAL CalcWndProc (hWnd, iMessage, wParam, lParam) HWND hWnd; unsigned iMessage; WORD wParam; LONG lParam;` (WIN31/APPS/CALC/SCIPROC.C:36)
- [SetRadix](/functions/calc/setradix) — `void NEAR SetRadix (WORD wRadix)` (WIN31/APPS/CALC/SCISET.C:28)
- [SetBox](/functions/calc/setbox) — `void NEAR SetBox (WORD id, BOOL bOnOff)` (WIN31/APPS/CALC/SCISET.C:58)
- [SetStat](/functions/calc/setstat) — `void FAR PASCAL SetStat (BOOL bOnOff)` (WIN31/APPS/CALC/SCISTAT.C:55)
- [StatBoxProc](/functions/calc/statboxproc) — `BOOL FAR PASCAL StatBoxProc (hStatBox, iMessage, wParam, lParam) HWND hStatBox; unsigned iMessage; WORD wParam; LONG lParam;` (WIN31/APPS/CALC/SCISTAT.C:95)
- [StatFunctions](/functions/calc/statfunctions) — `void FAR PASCAL StatFunctions (WORD wParam)` (WIN31/APPS/CALC/SCISTAT.C:212)
- [SetNumDisplay](/functions/calc/setnumdisplay) — `void NEAR SetNumDisplay (LONG lNum)` (WIN31/APPS/CALC/SCISTAT.C:361)
- [StatAlloc](/functions/calc/statalloc) — `long NEAR StatAlloc (WORD wType, DWORD dwSize)` (WIN31/APPS/CALC/SCISTAT.C:372)
- [StatError](/functions/calc/staterror) — `void NEAR StatError (void)` (WIN31/APPS/CALC/SCISTAT.C:390)
