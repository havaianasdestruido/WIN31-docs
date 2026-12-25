---
title: "FCondClose function reference · WIN31-docs"
description: "FCondClose - conditionally close the specified file. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 846 to 854 in the calendar module of WIN31-docs."
keywords: ["FCondClose", "FCondClose", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fcondclose"
sidebar_label: "FCondClose"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FCondClose function reference \u00b7 WIN31-docs", "name": "FCondClose", "description": "FCondClose - conditionally close the specified file. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 846 to 854 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fcondclose", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FCondClose", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fcondclose"}]}, {"@type": "SoftwareSourceCode", "name": "FCondClose", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L846-L854"}]}`}</script>
</Head>

# `FCondClose`

FCondClose - conditionally close the specified file.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L846-L854) |
| Line range | 846–854 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `8896f348bde1f416…` |
| Symbol ID | `FCondClose-cf5b25f2` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L360), lines 360–360

## Signature

```c
BOOL PASCAL FCondClose (fClose, idFile) BOOL fClose; /* FALSE means don't close the file, TRUE means do. */ int idFile; /* The id of the file to close. */
```

## Full definition

```c
BOOL PASCAL FCondClose (fClose, idFile)
     BOOL fClose;        /* FALSE means don't close the file, TRUE means do. */
     int  idFile;        /* The id of the file to close. */
     {
     /* If we're not supposed to close the file, just return TRUE.
         If we are, return the result of FCloseFile.
     */
     return (!fClose || FCloseFile (idFile));
     }
```

## Description

FCondClose - conditionally close the specified file. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `fClose` | Declared as `fClose`. See the source comment above. |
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
- Global(s) declared for this file referenced by name in the body: `idFile`, `idFile`, `idFile`, `fClose`, `idFile`.
- Calls detected in the body (see Calls section): `fclosefile`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FWriteDrToFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L214) | 214 | call | confirmed |
| FReadDrFromFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L271) | 271 | call | confirmed |
| FReadDrFromFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L280) | 280 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L360) | 360 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 214
                       && FWriteFile (FileHandle, (BYTE *)pdr, cbTransfer);

          if (FCondClose (fOpenClose, idFile) && fOk)
               {
               /* The DR has been successfully written to the file.
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 271
          || _lread (FileHandle, (LPSTR)pdr, CBDRHEAD) != CBDRHEAD)
          {
          FCondClose (fOpenClose, idFile);
          return (FALSE);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 280

     /* Close the file. */
     return (FCondClose (fOpenClose, idFile) && fOk);
     }

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 360
BOOL PASCAL     FReopenFile (int, WORD);
VOID PASCAL     SetTitle (char *);
BOOL PASCAL     FCondClose (BOOL, BOOL);
VOID PASCAL     CleanSlate (BOOL);
VOID PASCAL     OpenCal (VOID);
```

## Calls

- [FCloseFile](/functions/calendar/fclosefile) — `BOOL PASCAL FCloseFile (idFile) int idFile; /* The id of the file to be closed. */`

## Related

- [FCopyToNewFile](/functions/calendar/fcopytonewfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:34`)
- [FSaveFile](/functions/calendar/fsavefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:155`)
- [Reconnect](/functions/calendar/reconnect) (`WIN31/APPS/CALENDAR/CALFILE2.C:443`)
- [GetDrive](/functions/calendar/getdrive) (`WIN31/APPS/CALENDAR/CALFILE2.C:506`)
- [FFlushDr](/functions/calendar/fflushdr) (`WIN31/APPS/CALENDAR/CALFILE2.C:540`)
- [FCloseFile](/functions/calendar/fclosefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:639`)
- [FWriteHeader](/functions/calendar/fwriteheader) (`WIN31/APPS/CALENDAR/CALFILE2.C:661`)
- [FWriteFile](/functions/calendar/fwritefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:717`)
- [FDeleteFile](/functions/calendar/fdeletefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:760`)
- [FReopenFile](/functions/calendar/freopenfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:786`)
- [SetTitle](/functions/calendar/settitle) (`WIN31/APPS/CALENDAR/CALFILE2.C:800`)
- [CleanSlate](/functions/calendar/cleanslate) (`WIN31/APPS/CALENDAR/CALFILE2.C:861`)
- [OpenCal](/functions/calendar/opencal) (`WIN31/APPS/CALENDAR/CALFILE2.C:942`)
- [OpenCal](/functions/calendar/opencal-2) (`WIN31/APPS/CALENDAR/CALFILE2.C:974`)
- [LoadCal](/functions/calendar/loadcal) (`WIN31/APPS/CALENDAR/CALFILE2.C:1021`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
