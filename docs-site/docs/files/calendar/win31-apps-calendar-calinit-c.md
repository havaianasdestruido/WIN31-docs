---
title: "CALINIT.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALINIT.C in the calendar module of WIN31-docs: 782 lines, C (tree-sitter), documenting 7 function definitions and prototypes"
keywords: ["CALINIT.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-calinit-c"
sidebar_label: "CALINIT.C"
---

# `WIN31/APPS/CALENDAR/CALINIT.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft. ***** calinit.c

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 782 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [ResizeWindow](/functions/calendar/resizewindow) | prototype | 18–18 |
| `ProcessShellOptions` | prototype | 26–27 |
| [DeletePrintHandles](/functions/calendar/deleteprinthandles) | function | 31–38 |
| [CalInit](/functions/calendar/calinit) | function | 41–650 |
| [ProcessShellOptions](/functions/calendar/processshelloptions) | function | 653–714 |
| [AllocDr](/functions/calendar/allocdr) | function | 718–729 |
| [LoadBitmaps](/functions/calendar/loadbitmaps) | function | 736–743 |
| [DeleteBitmaps](/functions/calendar/deletebitmaps) | function | 749–759 |
| [CalTerminate](/functions/calendar/calterminate) | function | 764–782 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `PASCAL` | 18 | `HWND PASCAL` |
| `cchLongDateMax` | 20 | `extern int PASCAL cchLongDateMax;` |
| `cchTimeMax` | 21 | `extern int PASCAL cchTimeMax;` |
| `f24Time` | 22 | `extern BOOL PASCAL f24Time;` |
| `NEAR` | 31 | `void NEAR` |
| `PASCAL` | 41 | `BOOL PASCAL` |
| `hInstance` | 42 | `HANDLE hInstance;` |
| `hPrevInstance` | 43 | `HANDLE hPrevInstance;` |
| `lpszCmdLine` | 44 | `LPSTR lpszCmdLine;` |
| `cmdShow` | 45 | `int cmdShow;` |
| `hInstance` | 737 | `HANDLE hInstance;` |
| `iLevel` | 765 | `int iLevel;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.

| Macro | Line | Replacement |
| --- | --- | --- |
| `GSM` | 24 | `GetSystemMetrics(SM)` |
