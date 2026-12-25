---
title: "DeleteChangeFile function reference · WIN31-docs"
description: "DeleteChangeFile - delete the change file if there is one. Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 51 to 59 in the calendar module of WIN31-docs."
keywords: ["DeleteChangeFile", "DeleteChangeFile", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/deletechangefile"
sidebar_label: "DeleteChangeFile"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DeleteChangeFile function reference \u00b7 WIN31-docs", "name": "DeleteChangeFile", "description": "DeleteChangeFile - delete the change file if there is one. Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 51 to 59 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deletechangefile", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DeleteChangeFile", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deletechangefile"}]}, {"@type": "SoftwareSourceCode", "name": "DeleteChangeFile", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L51-L59"}]}`}</script>
</Head>

# `DeleteChangeFile`

DeleteChangeFile - delete the change file if there is one.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L51-L59) |
| Line range | 51–59 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `f4009d68f5f1800a…` |
| Symbol ID | `DeleteChangeFile-9fd0306c` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L339), lines 339–339

## Signature

```c
VOID PASCAL DeleteChangeFile ()
```

## Full definition

```c
VOID PASCAL DeleteChangeFile ()
     {
     if (vfChangeFile)
          {
          /* Ignore errors since callers don't care about them. */
          vfChangeFile = FALSE;
          FDeleteFile (IDFILECHANGE);
          }
     }
```

## Description

DeleteChangeFile - delete the change file if there is one. ****/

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
- Calls detected in the body (see Calls section): `fdeletefile`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L224) | 224 | call | confirmed |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L242) | 242 | call | confirmed |
| CreateChangeFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L31) | 31 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L339) | 339 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 224
		       or they have already been saved.
		    */
		    DeleteChangeFile ();

                    WinHelp(hwnd, vszHelpFile, HELP_QUIT, 0L);
```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 242
	       /* If wParam is TRUE, we are never coming back again. */
               if (wParam)
                    DeleteChangeFile ();
		    /* Get rid of the change file - ignore errors since
		       there is nothing to be done about it now and the
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 31
        since we will be creating a new one, and that's the important one.
     */
     DeleteChangeFile ();

     /* Set the end-of-data of the change file to block 0. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 339
/* From calfile.c : */
VOID PASCAL     CreateChangeFile (VOID);
VOID PASCAL     DeleteChangeFile (VOID);
BOOL PASCAL     FCreateTempFile (int, int);
BOOL PASCAL     FFreeUpDr (DR *, DL *);
```

## Calls

- [FDeleteFile](/functions/calendar/fdeletefile) — `BOOL PASCAL FDeleteFile (idFile) int idFile;`

## Related

- [CreateChangeFile](/functions/calendar/createchangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:26`)
- [FCreateTempFile](/functions/calendar/fcreatetempfile) (`WIN31/APPS/CALENDAR/CALFILE.C:66`)
- [FFreeUpDr](/functions/calendar/ffreeupdr) (`WIN31/APPS/CALENDAR/CALFILE.C:106`)
- [FWriteDrToFile](/functions/calendar/fwritedrtofile) (`WIN31/APPS/CALENDAR/CALFILE.C:167`)
- [FReadDrFromFile](/functions/calendar/freaddrfromfile) (`WIN31/APPS/CALENDAR/CALFILE.C:233`)
- [FGetDateDr](/functions/calendar/fgetdatedr) (`WIN31/APPS/CALENDAR/CALFILE.C:288`)
