---
title: "CALTQR.C file reference · WIN31-docs"
description: "Source file WIN31/APPS/CALENDAR/CALTQR.C in the calendar module of WIN31-docs: 659 lines, C (tree-sitter+regex-fallback (merged)), documenting 15 function"
keywords: ["CALTQR.C", "calendar", "C", "WIN31-docs"]
slug: "/files/calendar/win31-apps-calendar-caltqr-c"
sidebar_label: "CALTQR.C"
---

# `WIN31/APPS/CALENDAR/CALTQR.C`

Windows Calendar Copyright (c) 1985 by Microsoft Corporation, all rights reserved. Written by Mark L. Chamberlin, consultant to Microsoft.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| Lines | 659 |
| Parse method | tree-sitter+regex-fallback (merged) |
| Degraded parse | yes |
| Source | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C) |

## Functions and prototypes

| Function | Kind | Lines |
| --- | --- | --- |
| [OutputDebugString](/functions/calendar/outputdebugstring) | prototype | 24–24 |
| [FSearchTqr](/functions/calendar/fsearchtqr) | function | 29–77 |
| [StoreQd](/functions/calendar/storeqd) | function | 86–180 |
| [AdjustOtqr](/functions/calendar/adjustotqr) | function | 185–196 |
| [DeleteQr](/functions/calendar/deleteqr) | function | 201–220 |
| [FInsertQr](/functions/calendar/finsertqr) | function | 225–262 |
| [PbTqrLock](/functions/calendar/pbtqrlock) | function | 269–278 |
| [PdrLockCur](/functions/calendar/pdrlockcur) | function | 283–289 |
| [DrUnlockCur](/functions/calendar/drunlockcur) | function | 294–300 |
| [PdrLock](/functions/calendar/pdrlock) | function | 305–311 |
| [DrUnlock](/functions/calendar/drunlock) | function | 316–322 |
| [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) | function | 329–335 |
| [StoreNotes](/functions/calendar/storenotes) | function | 343–415 |
| [SetNotesEc](/functions/calendar/setnotesec) | function | 420–437 |
| [EcNotification](/functions/calendar/ecnotification) | function | 476–599 |
| [PruneEcText](/functions/calendar/pruneectext) | function | 609–659 |

## Globals

| Name | Line | Declaration |
| --- | --- | --- |
| `FAR` | 24 | `void FAR` |
| `vcbEcTextMax` | 449 | `int vcbEcTextMax = 32767;` |
| `bRecurse` | 462 | `BOOL bRecurse = FALSE;` |
| `tm` | 31 | `TM tm;` |
| `ln` | 187 | `int ln; /* otqr starting with vtld [ln + 1] are adjusted. */` |
| `otqr` | 203 | `WORD otqr;` |
| `otqr` | 227 | `WORD otqr;` |
| `pqr` | 228 | `QR *pqr;` |
| `idr` | 307 | `int idr;` |
| `idr` | 318 | `int idr;` |
| `pdr` | 331 | `DR *pdr;` |
| `idec` | 478 | `WORD idec; /* ID of the edit control. */` |
| `en` | 479 | `WORD en; /* The notification code. */` |

## Types and macros

- Structs/classes: none detected.
- Enums: none detected.
