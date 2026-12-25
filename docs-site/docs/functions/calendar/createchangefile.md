---
title: "CreateChangeFile function reference · WIN31-docs"
description: "CreateChangeFile *****/ Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 26 to 45 in the calendar module of WIN31-docs. Signature VOID PASCAL CreateChangeFile ()."
keywords: ["CreateChangeFile", "CreateChangeFile", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/createchangefile"
sidebar_label: "CreateChangeFile"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CreateChangeFile function reference \u00b7 WIN31-docs", "name": "CreateChangeFile", "description": "CreateChangeFile *****/ Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 26 to 45 in the calendar module of WIN31-docs. Signature VOID PASCAL CreateChangeFile ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/createchangefile", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CreateChangeFile", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/createchangefile"}]}, {"@type": "SoftwareSourceCode", "name": "CreateChangeFile", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L26-L45"}]}`}</script>
</Head>

# `CreateChangeFile`

CreateChangeFile *****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L26-L45) |
| Line range | 26–45 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `5fc0b7c3d26f8a0f…` |
| Symbol ID | `CreateChangeFile-48437ddb` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L338), lines 338–338

## Signature

```c
VOID PASCAL CreateChangeFile ()
```

## Full definition

```c
VOID PASCAL CreateChangeFile ()
     {
     /* If there is already a change file, delete it, ignoring any errors
        since we will be creating a new one, and that's the important one.
     */
     DeleteChangeFile ();

     /* Set the end-of-data of the change file to block 0. */
     vobkEODChange = 0;

     /* By passing the drive letter as 0 we tell GetTempFileName
        to decide where to put the temp file.
     */
     if (!(vfChangeFile = FCreateTempFile (IDFILECHANGE, 0)))
          {
          /* Post error saying edits will not be recorded. */
          AlertBox (vszNoCreateChangeFile, (char *)NULL,
           MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
          }
     }
```

## Description

CreateChangeFile *****/

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `VOID`.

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
- Calls detected in the body (see Calls section): `deletechangefile`, `fcreatetempfile`, `alertbox`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L378) | 378 | call | confirmed |
| CleanSlate | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L920) | 920 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L338) | 338 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 378
        remote, and in any case the result is not catastrophic.
      */
     CreateChangeFile ();

     /* Everything is clean now. */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 920
        first time.
     */
     CreateChangeFile ();

     /* Go into day mode for today.  Set the selected month to an
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 338

/* From calfile.c : */
VOID PASCAL     CreateChangeFile (VOID);
VOID PASCAL     DeleteChangeFile (VOID);
BOOL PASCAL     FCreateTempFile (int, int);
```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [DeleteChangeFile](/functions/calendar/deletechangefile) — `VOID PASCAL DeleteChangeFile ()`
- [FCreateTempFile](/functions/calendar/fcreatetempfile) — `BOOL PASCAL FCreateTempFile (idFile, iDrive) int idFile; int iDrive; /* 0 means let GetTempFileName decide where to put the temp file. Otherwise, this is the drive letter, and it should also have the TF_FORCEDRIVE bit set to make sure that the temp file is created on the specified drive. */`

## Related

- [DeleteChangeFile](/functions/calendar/deletechangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:51`)
- [FCreateTempFile](/functions/calendar/fcreatetempfile) (`WIN31/APPS/CALENDAR/CALFILE.C:66`)
- [FFreeUpDr](/functions/calendar/ffreeupdr) (`WIN31/APPS/CALENDAR/CALFILE.C:106`)
- [FWriteDrToFile](/functions/calendar/fwritedrtofile) (`WIN31/APPS/CALENDAR/CALFILE.C:167`)
- [FReadDrFromFile](/functions/calendar/freaddrfromfile) (`WIN31/APPS/CALENDAR/CALFILE.C:233`)
- [FGetDateDr](/functions/calendar/fgetdatedr) (`WIN31/APPS/CALENDAR/CALFILE.C:288`)
