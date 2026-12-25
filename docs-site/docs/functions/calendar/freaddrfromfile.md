---
title: "FReadDrFromFile function reference · WIN31-docs"
description: "FReadDrFromFile ****/ Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 233 to 281 in the calendar module of WIN31-docs. Signature BOOL PASCAL FReadDrFromFile"
keywords: ["FReadDrFromFile", "FReadDrFromFile", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/freaddrfromfile"
sidebar_label: "FReadDrFromFile"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FReadDrFromFile function reference \u00b7 WIN31-docs", "name": "FReadDrFromFile", "description": "FReadDrFromFile ****/ Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 233 to 281 in the calendar module of WIN31-docs. Signature BOOL PASCAL FReadDrFromFile", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/freaddrfromfile", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FReadDrFromFile", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/freaddrfromfile"}]}, {"@type": "SoftwareSourceCode", "name": "FReadDrFromFile", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L233-L281"}]}`}</script>
</Head>

# `FReadDrFromFile`

FReadDrFromFile ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L233-L281) |
| Line range | 233–281 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `56601978d1d443ea…` |
| Symbol ID | `FReadDrFromFile-f534f39c` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L343), lines 343–343

## Signature

```c
BOOL PASCAL FReadDrFromFile (fOpenClose, pdr, dl) BOOL fOpenClose; /* If TRUE, the file must be opened and then closed. If FALSE, the file is already open and should be left open. */ DL dl; /* File location of date. */ DR *pdr; /* Where to read it into. */
```

## Full definition

```c
BOOL PASCAL FReadDrFromFile (fOpenClose, pdr, dl)
     BOOL fOpenClose;         /* If TRUE, the file must be opened and then closed.
                                 If FALSE, the file is already open and should be
                                 left open.
                              */
     DL   dl;                 /* File location of date. */
     DR   *pdr;               /* Where to read it into. */
     {
     int  idFile;
     int  FileHandle;
     WORD cbData;
     OBK  obk;
     BOOL fOk;

     /* Assume we will be reading from the original file. */
     idFile = IDFILEORIGINAL;

     /* Separate the block offset, and switch to the change file if the
        change file flag is set in the DL.
     */
     obk = dl & DLOBKMASK;
     if (dl & DLFCHANGEFILEMASK)
          idFile = IDFILECHANGE;

     /* Try to reopen the file. */
     if (fOpenClose && !FReopenFile (idFile, OF_PROMPT | OF_CANCEL | OF_REOPEN
                                     | OF_READ))
          return (FALSE);



     /* Reopen was successful - seek to the beginning of the DR, and
        read its header in order to know how much data there is.
      */

     if (_llseek (FileHandle = hFile [idFile], (LONG)mylmul(CBBK, obk), 0) == -1
          || _lread (FileHandle, (LPSTR)pdr, CBDRHEAD) != CBDRHEAD)
          {
          FCondClose (fOpenClose, idFile);
          return (FALSE);
          }

     /* Header was successfully read.  Now read in the rest. */
     cbData = pdr -> cbNotes + pdr -> cbTqr;
     fOk = _lread (FileHandle, (LPSTR)pdr + CBDRHEAD, cbData) == cbData;

     /* Close the file. */
     return (FCondClose (fOpenClose, idFile) && fOk);
     }
```

## Description

FReadDrFromFile ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `fOpenClose` | Declared as `fOpenClose`. See the source comment above. |
| `pdr` | Declared as `pdr`. See the source comment above. |
| `dl` | Declared as `dl`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `idFile`, `pdr`, `fOpenClose`, `idFile`, `pdr`, `fOpenClose`, `dl`, `pdr`.
- Calls detected in the body (see Calls section): `freopenfile`, `_llseek`, `mylmul`, `fcondclose`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| ReadTempDr | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L504) | 504 | call | confirmed |
| FGetDateDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L414) | 414 | call | confirmed |
| FCopyToNewFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L96) | 96 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L343) | 343 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 504
     pdr = PdrLock (idr);

     if (!FReadDrFromFile (TRUE, pdr, dl))
          {
          /* ??? Error trying to read date - what now? */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 414
     else
          {
          if (!FReadDrFromFile (TRUE, pdr, dlTarget))
               {
               /* Mark the DR as still not in use. */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 96
                   || !(dl & DLFCHANGEFILEMASK) && idFileSource == IDFILEORIGINAL))
               {
               if (!FReadDrFromFile (fSwap, pdr, dl))
                    {
                    /* An error occurred,
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 343
BOOL PASCAL     FFreeUpDr (DR *, DL *);
BOOL PASCAL     FWriteDrToFile (BOOL, int, DR *);
BOOL PASCAL     FReadDrFromFile (BOOL, DR *, DL);
BOOL PASCAL     FGetDateDr (DT);

```

## Calls

- [_llseek](/functions/calendar/llseek) — `PASCAL _llseek( int, long, int )`
- [FCondClose](/functions/calendar/fcondclose) — `BOOL PASCAL FCondClose (fClose, idFile) BOOL fClose; /* FALSE means don't close the file, TRUE means do. */ int idFile; /* The id of the file to close. */`
- [FReopenFile](/functions/calendar/freopenfile) — `BOOL PASCAL FReopenFile (idFile, wFlags) int idFile; WORD wFlags;`
- [mylmul](/functions/calendar/mylmul) — `mylmul cProc \<PUBLIC,FAR\>`

## Related

- [CreateChangeFile](/functions/calendar/createchangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:26`)
- [DeleteChangeFile](/functions/calendar/deletechangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:51`)
- [FCreateTempFile](/functions/calendar/fcreatetempfile) (`WIN31/APPS/CALENDAR/CALFILE.C:66`)
- [FFreeUpDr](/functions/calendar/ffreeupdr) (`WIN31/APPS/CALENDAR/CALFILE.C:106`)
- [FWriteDrToFile](/functions/calendar/fwritedrtofile) (`WIN31/APPS/CALENDAR/CALFILE.C:167`)
- [FGetDateDr](/functions/calendar/fgetdatedr) (`WIN31/APPS/CALENDAR/CALFILE.C:288`)
