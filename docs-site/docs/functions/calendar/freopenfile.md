---
title: "FReopenFile function reference · WIN31-docs"
description: "FReopenFile - */ Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 786 to 794 in the calendar module of WIN31-docs. Signature BOOL PASCAL FReopenFile (idFile"
keywords: ["FReopenFile", "FReopenFile", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/freopenfile"
sidebar_label: "FReopenFile"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FReopenFile function reference \u00b7 WIN31-docs", "name": "FReopenFile", "description": "FReopenFile - */ Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 786 to 794 in the calendar module of WIN31-docs. Signature BOOL PASCAL FReopenFile (idFile", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/freopenfile", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FReopenFile", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/freopenfile"}]}, {"@type": "SoftwareSourceCode", "name": "FReopenFile", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L786-L794"}]}`}</script>
</Head>

# `FReopenFile`

FReopenFile - */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L786-L794) |
| Line range | 786–794 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `105893dd0cc69a9e…` |
| Symbol ID | `FReopenFile-e326e763` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L358), lines 358–358

## Signature

```c
BOOL PASCAL FReopenFile (idFile, wFlags) int idFile; WORD wFlags;
```

## Full definition

```c
BOOL PASCAL FReopenFile (idFile, wFlags)
     int  idFile;
     WORD wFlags;
     {
     hFile[idFile]= OpenFile ((LPSTR)vrgsz [IDS_GIVEMEFIRST + idFile],
                         (OFSTRUCT FAR *)&OFStruct[idFile], wFlags);

     return (hFile[idFile]!=-1);
     }
```

## Description

FReopenFile - */

### Parameters

| Parameter | Notes |
| --- | --- |
| `idFile` | Declared as `idFile`. See the source comment above. |
| `wFlags` | Declared as `wFlags`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `idFile`, `idFile`, `idFile`, `wFlags`, `idFile`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FWriteDrToFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L188) | 188 | call | confirmed |
| FReadDrFromFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L258) | 258 | call | confirmed |
| FCopyToNewFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L61) | 61 | call | confirmed |
| FCopyToNewFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L70) | 70 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L323) | 323 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L672) | 672 | call | confirmed |
| FDeleteFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L768) | 768 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L358) | 358 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 188

     /* Try to reopen the file. */
     if (!fOpenClose || FReopenFile (idFile, OF_PROMPT | OF_CANCEL | OF_REOPEN | OF_READWRITE))
          {
          /* Make a local copy of the file handle to save code below. */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 258

     /* Try to reopen the file. */
     if (fOpenClose && !FReopenFile (idFile, OF_PROMPT | OF_CANCEL | OF_REOPEN
                                     | OF_READ))
          return (FALSE);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 61
      * readonly, this call will fail unnecessarily.  15 Aug 1991  Clark Cyr
      */
     if (!FReopenFile (idFileSource, OF_PROMPT | OF_CANCEL | OF_REOPEN | OF_READ))
          goto error1;

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 70
      */

     if (fSwap = !FReopenFile (IDFILENEW, OF_REOPEN | OF_READWRITE))
          {
          /* Don't worry about errors closing the files.
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 323

     /* Rename the new file. */
     fOk = FReopenFile (IDFILENEW, OF_REOPEN | OF_PROMPT | OF_CANCEL | OF_READWRITE);
     FCloseFile (IDFILENEW);

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 672
        the index (tdd).
     */
     fOk=FReopenFile(IDFILENEW, OF_REOPEN | OF_PROMPT | OF_CANCEL | OF_READWRITE)
          && _llseek (FileHandle = hFile [IDFILENEW], (LONG)CBBK, 0) != -1
          && FWriteFile (FileHandle, (BYTE *)pddFirst, (WORD)(vcddUsed * sizeof (DD)));
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 768
        try to delete it.
     */
     fOk=FReopenFile(idFile, OF_REOPEN | OF_PROMPT | OF_CANCEL |  OF_READWRITE);

     FCloseFile (idFile);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 358
BOOL PASCAL     FWriteFile (int, BYTE *, WORD);
BOOL PASCAL     FDeleteFile (int);
BOOL PASCAL     FReopenFile (int, WORD);
VOID PASCAL     SetTitle (char *);
BOOL PASCAL     FCondClose (BOOL, BOOL);
```

## Calls

No calls to documented-scope functions were detected in this body.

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
- [SetTitle](/functions/calendar/settitle) (`WIN31/APPS/CALENDAR/CALFILE2.C:800`)
- [FCondClose](/functions/calendar/fcondclose) (`WIN31/APPS/CALENDAR/CALFILE2.C:846`)
- [CleanSlate](/functions/calendar/cleanslate) (`WIN31/APPS/CALENDAR/CALFILE2.C:861`)
- [OpenCal](/functions/calendar/opencal) (`WIN31/APPS/CALENDAR/CALFILE2.C:942`)
- [OpenCal](/functions/calendar/opencal-2) (`WIN31/APPS/CALENDAR/CALFILE2.C:974`)
- [LoadCal](/functions/calendar/loadcal) (`WIN31/APPS/CALENDAR/CALFILE2.C:1021`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
