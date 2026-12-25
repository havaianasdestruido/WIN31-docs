---
title: "SCIFUNC.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALC/SCIFUNC.C in the calc module of WIN31-docs: 345 lines, C (tree-sitter), documenting 5 function definitions and prototypes with"
keywords: ["SCIFUNC.C", "calc", "C", "WIN31-docs"]
slug: "/files/calc/win31-apps-calc-scifunc-c"
sidebar_label: "SCIFUNC.C"
---

# `WIN31/APPS/CALC/SCIFUNC.C`

No file-header comment was detected in WIN31/APPS/CALC/SCIFUNC.C.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 345 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALC/SCIFUNC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFUNC.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [SciCalcFunctions](/functions/calc/scicalcfunctions) | function | 52–265 |
| [DisplayError](/functions/calc/displayerror) | function | 272–285 |
| [matherr](/functions/calc/matherr) | function | 291–302 |
| [SignalHandler](/functions/calc/signalhandler) | function | 306–330 |
| [EnableToggles](/functions/calc/enabletoggles) | function | 333–345 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `fpNum` | 42 | `extern double fpNum, fpLastNum, fpTrigType[3];` |
| `bDecp` | 43 | `extern BOOL bDecp, bInv, bHyp, bError;` |
| `hgWnd` | 44 | `extern HWND hgWnd;` |
| `nCalc` | 45 | `extern short nCalc, nTrig;` |
| `rgpsz` | 46 | `extern char *rgpsz[CSTRINGS];` |
| `nPendingError` | 47 | `short nPendingError ;` |
| `FAR` | 52 | `void FAR` |
| `FAR` | 272 | `void FAR` |
| `FAR` | 306 | `void FAR` |
| `FAR` | 333 | `void FAR` |
| `x` | 292 | `struct exception *x;` |

## Types and macros

- Structs/classes: `exception`.
- Enums: none detected.
