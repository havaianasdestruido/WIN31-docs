---
title: "CALDT.ASM file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALDT.ASM in the calendar module of WIN31-docs: 84 lines, Assembly (MASM) (asm-dialect), documenting 2 function definitions and"
keywords: ["CALDT.ASM", "calendar", "Assembly (MASM)", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-caldt-asm"
sidebar_label: "CALDT.ASM"
---

# `WIN31/APPS/CALENDAR/CALDT.ASM`

/* * Windows Calendar * Copyright (c) 1985 by Microsoft Corporation, all rights reserved. * Written by Mark L. Chamberlin, consultant to Microsoft. */ CALDT.ASM - Assembly language routines for Window's Calendar. **** ReadClock Note - preserve SI and DI since we cannot be sure that they will not be changed by the DOS calls, and the C Compiler uses them for register variables (so callers of ReadClock may be using these registers and therefore need them preserved).

## Metadata

| Field | Value |
| --- | --- |
| Language | Assembly (MASM) |
| Lines | 84 |
| Parse method | asm-dialect |
| Degraded parse | no |
| Source | [WIN31/APPS/CALENDAR/CALDT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDT.ASM) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [ReadClock](/functions/calendar/readclock) | asm-proc | 33–54 |
| [mylmul](/functions/calendar/mylmul) | asm-proc | 74–81 |

## Globals

No file-scope globals were detected.

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
