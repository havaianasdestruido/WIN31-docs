---
title: "FCreateTempFile function reference · WIN31-docs"
description: "FCreateTempFile ****/ Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 66 to 99 in the calendar module of WIN31-docs. Signature BOOL PASCAL FCreateTempFile"
keywords: ["FCreateTempFile", "FCreateTempFile", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fcreatetempfile"
sidebar_label: "FCreateTempFile"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FCreateTempFile function reference \u00b7 WIN31-docs", "name": "FCreateTempFile", "description": "FCreateTempFile ****/ Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 66 to 99 in the calendar module of WIN31-docs. Signature BOOL PASCAL FCreateTempFile", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fcreatetempfile", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FCreateTempFile", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fcreatetempfile"}]}, {"@type": "SoftwareSourceCode", "name": "FCreateTempFile", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L66-L99"}]}`}</script>
</Head>

# `FCreateTempFile`

FCreateTempFile ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L66-L99) |
| Line range | 66–99 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `464449f027e0bc4c…` |
| Symbol ID | `FCreateTempFile-e0674ffe` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L340), lines 340–340

## Signature

```c
BOOL PASCAL FCreateTempFile (idFile, iDrive) int idFile; int iDrive; /* 0 means let GetTempFileName decide where to put the temp file. Otherwise, this is the drive letter, and it should also have the TF_FORCEDRIVE bit set to make sure that the temp file is created on the specified drive. */
```

## Full definition

```c
BOOL PASCAL FCreateTempFile (idFile, iDrive)
     int  idFile;
     int  iDrive;        /* 0 means let GetTempFileName decide where to put
                            the temp file.
                            Otherwise, this is the drive letter, and it should
                            also have the TF_FORCEDRIVE bit set to make sure that
                            the temp file is created on the specified drive.
                          */
     {
     char szFileSpec [CCHFILESPECMAX];
     int  FileHandle;

     /* Create a temp file with a unique name.
        0 for the third parameter means GetTempFileName should
        produce a unique file name and create the file.
        GetTempFileName returns the random number it used, which Steve Wood
        guarantees is 0 iff the call fails (he does not allow the random
        number to be 0).  If the file is created OK by GetTempFileName,
        open it to set up the reopen buffer.
      */
     if (GetTempFileName ((BYTE)iDrive, (LPSTR)"CAL", (WORD)0,
                  (LPSTR)szFileSpec) != 0
                  && (FileHandle = OpenFile ((LPSTR)szFileSpec, (OFSTRUCT FAR *)&OFStruct [idFile],
                                        OF_READWRITE )) != -1)
          {
          /* File is OK.  Close it, and return TRUE. */
          _lclose (FileHandle);
          return (TRUE);
          }

     /* GetTempFileName failed or OpenFile failed. */
     return (FALSE);

     }
```

## Description

FCreateTempFile ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `idFile` | Declared as `idFile`. See the source comment above. |
| `iDrive` | Declared as `iDrive`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `idFile`, `iDrive`, `idFile`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CreateChangeFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L39) | 39 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L207) | 207 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L340) | 340 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 39
        to decide where to put the temp file.
     */
     if (!(vfChangeFile = FCreateTempFile (IDFILECHANGE, 0)))
          {
          /* Post error saying edits will not be recorded. */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 207
        directories.
      */
     if (!FCreateTempFile (IDFILENEW, GetDrive (szFileSpec) | TF_FORCEDRIVE))
          goto error1;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 340
VOID PASCAL     CreateChangeFile (VOID);
VOID PASCAL     DeleteChangeFile (VOID);
BOOL PASCAL     FCreateTempFile (int, int);
BOOL PASCAL     FFreeUpDr (DR *, DL *);
BOOL PASCAL     FWriteDrToFile (BOOL, int, DR *);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CreateChangeFile](/functions/calendar/createchangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:26`)
- [DeleteChangeFile](/functions/calendar/deletechangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:51`)
- [FFreeUpDr](/functions/calendar/ffreeupdr) (`WIN31/APPS/CALENDAR/CALFILE.C:106`)
- [FWriteDrToFile](/functions/calendar/fwritedrtofile) (`WIN31/APPS/CALENDAR/CALFILE.C:167`)
- [FReadDrFromFile](/functions/calendar/freaddrfromfile) (`WIN31/APPS/CALENDAR/CALFILE.C:233`)
- [FGetDateDr](/functions/calendar/fgetdatedr) (`WIN31/APPS/CALENDAR/CALFILE.C:288`)
