---
title: "FCloseFile function reference · WIN31-docs"
description: "FCloseFile - close he specified file if it's open. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 639 to 652 in the calendar module of WIN31-docs."
keywords: ["FCloseFile", "FCloseFile", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fclosefile"
sidebar_label: "FCloseFile"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FCloseFile function reference \u00b7 WIN31-docs", "name": "FCloseFile", "description": "FCloseFile - close he specified file if it's open. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 639 to 652 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fclosefile", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FCloseFile", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fclosefile"}]}, {"@type": "SoftwareSourceCode", "name": "FCloseFile", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L639-L652"}]}`}</script>
</Head>

# `FCloseFile`

FCloseFile - close he specified file if it's open.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L639-L652) |
| Line range | 639–652 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `8045e60d0d5912fc…` |
| Symbol ID | `FCloseFile-bff9bacf` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L354), lines 354–354

## Signature

```c
BOOL PASCAL FCloseFile (idFile) int idFile; /* The id of the file to be closed. */
```

## Full definition

```c
BOOL PASCAL FCloseFile (idFile)
    int  idFile;        /* The id of the file to be closed. */
    {
    int FileHandle;

     if ((FileHandle = hFile[idFile]) == -1)	// Q: no valid handle?
          return (TRUE);						//   Y: no need to close file
     else
          {
          hFile[idFile] = -1;					
          _lclose(FileHandle);					// close file, 
          return TRUE;							// return success always
          }
     }
```

## Description

FCloseFile - close he specified file if it's open. Return TRUE if the file is successfully closed. Assume this happens since _lclose does not give us an error return anyway. Note - According to Chris Peters, close cannot cause a Disk Full error since it cannot cause any disk space allocation. Close does update the directory entry though. Therefore, the only the only kind of error that can occur during a close is an I/O error. Chris says most programmers do not bother to check for errors when closing files. I still think it's the prudent thing to to when closing a file that one has written to. ***/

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
- Global(s) declared for this file referenced by name in the body: `FileHandle`, `idFile`, `idFile`, `idFile`, `idFile`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FCopyToNewFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L76) | 76 | call | confirmed |
| FCopyToNewFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L77) | 77 | call | confirmed |
| FCopyToNewFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L141) | 141 | call | confirmed |
| FCopyToNewFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L142) | 142 | call | confirmed |
| FCopyToNewFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L146) | 146 | call | confirmed |
| FCopyToNewFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L147) | 147 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L324) | 324 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L703) | 703 | call | confirmed |
| FDeleteFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L770) | 770 | call | confirmed |
| FCondClose | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L853) | 853 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1061) | 1061 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1136) | 1136 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1211) | 1211 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L354) | 354 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 76
             to use the files below.
           */
          FCloseFile (idFileSource);
          FCloseFile (IDFILENEW);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 77
           */
          FCloseFile (idFileSource);
          FCloseFile (IDFILENEW);
          }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 141
      */

     FCloseFile (idFileSource);
     return (FCloseFile (IDFILENEW));

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 142

     FCloseFile (idFileSource);
     return (FCloseFile (IDFILENEW));


```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 146

error1:   /* An error occurred - close all files, and return FALSE. */
     FCloseFile (idFileSource);
     FCloseFile (IDFILENEW);
     return (FALSE);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 147
error1:   /* An error occurred - close all files, and return FALSE. */
     FCloseFile (idFileSource);
     FCloseFile (IDFILENEW);
     return (FALSE);
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 324
     /* Rename the new file. */
     fOk = FReopenFile (IDFILENEW, OF_REOPEN | OF_PROMPT | OF_CANCEL | OF_READWRITE);
     FCloseFile (IDFILENEW);

     if (!fOk || !FDosRename (OFStruct [IDFILENEW].szPathName, szOemFileSpec))
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 703
        of whether an error has occurred.
     */
     return (FCloseFile (IDFILENEW) && fOk);
     }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 770
     fOk=FReopenFile(idFile, OF_REOPEN | OF_PROMPT | OF_CANCEL |  OF_READWRITE);

     FCloseFile (idFile);
     if (fOk)
       {
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 853
         If we are, return the result of FCloseFile.
     */
     return (!fClose || FCloseFile (idFile));
     }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1061
        following if conditional to in front of it.  1 Sept 1989 clarkc */

     FCloseFile (IDFILEORIGINAL);

     OemToAnsi((LPSTR)OFStruct[IDFILEORIGINAL].szPathName, (LPSTR)szNewFileSpec);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1136
     fOk = _lread (FileHandle, (LPSTR)TddLock (), cb) == cb;
     TddUnlock ();
     FCloseFile (IDFILEORIGINAL);

     if (!fOk)
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1211
          */
     /* Make sure the file is closed. */
     FCloseFile (IDFILEORIGINAL);

     goto loadfin;
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 354
char * PASCAL   PchFileName (char *);
BOOL PASCAL     FFlushDr (VOID);
BOOL PASCAL     FCloseFile (int);
BOOL PASCAL     FWriteHeader (DD *);
BOOL PASCAL     FWriteFile (int, BYTE *, WORD);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FCopyToNewFile](/functions/calendar/fcopytonewfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:34`)
- [FSaveFile](/functions/calendar/fsavefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:155`)
- [Reconnect](/functions/calendar/reconnect) (`WIN31/APPS/CALENDAR/CALFILE2.C:443`)
- [GetDrive](/functions/calendar/getdrive) (`WIN31/APPS/CALENDAR/CALFILE2.C:506`)
- [FFlushDr](/functions/calendar/fflushdr) (`WIN31/APPS/CALENDAR/CALFILE2.C:540`)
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
