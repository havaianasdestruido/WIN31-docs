---
title: "FWriteFile function reference · WIN31-docs"
description: "***/ Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 717 to 752 in the calendar module of WIN31-docs. Signature BOOL PASCAL FWriteFile (FileHandle, pb, cb) int"
keywords: ["FWriteFile", "FWriteFile", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fwritefile"
sidebar_label: "FWriteFile"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FWriteFile function reference \u00b7 WIN31-docs", "name": "FWriteFile", "description": "***/ Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 717 to 752 in the calendar module of WIN31-docs. Signature BOOL PASCAL FWriteFile (FileHandle, pb, cb) int", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fwritefile", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FWriteFile", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fwritefile"}]}, {"@type": "SoftwareSourceCode", "name": "FWriteFile", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L717-L752"}]}`}</script>
</Head>

# `FWriteFile`

***/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L717-L752) |
| Line range | 717–752 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `4aadfe80c99cfd2f…` |
| Symbol ID | `FWriteFile-4b330043` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L356), lines 356–356

## Signature

```c
BOOL PASCAL FWriteFile (FileHandle, pb, cb) int FileHandle; /* Handle of file to write to. */ BYTE *pb; /* Pointer to bytes to be writeen. */ WORD cb; /* COunt of bytes to write. */
```

## Full definition

```c
BOOL PASCAL FWriteFile (FileHandle, pb, cb)
     int  FileHandle;         /* Handle of file to write to. */
     BYTE *pb;           /* Pointer to bytes to be writeen. */
     WORD cb;            /* COunt of bytes to write. */
     {
     /* Do the write.  Return TRUE if it's successful.
        Note that due to some ambiquity about what write returns
        if it runs out of disk space (the C manual talks about -1 for
        an error, but at the same time says the count of bytes written
        could be less than specified but positive if the write runs
        out of disk space), we call it a bad write if the return value
        (count of bytes written) is not cb (the number of bytes we say to
        write).  This works for both cases.
      */
     if (_lwrite (FileHandle, (LPSTR)pb, cb) == cb)
          return (TRUE);

     /* Put up disk full message if that's the error that occurred. */
     /* Assume out of disk space. */
#ifdef DISABLE
     if (_errno == ENOSPC)
          {
#endif
          /* Need to make this system modal since the file is still
             open and it's against the rules to relinquish control with
             files open.
          */
          AlertBox (vszDiskFull, (char *)NULL,
               MB_SYSTEMMODAL | MB_OK | MB_ICONEXCLAMATION);
#ifdef DISABLE
          }
#endif

     return (FALSE);

     }
```

## Description

***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `FileHandle` | Declared as `FileHandle`. See the source comment above. |
| `pb` | Declared as `pb`. See the source comment above. |
| `cb` | Declared as `cb`. See the source comment above. |

### Returns

Returns a value of the declared type `BOOL PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `FileHandle`, `pb`, `cb`.
- Calls detected in the body (see Calls section): `alertbox`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FWriteDrToFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L212) | 212 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L674) | 674 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L694) | 694 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L356) | 356 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 212
          cbTransfer = CBBK * cbkTransfer;
          fOk = _llseek (FileHandle, (LONG)mylmul(CBBK, *pobkEOD), 0) != -1
                       && FWriteFile (FileHandle, (BYTE *)pdr, cbTransfer);

          if (FCondClose (fOpenClose, idFile) && fOk)
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 674
     fOk=FReopenFile(IDFILENEW, OF_REOPEN | OF_PROMPT | OF_CANCEL | OF_READWRITE)
          && _llseek (FileHandle = hFile [IDFILENEW], (LONG)CBBK, 0) != -1
          && FWriteFile (FileHandle, (BYTE *)pddFirst, (WORD)(vcddUsed * sizeof (DD)));

     if (fOk)
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 694
          /* Write the header into the first BK of the file. */
          fOk = _llseek (FileHandle, (LONG)0, 0) != -1
           && FWriteFile (FileHandle, bkBuf, CBBK);
          }

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 356
BOOL PASCAL     FCloseFile (int);
BOOL PASCAL     FWriteHeader (DD *);
BOOL PASCAL     FWriteFile (int, BYTE *, WORD);
BOOL PASCAL     FDeleteFile (int);
BOOL PASCAL     FReopenFile (int, WORD);
```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`

## Related

- [FCopyToNewFile](/functions/calendar/fcopytonewfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:34`)
- [FSaveFile](/functions/calendar/fsavefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:155`)
- [Reconnect](/functions/calendar/reconnect) (`WIN31/APPS/CALENDAR/CALFILE2.C:443`)
- [GetDrive](/functions/calendar/getdrive) (`WIN31/APPS/CALENDAR/CALFILE2.C:506`)
- [FFlushDr](/functions/calendar/fflushdr) (`WIN31/APPS/CALENDAR/CALFILE2.C:540`)
- [FCloseFile](/functions/calendar/fclosefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:639`)
- [FWriteHeader](/functions/calendar/fwriteheader) (`WIN31/APPS/CALENDAR/CALFILE2.C:661`)
- [FDeleteFile](/functions/calendar/fdeletefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:760`)
- [FReopenFile](/functions/calendar/freopenfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:786`)
- [SetTitle](/functions/calendar/settitle) (`WIN31/APPS/CALENDAR/CALFILE2.C:800`)
- [FCondClose](/functions/calendar/fcondclose) (`WIN31/APPS/CALENDAR/CALFILE2.C:846`)
- [CleanSlate](/functions/calendar/cleanslate) (`WIN31/APPS/CALENDAR/CALFILE2.C:861`)
- [OpenCal](/functions/calendar/opencal) (`WIN31/APPS/CALENDAR/CALFILE2.C:942`)
- [OpenCal](/functions/calendar/opencal-2) (`WIN31/APPS/CALENDAR/CALFILE2.C:974`)
- [LoadCal](/functions/calendar/loadcal) (`WIN31/APPS/CALENDAR/CALFILE2.C:1021`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
