---
title: "FWriteDrToFile function reference · WIN31-docs"
description: "FWriteDrToFile *****/ Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 167 to 226 in the calendar module of WIN31-docs. Signature BOOL PASCAL FWriteDrToFile"
keywords: ["FWriteDrToFile", "FWriteDrToFile", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fwritedrtofile"
sidebar_label: "FWriteDrToFile"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FWriteDrToFile function reference \u00b7 WIN31-docs", "name": "FWriteDrToFile", "description": "FWriteDrToFile *****/ Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 167 to 226 in the calendar module of WIN31-docs. Signature BOOL PASCAL FWriteDrToFile", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fwritedrtofile", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FWriteDrToFile", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fwritedrtofile"}]}, {"@type": "SoftwareSourceCode", "name": "FWriteDrToFile", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L167-L226"}]}`}</script>
</Head>

# `FWriteDrToFile`

FWriteDrToFile *****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L167-L226) |
| Line range | 167–226 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `5e8e72850bec4600…` |
| Symbol ID | `FWriteDrToFile-9b509aa5` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L342), lines 342–342

## Signature

```c
BOOL PASCAL FWriteDrToFile (fOpenClose, idFile, pdr) BOOL fOpenClose; /* If TRUE, the file must be opened and then closed. If FALSE, the file is already open and should be left open. */ int idFile; /* Which file to write to. */ DR *pdr; /* Which DR to write from. */
```

## Full definition

```c
BOOL PASCAL FWriteDrToFile (fOpenClose, idFile, pdr)
     BOOL fOpenClose;    /* If TRUE, the file must be opened and then closed.
                            If FALSE, the file is already open and should be
                            left open.
                          */
     int  idFile;        /* Which file to write to. */
     DR   *pdr;          /* Which DR to write from. */
     {
     int  *pobkEOD;
     int  cbkTransfer;
     int  cbTransfer;
     int  FileHandle;
     BOOL fOk;

     /* Set up a pointer to the appropriate EOD. */
     pobkEOD = &vobkEODNew;

     if (idFile == IDFILECHANGE)
          pobkEOD = &vobkEODChange;

     /* Try to reopen the file. */
     if (!fOpenClose || FReopenFile (idFile, OF_PROMPT | OF_CANCEL | OF_REOPEN | OF_READWRITE))
          {
          /* Make a local copy of the file handle to save code below. */
          FileHandle = hFile [idFile];

          /* Calculate the minimum number of BKs we must
             write out.  Do this by taking the count of
             bytes in use in the DR and adding the count
             of bytes in a BK minus 1 in order to round up
             to the next BK.  Then divide by the count
             of bytes in a BK to get the number of BKs
             to be written.
           */
          cbkTransfer = (pdr -> cbNotes + pdr -> cbTqr
           + CBDRHEAD + CBBK - 1) / CBBK;

          /* Clear the reserved word. */
          pdr -> wReserved = 0;

          /* Seek to the current end of data, write the
             current DR, and close the file.
          */
          cbTransfer = CBBK * cbkTransfer;
          fOk = _llseek (FileHandle, (LONG)mylmul(CBBK, *pobkEOD), 0) != -1
                       && FWriteFile (FileHandle, (BYTE *)pdr, cbTransfer);

          if (FCondClose (fOpenClose, idFile) && fOk)
               {
               /* The DR has been successfully written to the file.
                  Update the EOD of the file.
               */
               *pobkEOD += cbkTransfer;
               return (TRUE);
               }
          }

     return (FALSE);

     }
```

## Description

FWriteDrToFile *****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `fOpenClose` | Declared as `fOpenClose`. See the source comment above. |
| `idFile` | Declared as `idFile`. See the source comment above. |
| `pdr` | Declared as `pdr`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `idFile`, `pdr`, `fOpenClose`, `idFile`, `pdr`, `fOpenClose`, `pdr`.
- Calls detected in the body (see Calls section): `freopenfile`, `_llseek`, `mylmul`, `fwritefile`, `fcondclose`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FFreeUpDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L146) | 146 | call | confirmed |
| FCopyToNewFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L115) | 115 | call | confirmed |
| FFlushDr | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L608) | 608 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L342) | 342 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 146
     */
     dlNew = DLFCHANGEFILEMASK | vobkEODChange;
     if (FWriteDrToFile (TRUE, IDFILECHANGE, pdr))
          {
          /* The write was successful - tell the caller about the
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 115
                  to a disk full condition or some I/O error.
               */
               if (!FWriteDrToFile (fSwap, IDFILENEW, pdr))
                    goto error1;
               }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 608
                            they were if the Save fails.
                         */
                         fOk = FWriteDrToFile (TRUE, IDFILENEW, pdr);
                         }
                    }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 342
BOOL PASCAL     FCreateTempFile (int, int);
BOOL PASCAL     FFreeUpDr (DR *, DL *);
BOOL PASCAL     FWriteDrToFile (BOOL, int, DR *);
BOOL PASCAL     FReadDrFromFile (BOOL, DR *, DL);
BOOL PASCAL     FGetDateDr (DT);
```

## Calls

- [_llseek](/functions/calendar/llseek) — `PASCAL _llseek( int, long, int )`
- [FCondClose](/functions/calendar/fcondclose) — `BOOL PASCAL FCondClose (fClose, idFile) BOOL fClose; /* FALSE means don't close the file, TRUE means do. */ int idFile; /* The id of the file to close. */`
- [FReopenFile](/functions/calendar/freopenfile) — `BOOL PASCAL FReopenFile (idFile, wFlags) int idFile; WORD wFlags;`
- [FWriteFile](/functions/calendar/fwritefile) — `BOOL PASCAL FWriteFile (FileHandle, pb, cb) int FileHandle; /* Handle of file to write to. */ BYTE *pb; /* Pointer to bytes to be writeen. */ WORD cb; /* COunt of bytes to write. */`
- [mylmul](/functions/calendar/mylmul) — `mylmul cProc \<PUBLIC,FAR\>`

## Related

- [CreateChangeFile](/functions/calendar/createchangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:26`)
- [DeleteChangeFile](/functions/calendar/deletechangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:51`)
- [FCreateTempFile](/functions/calendar/fcreatetempfile) (`WIN31/APPS/CALENDAR/CALFILE.C:66`)
- [FFreeUpDr](/functions/calendar/ffreeupdr) (`WIN31/APPS/CALENDAR/CALFILE.C:106`)
- [FReadDrFromFile](/functions/calendar/freaddrfromfile) (`WIN31/APPS/CALENDAR/CALFILE.C:233`)
- [FGetDateDr](/functions/calendar/fgetdatedr) (`WIN31/APPS/CALENDAR/CALFILE.C:288`)
