---
title: "FFreeUpDr function reference · WIN31-docs"
description: "FFreeUpDr - Free up the specified DR. Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 106 to 161 in the calendar module of WIN31-docs."
keywords: ["FFreeUpDr", "FFreeUpDr", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/ffreeupdr"
sidebar_label: "FFreeUpDr"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FFreeUpDr function reference \u00b7 WIN31-docs", "name": "FFreeUpDr", "description": "FFreeUpDr - Free up the specified DR. Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 106 to 161 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/ffreeupdr", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FFreeUpDr", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/ffreeupdr"}]}, {"@type": "SoftwareSourceCode", "name": "FFreeUpDr", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L106-L161"}]}`}</script>
</Head>

# `FFreeUpDr`

FFreeUpDr - Free up the specified DR.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L106-L161) |
| Line range | 106–161 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `55a98d2054596245…` |
| Symbol ID | `FFreeUpDr-7ceece1d` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L341), lines 341–341

## Signature

```c
BOOL PASCAL FFreeUpDr (pdr, pdl) DR *pdr; /* Pointer to the DR to be written out. */ DL *pdl; /* OUTPUT - DL indicating where the occupant was put. */
```

## Full definition

```c
BOOL PASCAL FFreeUpDr (pdr, pdl)
     DR   *pdr;          /* Pointer to the DR to be written out. */
     DL   *pdl;          /* OUTPUT - DL indicating where the occupant was put. */
     {
     DL   dlNew;

     if (!pdr -> fDirty)
          {
          /* It's not dirty so don't change the date's location. */
          *pdl = DLNOCHANGE;
          return (TRUE);
          }

     /* The DR is dirty.  However, it may be empty, in which case
        we tell the caller it is not on disk.
     */
     if (pdr -> cbNotes + pdr -> cbTqr == 0)
          {
          *pdl = DLNIL;
          return (TRUE);
          }

     /* It's not empty. */
     if (!vfChangeFile)
          {
          /* Tell the user that the edits are not being recorded.
             We already warned the turkey when we couldn't create
             the change file, but he didn't listen.  Now just
             throw away his edits.
          */
          AlertBox (vszNoChangeFile,
           (char *)NULL, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
          *pdl = DLNOCHANGE;
          return (TRUE);
          }

     /* Set up the new DL using vobkEODChange before FWriteDrToFile
        changes it.
     */
     dlNew = DLFCHANGEFILEMASK | vobkEODChange;
     if (FWriteDrToFile (TRUE, IDFILECHANGE, pdr))
          {
          /* The write was successful - tell the caller about the
             new DL.
          */
          *pdl = dlNew;
          return (TRUE);
          }
     else
          {
          /* An error occured while attempting to write the date. */
          AlertBox (vszErrorWritingChanges, (char *)NULL,
           MB_APPLMODAL | MB_OK | MB_ICONHAND);
          return (FALSE);
          }
     }
```

## Description

FFreeUpDr - Free up the specified DR. ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `pdr` | Declared as `pdr`. See the source comment above. |
| `pdl` | Declared as `pdl`. See the source comment above. |

### Returns

Returns a value of the declared type `BOOL`.

### Side effects

Not stated in the source comments; see the calls and globals referenced in the body (above).

### Memory ownership

Memory ownership is mentioned in the source comment; read it above.

### Thread safety

Not stated in the source comments.

### Interrupt safety

Not stated in the source comments.

### Complexity

Not stated in the source comments.

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Global(s) declared for this file referenced by name in the body: `pdr`, `pdl`, `pdr`, `pdr`.
- Calls detected in the body (see Calls section): `alertbox`, `fwritedrtofile`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L392) | 392 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L341) | 341 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 392
          /* We must kick out a date to free up a DR. */
          pdr = PdrLock (idrKickOut);
          if (!FFreeUpDr (pdr, &dlKickOut))
               {
               /* If we just created the DD for the target date,
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 341
VOID PASCAL     DeleteChangeFile (VOID);
BOOL PASCAL     FCreateTempFile (int, int);
BOOL PASCAL     FFreeUpDr (DR *, DL *);
BOOL PASCAL     FWriteDrToFile (BOOL, int, DR *);
BOOL PASCAL     FReadDrFromFile (BOOL, DR *, DL);
```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [FWriteDrToFile](/functions/calendar/fwritedrtofile) — `BOOL PASCAL FWriteDrToFile (fOpenClose, idFile, pdr) BOOL fOpenClose; /* If TRUE, the file must be opened and then closed. If FALSE, the file is already open and should be left open. */ int idFile; /* Which file to write to. */ DR *pdr; /* Which DR to write from. */`

## Related

- [CreateChangeFile](/functions/calendar/createchangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:26`)
- [DeleteChangeFile](/functions/calendar/deletechangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:51`)
- [FCreateTempFile](/functions/calendar/fcreatetempfile) (`WIN31/APPS/CALENDAR/CALFILE.C:66`)
- [FWriteDrToFile](/functions/calendar/fwritedrtofile) (`WIN31/APPS/CALENDAR/CALFILE.C:167`)
- [FReadDrFromFile](/functions/calendar/freaddrfromfile) (`WIN31/APPS/CALENDAR/CALFILE.C:233`)
- [FGetDateDr](/functions/calendar/fgetdatedr) (`WIN31/APPS/CALENDAR/CALFILE.C:288`)
