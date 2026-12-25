---
title: "GetDrive function reference · WIN31-docs"
description: "GetDrive - extract the drive letter from a file spec. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 506 to 526 in the calendar module of WIN31-docs."
keywords: ["GetDrive", "GetDrive", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/getdrive"
sidebar_label: "GetDrive"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "GetDrive function reference \u00b7 WIN31-docs", "name": "GetDrive", "description": "GetDrive - extract the drive letter from a file spec. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 506 to 526 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getdrive", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "GetDrive", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getdrive"}]}, {"@type": "SoftwareSourceCode", "name": "GetDrive", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L506-L526"}]}`}</script>
</Head>

# `GetDrive`

GetDrive - extract the drive letter from a file spec.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L506-L526) |
| Line range | 506–526 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `0e9dda50e3503d36…` |
| Symbol ID | `GetDrive-41315403` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L351), lines 351–351

## Signature

```c
int PASCAL GetDrive (szFileSpec) char *szFileSpec;
```

## Full definition

```c
int  PASCAL GetDrive (szFileSpec)
     char *szFileSpec;
     {
     char *pch;

     /* Skip leading spaces. */
     pch = szFileSpec;
     SkipSpace (&pch);

     /* If the second character is a colon, the first character is a drive
        letter.  Otherwise return the current drive.
      */
#ifdef DBCS
     if( IsDBCSLeadByte(*pch) )
         return GetCurDrive();
     else
         return (*(pch + 1) == ':' ? *pch : GetCurDrive ());
#else
     return (*(pch + 1) == ':' ? *pch : GetCurDrive ());
#endif
     }
```

## Description

GetDrive - extract the drive letter from a file spec. if none specified, return the current drive. ***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `szFileSpec` | Declared as `szFileSpec`. See the source comment above. |

### Returns

Returns a value of the declared type `int`.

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
- Global(s) declared for this file referenced by name in the body: `szFileSpec`, `szFileSpec`.
- Calls detected in the body (see Calls section): `skipspace`, `getcurdrive`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L207) | 207 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L351) | 351 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 207
        directories.
      */
     if (!FCreateTempFile (IDFILENEW, GetDrive (szFileSpec) | TF_FORCEDRIVE))
          goto error1;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 351
BOOL PASCAL     FSaveFile (char *, BOOL);
VOID PASCAL     Reconnect (BOOL);
int  PASCAL     GetDrive (char *);
char * PASCAL   PchFileName (char *);
BOOL PASCAL     FFlushDr (VOID);
```

## Calls

- [GetCurDrive](/functions/calendar/getcurdrive) — `GetCurDrive cProc \<PUBLIC, FAR\> \<si, di\>`
- [SkipSpace](/functions/calendar/skipspace) — `VOID PASCAL SkipSpace (psz) char **psz;`

## Related

- [FCopyToNewFile](/functions/calendar/fcopytonewfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:34`)
- [FSaveFile](/functions/calendar/fsavefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:155`)
- [Reconnect](/functions/calendar/reconnect) (`WIN31/APPS/CALENDAR/CALFILE2.C:443`)
- [FFlushDr](/functions/calendar/fflushdr) (`WIN31/APPS/CALENDAR/CALFILE2.C:540`)
- [FCloseFile](/functions/calendar/fclosefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:639`)
- [FWriteHeader](/functions/calendar/fwriteheader) (`WIN31/APPS/CALENDAR/CALFILE2.C:661`)
- [FWriteFile](/functions/calendar/fwritefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:717`)
- [FDeleteFile](/functions/calendar/fdeletefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:760`)
- [FReopenFile](/functions/calendar/freopenfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:786`)
- [SetTitle](/functions/calendar/settitle) (`WIN31/APPS/CALENDAR/CALFILE2.C:800`)
- [FCondClose](/functions/calendar/fcondclose) (`WIN31/APPS/CALENDAR/CALFILE2.C:846`)
- [CleanSlate](/functions/calendar/cleanslate) (`WIN31/APPS/CALENDAR/CALFILE2.C:861`)
- [OpenCal](/functions/calendar/opencal) (`WIN31/APPS/CALENDAR/CALFILE2.C:942`)
- [OpenCal](/functions/calendar/opencal-2) (`WIN31/APPS/CALENDAR/CALFILE2.C:974`)
- [LoadCal](/functions/calendar/loadcal) (`WIN31/APPS/CALENDAR/CALFILE2.C:1021`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
