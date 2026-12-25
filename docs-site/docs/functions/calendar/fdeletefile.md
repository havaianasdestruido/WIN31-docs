---
title: "FDeleteFile function reference · WIN31-docs"
description: "FDeleteFile - delete the specified file. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 760 to 780 in the calendar module of WIN31-docs."
keywords: ["FDeleteFile", "FDeleteFile", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fdeletefile"
sidebar_label: "FDeleteFile"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FDeleteFile function reference \u00b7 WIN31-docs", "name": "FDeleteFile", "description": "FDeleteFile - delete the specified file. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 760 to 780 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fdeletefile", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FDeleteFile", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fdeletefile"}]}, {"@type": "SoftwareSourceCode", "name": "FDeleteFile", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L760-L780"}]}`}</script>
</Head>

# `FDeleteFile`

FDeleteFile - delete the specified file.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L760-L780) |
| Line range | 760–780 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `52652db57fdce1a3…` |
| Symbol ID | `FDeleteFile-56dc6836` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L357), lines 357–357

## Signature

```c
BOOL PASCAL FDeleteFile (idFile) int idFile;
```

## Full definition

```c
BOOL PASCAL FDeleteFile (idFile)
    int  idFile;
    {
    register BOOL fOk;

     /* Make sure the file exists, prompting for it if necessary.  Then
        try to delete it.
     */
     fOk=FReopenFile(idFile, OF_REOPEN | OF_PROMPT | OF_CANCEL |  OF_READWRITE);

     FCloseFile (idFile);
     if (fOk)
       {
         WORD wErrorMode;

         wErrorMode = SetErrorMode(1);  /* No kernel network error dialogs */
         fOk = FDosDelete (OFStruct [idFile].szPathName);
         SetErrorMode(wErrorMode);
       }
     return (fOk);
     }
```

## Description

FDeleteFile - delete the specified file. Return TRUE if successful, FALSE if an error occurs. ***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `idFile` | Declared as `idFile`. See the source comment above. |

### Returns

Returns a value of the declared type `BOOL`.

### Side effects

Not stated in the source comments; see the calls and globals referenced in the body (above).

### Memory ownership

Not stated in the source comments.

### Thread safety

Not stated in the source comments.

### Interrupt safety

Not stated in the source comments.

### Complexity

Not stated in the source comments.

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Global(s) declared for this file referenced by name in the body: `idFile`, `idFile`, `idFile`, `idFile`.
- Calls detected in the body (see Calls section): `freopenfile`, `fclosefile`, `fdosdelete`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| DeleteChangeFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L57) | 57 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L410) | 410 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L357) | 357 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 57
          /* Ignore errors since callers don't care about them. */
          vfChangeFile = FALSE;
          FDeleteFile (IDFILECHANGE);
          }
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 410
        has a funny name) can't be deleted.
      */
     FDeleteFile (IDFILENEW);

     /* delete the file we created which the user wanted to save as.
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 357
BOOL PASCAL     FWriteHeader (DD *);
BOOL PASCAL     FWriteFile (int, BYTE *, WORD);
BOOL PASCAL     FDeleteFile (int);
BOOL PASCAL     FReopenFile (int, WORD);
VOID PASCAL     SetTitle (char *);
```

## Calls

- [FCloseFile](/functions/calendar/fclosefile) — `BOOL PASCAL FCloseFile (idFile) int idFile; /* The id of the file to be closed. */`
- [FDosDelete](/functions/calendar/fdosdelete) — `FDosDelete cProc \<PUBLIC, FAR\> \<si, di\>`
- [FReopenFile](/functions/calendar/freopenfile) — `BOOL PASCAL FReopenFile (idFile, wFlags) int idFile; WORD wFlags;`

## Related

- [FCopyToNewFile](/functions/calendar/fcopytonewfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:34`)
- [FSaveFile](/functions/calendar/fsavefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:155`)
- [Reconnect](/functions/calendar/reconnect) (`WIN31/APPS/CALENDAR/CALFILE2.C:443`)
- [GetDrive](/functions/calendar/getdrive) (`WIN31/APPS/CALENDAR/CALFILE2.C:506`)
- [FFlushDr](/functions/calendar/fflushdr) (`WIN31/APPS/CALENDAR/CALFILE2.C:540`)
- [FCloseFile](/functions/calendar/fclosefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:639`)
- [FWriteHeader](/functions/calendar/fwriteheader) (`WIN31/APPS/CALENDAR/CALFILE2.C:661`)
- [FWriteFile](/functions/calendar/fwritefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:717`)
- [FReopenFile](/functions/calendar/freopenfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:786`)
- [SetTitle](/functions/calendar/settitle) (`WIN31/APPS/CALENDAR/CALFILE2.C:800`)
- [FCondClose](/functions/calendar/fcondclose) (`WIN31/APPS/CALENDAR/CALFILE2.C:846`)
- [CleanSlate](/functions/calendar/cleanslate) (`WIN31/APPS/CALENDAR/CALFILE2.C:861`)
- [OpenCal](/functions/calendar/opencal) (`WIN31/APPS/CALENDAR/CALFILE2.C:942`)
- [OpenCal](/functions/calendar/opencal-2) (`WIN31/APPS/CALENDAR/CALFILE2.C:974`)
- [LoadCal](/functions/calendar/loadcal) (`WIN31/APPS/CALENDAR/CALFILE2.C:1021`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
