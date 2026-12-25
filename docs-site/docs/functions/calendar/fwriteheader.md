---
title: "FWriteHeader function reference · WIN31-docs"
description: "FWriteHeader - write out the file header and index. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 661 to 704 in the calendar module of WIN31-docs."
keywords: ["FWriteHeader", "FWriteHeader", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fwriteheader"
sidebar_label: "FWriteHeader"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FWriteHeader function reference \u00b7 WIN31-docs", "name": "FWriteHeader", "description": "FWriteHeader - write out the file header and index. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 661 to 704 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fwriteheader", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FWriteHeader", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fwriteheader"}]}, {"@type": "SoftwareSourceCode", "name": "FWriteHeader", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L661-L704"}]}`}</script>
</Head>

# `FWriteHeader`

FWriteHeader - write out the file header and index.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L661-L704) |
| Line range | 661–704 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `5d835be8015e9f80…` |
| Symbol ID | `FWriteHeader-76e2a22f` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L355), lines 355–355

## Signature

```c
BOOL PASCAL FWriteHeader (pddFirst) DD *pddFirst;
```

## Full definition

```c
BOOL PASCAL FWriteHeader (pddFirst)
     DD   *pddFirst;
     {
     BYTE bkBuf [CBBK];
     register BYTE *pb;
     register BOOL fOk;
     int FileHandle;

     /* Reopen the file, seek to the beginning of the second BK, and write
        the index (tdd).
     */
     fOk=FReopenFile(IDFILENEW, OF_REOPEN | OF_PROMPT | OF_CANCEL | OF_READWRITE)
          && _llseek (FileHandle = hFile [IDFILENEW], (LONG)CBBK, 0) != -1
          && FWriteFile (FileHandle, (BYTE *)pddFirst, (WORD)(vcddUsed * sizeof (DD)));

     if (fOk)
          {
          /* Build a header bk containing the magic number, the
             size of the index, and the options.
             Unused bytes are set to 0 and are reserved for future use.
          */
          FillBuf (bkBuf, CBBK, 0);
          pb = BltByte ((BYTE *)vrgbMagic,       (BYTE *)bkBuf, CBMAGIC);
          pb = BltByte ((BYTE *)&vcddUsed,       (BYTE *)pb, CBCDD);
          pb = BltByte ((BYTE *)&vcMinEarlyRing, (BYTE *)pb, CBMINEARLYRING);
          pb = BltByte ((BYTE *)&vfSound,        (BYTE *)pb, CBFSOUND);
          pb = BltByte ((BYTE *)&vmdInterval,    (BYTE *)pb, CBMDINTERVAL);
          pb = BltByte ((BYTE *)&vcMinInterval,  (BYTE *)pb, CBMININTERVAL);
          pb = BltByte ((BYTE *)&vfHour24,       (BYTE *)pb, CBFHOUR24);
          pb = BltByte ((BYTE *)&vtmStart,       (BYTE *)pb, CBTMSTART);

          /* Write the header into the first BK of the file. */
          fOk = _llseek (FileHandle, (LONG)0, 0) != -1
           && FWriteFile (FileHandle, bkBuf, CBBK);
          }

     /* Close the file.  Note that calling FCloseFile is Ok even if the
        file was not successfully opened.  Also note that the FCloseFile
        call must be separate from the other operations and must be done
        before checking fOk since we want the file to be closed regardless
        of whether an error has occurred.
     */
     return (FCloseFile (IDFILENEW) && fOk);
     }
```

## Description

FWriteHeader - write out the file header and index. Return TRUE if successful, FALSE if an error occurs. ***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `pddFirst` | Declared as `pddFirst`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `FileHandle`, `pb`, `pddFirst`, `pddFirst`.
- Calls detected in the body (see Calls section): `freopenfile`, `_llseek`, `fwritefile`, `fillbuf`, `bltbyte`, `fclosefile`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L286) | 286 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L355) | 355 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 286
        operation failed, abort the Save.
     */
     if (!fOk || !FWriteHeader (pddFirst))
          goto error2;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 355
BOOL PASCAL     FFlushDr (VOID);
BOOL PASCAL     FCloseFile (int);
BOOL PASCAL     FWriteHeader (DD *);
BOOL PASCAL     FWriteFile (int, BYTE *, WORD);
BOOL PASCAL     FDeleteFile (int);
```

## Calls

- [_llseek](/functions/calendar/llseek) — `PASCAL _llseek( int, long, int )`
- [BltByte](/functions/calendar/bltbyte) — `BYTE * PASCAL BltByte (pbSrc, pbDst, cb) BYTE *pbSrc; BYTE *pbDst; WORD cb;`
- [FCloseFile](/functions/calendar/fclosefile) — `BOOL PASCAL FCloseFile (idFile) int idFile; /* The id of the file to be closed. */`
- [FillBuf](/functions/calendar/fillbuf) — `BYTE * PASCAL FillBuf (pb, cb, b) BYTE *pb; int cb; BYTE b;`
- [FReopenFile](/functions/calendar/freopenfile) — `BOOL PASCAL FReopenFile (idFile, wFlags) int idFile; WORD wFlags;`
- [FWriteFile](/functions/calendar/fwritefile) — `BOOL PASCAL FWriteFile (FileHandle, pb, cb) int FileHandle; /* Handle of file to write to. */ BYTE *pb; /* Pointer to bytes to be writeen. */ WORD cb; /* COunt of bytes to write. */`

## Related

- [FCopyToNewFile](/functions/calendar/fcopytonewfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:34`)
- [FSaveFile](/functions/calendar/fsavefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:155`)
- [Reconnect](/functions/calendar/reconnect) (`WIN31/APPS/CALENDAR/CALFILE2.C:443`)
- [GetDrive](/functions/calendar/getdrive) (`WIN31/APPS/CALENDAR/CALFILE2.C:506`)
- [FFlushDr](/functions/calendar/fflushdr) (`WIN31/APPS/CALENDAR/CALFILE2.C:540`)
- [FCloseFile](/functions/calendar/fclosefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:639`)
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
