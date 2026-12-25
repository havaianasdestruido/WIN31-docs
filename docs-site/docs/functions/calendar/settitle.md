---
title: "SetTitle function reference · WIN31-docs"
description: "SetTitle ****/ Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 800 to 839 in the calendar module of WIN31-docs. Signature VOID PASCAL SetTitle (sz) char *sz;."
keywords: ["SetTitle", "SetTitle", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/settitle"
sidebar_label: "SetTitle"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetTitle function reference \u00b7 WIN31-docs", "name": "SetTitle", "description": "SetTitle ****/ Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 800 to 839 in the calendar module of WIN31-docs. Signature VOID PASCAL SetTitle (sz) char *sz;.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/settitle", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "SetTitle", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/settitle"}]}, {"@type": "SoftwareSourceCode", "name": "SetTitle", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L800-L839"}]}`}</script>
</Head>

# `SetTitle`

SetTitle ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L800-L839) |
| Line range | 800–839 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `f4ef396ac312cc2f…` |
| Symbol ID | `SetTitle-e38839c7` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L359), lines 359–359

## Signature

```c
VOID PASCAL SetTitle (sz) char *sz;
```

## Full definition

```c
VOID PASCAL SetTitle (sz)
     char *sz;
     {
     /* We know that the sz we are being passed has been through
        DlgCheckFilename at some point, so it has to contain a valid
        filename and extension and no longer has any trailing blanks.
        Therefore we know that this buffer is large enough.
     */
     char szWindowText [CCHSZWINDOWTEXTMAX];

#if 0
     /* This is either untitled or the name of the current calendar file. */
     CopySz (vszFileSpec, sz);
/*   #else */
     /* make vszFileSpec always hold an ANSI name.  this is the only
      * place where it gets set. 31-Oct-1987. davidhab.
      */
     OemToAnsi((LPSTR)sz, (LPSTR)vszFileSpec);
#endif

     /* Set the flag indicating if there is an open calendar file. */
     if (vfOriginalFile = sz != vszUntitled)
          {
          /* Convert file name to upper case.  Note - "(untitled)" should
             not be converted to upper case.  (Note - neither to ANSI. fgd 9/21/89)
          */
          OemToAnsi((LPSTR)sz, (LPSTR)vszFileSpec);
          AnsiUpper ((LPSTR)vszFileSpec);
          }

     else
        CopySz (vszFileSpec, sz);


     /* Strip the path name, build the title string,
        and tell Windows about it.
     */
     CopySz (CopySz (szWindowText, vszCalendarDash), PFileInPath (vszFileSpec));
     SetWindowText (vhwnd0, (LPSTR)szWindowText);
     }
```

## Description

SetTitle ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `sz` | Declared as `sz`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PFileInPath`, `sz`, `sz`, `sz`.
- Calls detected in the body (see Calls section): `copysz`, `pfileinpath`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L384) | 384 | call | confirmed |
| CleanSlate | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L908) | 908 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1165) | 1165 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L359) | 359 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 384

     /* Set the new title. */
     SetTitle (szOemFileSpec);

     /* The waiting is over. */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 908

     /* Say there is no current file. */
     SetTitle (vszUntitled);

     /* Delete old change file (if there is one), and create the new
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1165

     /* The load went Ok - make this the open calendar file. */
     SetTitle ((char *)OFStruct [IDFILEORIGINAL].szPathName);

loadfin:
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 359
BOOL PASCAL     FDeleteFile (int);
BOOL PASCAL     FReopenFile (int, WORD);
VOID PASCAL     SetTitle (char *);
BOOL PASCAL     FCondClose (BOOL, BOOL);
VOID PASCAL     CleanSlate (BOOL);
```

## Calls

- [CopySz](/functions/calendar/copysz) — `char * PASCAL CopySz (szDst, szSrc) char *szDst; char *szSrc;`
- [PFileInPath](/functions/calendar/pfileinpath) — `char * PASCAL PFileInPath(sz) register char *sz;`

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
- [FReopenFile](/functions/calendar/freopenfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:786`)
- [FCondClose](/functions/calendar/fcondclose) (`WIN31/APPS/CALENDAR/CALFILE2.C:846`)
- [CleanSlate](/functions/calendar/cleanslate) (`WIN31/APPS/CALENDAR/CALFILE2.C:861`)
- [OpenCal](/functions/calendar/opencal) (`WIN31/APPS/CALENDAR/CALFILE2.C:942`)
- [OpenCal](/functions/calendar/opencal-2) (`WIN31/APPS/CALENDAR/CALFILE2.C:974`)
- [LoadCal](/functions/calendar/loadcal) (`WIN31/APPS/CALENDAR/CALFILE2.C:1021`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
