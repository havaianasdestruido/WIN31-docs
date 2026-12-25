---
title: "SCIDISP.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALC/SCIDISP.C in the calc module of WIN31-docs: 262 lines, C (tree-sitter), documenting 1 function definitions and prototypes with"
keywords: ["SCIDISP.C", "calc", "C", "WIN31-docs"]
slug: "/files/calc/win31-apps-calc-scidisp-c"
sidebar_label: "SCIDISP.C"
---

# `WIN31/APPS/CALC/SCIDISP.C`

No file-header comment was detected in WIN31/APPS/CALC/SCIDISP.C.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 262 |
| Parse method | tree-sitter |
| Degraded parse | no |
| Source | [WIN31/APPS/CALC/SCIDISP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDISP.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [DisplayNum](/functions/calc/displaynum) | function | 70–262 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `fpNum` | 42 | `extern double fpNum;` |
| `nTempCom` | 43 | `extern short nTempCom, nRadix, nCalc;` |
| `bDecp` | 44 | `extern BOOL bDecp, bFE, bError;` |
| `hgWnd` | 45 | `extern HWND hgWnd;` |
| `szfpNum` | 46 | `extern char szfpNum[50], szDec[5];` |
| `dwChop` | 47 | `extern DWORD dwChop;` |
| `nNumZeros` | 50 | `short nNumZeros ;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.

| Macro | Line | Replacement |
| --- | --- | --- |
| `DIGITS` | 62 | `13 /* Significant digits used. */` |
| `ROUNDER` | 63 | `5e-15` |
| `SIGDEC` | 64 | `1e-13` |
| `MAXNEX` | 65 | `1e+13` |
