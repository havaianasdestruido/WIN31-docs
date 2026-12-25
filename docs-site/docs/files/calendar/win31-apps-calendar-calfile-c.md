---
title: "CALFILE.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALFILE.C in the calendar module of WIN31-docs: 466 lines, C (tree-sitter), documenting 7 function definitions and prototypes"
keywords: ["CALFILE.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-calfile-c"
sidebar_label: "CALFILE.C"
---

# `WIN31/APPS/CALENDAR/CALFILE.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft. ***** calfile.c

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 466 |
| Parse method | tree-sitter |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [_llseek](/functions/calendar/llseek) | prototype | 21–21 |
| [CreateChangeFile](/functions/calendar/createchangefile) | function | 26–45 |
| [DeleteChangeFile](/functions/calendar/deletechangefile) | function | 51–59 |
| [FCreateTempFile](/functions/calendar/fcreatetempfile) | function | 66–99 |
| [FFreeUpDr](/functions/calendar/ffreeupdr) | function | 106–161 |
| [FWriteDrToFile](/functions/calendar/fwritedrtofile) | function | 167–226 |
| [FReadDrFromFile](/functions/calendar/freaddrfromfile) | function | 233–281 |
| [FGetDateDr](/functions/calendar/fgetdatedr) | function | 288–466 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `far` | 21 | `LONG far` |
| `idFile` | 67 | `int idFile;` |
| `iDrive` | 68 | `int iDrive; /* 0 means let GetTempFileName decide where to put` |
| `pdr` | 107 | `DR *pdr; /* Pointer to the DR to be written out. */` |
| `pdl` | 108 | `DL *pdl; /* OUTPUT - DL indicating where the occupant was put. */` |
| `fOpenClose` | 168 | `BOOL fOpenClose; /* If TRUE, the file must be opened and then closed.` |
| `idFile` | 172 | `int idFile; /* Which file to write to. */` |
| `pdr` | 173 | `DR *pdr; /* Which DR to write from. */` |
| `fOpenClose` | 234 | `BOOL fOpenClose; /* If TRUE, the file must be opened and then closed.` |
| `dl` | 238 | `DL dl; /* File location of date. */` |
| `pdr` | 239 | `DR *pdr; /* Where to read it into. */` |
| `dtTarget` | 289 | `DT dtTarget;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
