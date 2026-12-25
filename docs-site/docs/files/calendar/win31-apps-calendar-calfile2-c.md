---
title: "CALFILE2.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALFILE2.C in the calendar module of WIN31-docs: 1236 lines, C (tree-sitter+regex-fallback (merged)), documenting 17 function"
keywords: ["CALFILE2.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-calfile2-c"
sidebar_label: "CALFILE2.C"
---

# `WIN31/APPS/CALENDAR/CALFILE2.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft. ***** calfile2.c

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 1236 |
| Parse method | tree-sitter+regex-fallback (merged) |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [FCopyToNewFile](/functions/calendar/fcopytonewfile) | function | 34–149 |
| [FSaveFile](/functions/calendar/fsavefile) | function | 155–434 |
| [Reconnect](/functions/calendar/reconnect) | function | 443–497 |
| [GetDrive](/functions/calendar/getdrive) | function | 506–526 |
| [FFlushDr](/functions/calendar/fflushdr) | function | 540–622 |
| [FCloseFile](/functions/calendar/fclosefile) | function | 639–652 |
| [FWriteHeader](/functions/calendar/fwriteheader) | function | 661–704 |
| [FWriteFile](/functions/calendar/fwritefile) | function | 717–752 |
| [FDeleteFile](/functions/calendar/fdeletefile) | function | 760–780 |
| [FReopenFile](/functions/calendar/freopenfile) | function | 786–794 |
| [SetTitle](/functions/calendar/settitle) | function | 800–839 |
| [FCondClose](/functions/calendar/fcondclose) | function | 846–854 |
| [CleanSlate](/functions/calendar/cleanslate) | function | 861–934 |
| [OpenCal](/functions/calendar/opencal) | function | 942–971 |
| [OpenCal](/functions/calendar/opencal-2) | function | 974–1016 |
| [LoadCal](/functions/calendar/loadcal) | function | 1021–1214 |
| [PFileInPath](/functions/calendar/pfileinpath) | function | 1218–1235 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `f24Time` | 23 | `extern BOOL PASCAL f24Time;` |
| `PFileInPath` | 26 | `char * PASCAL PFileInPath( char *sz);` |
| `FileHandle` | 718 | `int FileHandle;` |
| `pb` | 719 | `BYTE *pb;` |
| `cb` | 720 | `WORD cb;` |
| `sz` | 1218 | `char * PASCAL PFileInPath(sz) register char *sz;` |
| `idFileSource` | 35 | `int idFileSource; /* The id of the source file. */` |
| `pdr` | 36 | `DR *pdr; /* Pointer to DR to use as a buffer. */` |
| `pddFirst` | 37 | `DD *pddFirst; /* Pointer to locked tdd. */` |
| `pddMax` | 38 | `DD *pddMax; /* Pointer beyond locked tdd. */` |
| `szFileSpec` | 156 | `char *szFileSpec; /* Name of the file to save to. ANSI STRING. */` |
| `fOverwrite` | 157 | `BOOL fOverwrite; /* TRUE means the old copy of the file with` |
| `fSaveOk` | 444 | `BOOL fSaveOk; /* FALSE if Save failed, TRUE if Save succeeded. */` |
| `szFileSpec` | 507 | `char *szFileSpec;` |
| `idFile` | 640 | `int idFile; /* The id of the file to be closed. */` |
| `pddFirst` | 662 | `DD *pddFirst;` |
| `idFile` | 761 | `int idFile;` |
| `idFile` | 787 | `int idFile;` |
| `wFlags` | 788 | `WORD wFlags;` |
| `sz` | 801 | `char *sz;` |
| `fClose` | 847 | `BOOL fClose; /* FALSE means don't close the file, TRUE means do. */` |
| `idFile` | 848 | `int idFile; /* The id of the file to close. */` |
| `fShowDate` | 862 | `BOOL fShowDate;` |
| `sz` | 1219 | `register char *sz;` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
