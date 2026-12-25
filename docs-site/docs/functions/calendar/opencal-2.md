---
title: "OpenCal function reference · WIN31-docs (calfile2)"
description: "Function defined in WIN31/APPS/CALENDAR/CALFILE2.C, lines 974–1016. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 974 to 1016 in the calendar module of"
keywords: ["OpenCal", "OpenCal", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/opencal-2"
sidebar_label: "OpenCal"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "OpenCal function reference \u00b7 WIN31-docs (calfile2)", "name": "OpenCal", "description": "Function defined in WIN31/APPS/CALENDAR/CALFILE2.C, lines 974\u20131016. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 974 to 1016 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/opencal-2", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "OpenCal", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/opencal-2"}]}, {"@type": "SoftwareSourceCode", "name": "OpenCal", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L974-L1016"}]}`}</script>
</Head>

# `OpenCal`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALFILE2.C, lines 974–1016.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L974-L1016) |
| Line range | 974–1016 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `6a2c0def8c8c2787…` |
| Symbol ID | `OpenCal-988537fa` |

## Signature

```c
VOID PASCAL OpenCal ()
```

## Full definition

```c
VOID PASCAL OpenCal ()
{
     char szNewFileSpec [CCHFILESPECMAX] = "";
     extern char szLastDir[];

     
     /* set up the variable fields of the OPENFILENAME struct. (the constant
      * fields have been sel in CalInit()
      */
     vOFN.lpstrFile	    = szNewFileSpec;
     vOFN.lpstrInitialDir   = szLastDir;
     vOFN.lpstrTitle	    = vszOpenCaption;

     /* OFN_FILEMUSTEXIST added 4 March 1991.  clarkc */
     if (vfOpenFileReadOnly)
         vOFN.Flags 	    = OFN_READONLY | OFN_FILEMUSTEXIST;
     else
         vOFN.Flags 	    = OFN_FILEMUSTEXIST;

     /* All long pointers should be defined immediately before the call.
      * L.Raman - 2/12/91
      */
     vOFN.lpstrFilter	    = (LPSTR)vszFilterSpec;
     vOFN.lpstrCustomFilter = (LPSTR)vszCustFilterSpec;
     vOFN.lpstrDefExt 	    = vszFileExtension + 1;   /* point to "CAL" */

     LockData(0);
     if ( GetOpenFileName ((LPOPENFILENAME)&vOFN)){

	 /* set the read-only flag depending on the state of Flags field */
	 vfOpenFileReadOnly = (vOFN.Flags & OFN_READONLY ? TRUE : FALSE);
	 hFile [IDFILEORIGINAL] = OpenFile ( vOFN.lpstrFile,
					     (LPOFSTRUCT)&OFStruct [IDFILEORIGINAL],
					     0);
	 LoadCal ();
     }
     if(CommDlgExtendedError())
     	 AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);


     /* GetOpenFileName doesn't return if the supplied filename is bad */
     UnlockData(0);
}
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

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

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Calls detected in the body (see Calls section): `opencal`, `loadcal`, `alertbox`.

## Used by

No references found in the documented scope. This does **not** mean the function is dead code: callers outside the generated module scope, indirect dispatch, and binary-only callers are not counted here.

## Usage examples

No use sites were detected in the documented scope.

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [LoadCal](/functions/calendar/loadcal) — `VOID PASCAL LoadCal ()`
- [OpenCal](/functions/calendar/opencal) — `VOID PASCAL OpenCal ()`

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
- [SetTitle](/functions/calendar/settitle) (`WIN31/APPS/CALENDAR/CALFILE2.C:800`)
- [FCondClose](/functions/calendar/fcondclose) (`WIN31/APPS/CALENDAR/CALFILE2.C:846`)
- [CleanSlate](/functions/calendar/cleanslate) (`WIN31/APPS/CALENDAR/CALFILE2.C:861`)
- [OpenCal](/functions/calendar/opencal) (`WIN31/APPS/CALENDAR/CALFILE2.C:942`)
- [LoadCal](/functions/calendar/loadcal) (`WIN31/APPS/CALENDAR/CALFILE2.C:1021`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
