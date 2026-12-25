---
title: "CALLIB.ASM file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALLIB.ASM in the calendar module of WIN31-docs: 71 lines, Assembly (MASM) (asm-dialect), documenting 3 function definitions"
keywords: ["CALLIB.ASM", "calendar", "Assembly (MASM)", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-callib-asm"
sidebar_label: "CALLIB.ASM"
---

# `WIN31/APPS/CALENDAR/CALLIB.ASM`

/* * Windows Calendar * Copyright (c) 1985 by Microsoft Corporation, all rights reserved. * Written by Mark L. Chamberlin, consultant to Microsoft. */ CALLIB.ASM - Assembly language routines for Window's Calendar. **** FDosDelete - delete the specified disk file. Return TRUE (1) if file is successfully deleted, FALSE (0) if not. **** FDosRename - rename the specified disk file. Return TRUE (1) if file is successfully renamed, FALSE (0) if not.

## Metadata

| Field | Value |
| --- | --- |
| Language | Assembly (MASM) |
| Lines | 71 |
| Parse method | asm-dialect |
| Degraded parse | no |
| Source | [WIN31/APPS/CALENDAR/CALLIB.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALLIB.ASM) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [FDosDelete](/functions/calendar/fdosdelete) | asm-proc | 24–35 |
| [FDosRename](/functions/calendar/fdosrename) | asm-proc | 42–56 |
| [GetCurDrive](/functions/calendar/getcurdrive) | asm-proc | 62–68 |

## Globals

No file-scope globals were detected.

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
