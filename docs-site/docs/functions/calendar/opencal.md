---
title: "OpenCal function reference · WIN31-docs"
description: "old version commented out - L.Raman */ OpenCal - open a calendar file. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 942 to 971 in the calendar module of"
keywords: ["OpenCal", "OpenCal", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/opencal"
sidebar_label: "OpenCal"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "OpenCal function reference \u00b7 WIN31-docs", "name": "OpenCal", "description": "old version commented out - L.Raman */ OpenCal - open a calendar file. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 942 to 971 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/opencal", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "OpenCal", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/opencal"}]}, {"@type": "SoftwareSourceCode", "name": "OpenCal", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L942-L971"}]}`}</script>
</Head>

# `OpenCal`

old version commented out - L.Raman */ OpenCal - open a calendar file.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L942-L971) |
| Line range | 942–971 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #if 0 |
| Source hash (SHA-256) | `f56983d9ae471517…` |
| Symbol ID | `OpenCal-4cfa54f3` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L362), lines 362–362

## Signature

```c
VOID PASCAL OpenCal ()
```

## Full definition

```c
VOID PASCAL OpenCal ()
     {
     char szNewFileSpec [CCHFILESPECMAX];
     int wResult;
     char szExtension[8];

     lstrcpy((LPSTR)szExtension, (LPSTR)"\\*");
     lstrcat((LPSTR)szExtension, (LPSTR)vrgsz[IDS_FILEEXTENSION]);

     wResult = cDlgOpen (vhInstance, vhwnd0, IDD_OPEN,	IDCN_EDIT,
	    	             IDCN_LISTBOX, IDCN_PATH, szExtension, CCHFILESPECMAX,
    	    	         szNewFileSpec, (OFSTRUCT *)&OFStruct[IDFILEORIGINAL], &hFile[IDFILEORIGINAL]);


     switch (wResult)
        {
	case 1: /* hit ok, legal name */
            LoadCal ();
            break;

	case 2:  /*hit ok, illegal name */
            AlertBox (vszBadFileName, szNewFileSpec, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
            break;

	case -1:  /*out of memory   */
            AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);
	    break;
         }

     }
```

## Description

old version commented out - L.Raman */ OpenCal - open a calendar file. ****/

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
- Build conditions enclosing this definition: #if 0.
- Calls detected in the body (see Calls section): `lstrcpy`, `lstrcat`, `cdlgopen`, `loadcal`, `alertbox`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L73) | 73 | call | confirmed |
| OpenCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L974) | 974 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L362) | 362 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 73
                   {
                   vfOpenFileReadOnly = FALSE;  /* in case earlier file was readonly */
                   OpenCal ();
                   }
	       break;
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 974
#endif

VOID PASCAL OpenCal ()
{
     char szNewFileSpec [CCHFILESPECMAX] = "";
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 362
BOOL PASCAL     FCondClose (BOOL, BOOL);
VOID PASCAL     CleanSlate (BOOL);
VOID PASCAL     OpenCal (VOID);
VOID PASCAL     LoadCal (VOID);

```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [cDlgOpen](/functions/calendar/cdlgopen) — `int PASCAL cDlgOpen(hInstance, hwndParent, idDlgIn, idEditIn, idListboxIn, idPathIn, szExtIn, cbFileNameMaxIn, szFileNameIn, rgbOpenIn, pfp) HANDLE hInstance; HWND hwndParent; int idDlgIn, idEditIn, idListboxIn, idPathIn; char *szExtIn; int cbFileNameMaxIn; char *szFileNameIn; OFSTRUCT * rgbOpenIn; int *pfp;`
- [LoadCal](/functions/calendar/loadcal) — `VOID PASCAL LoadCal ()`
- [lstrcat](/functions/calc/lstrcat) — `PASCAL lstrcat (LPSTR, LPSTR)`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`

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
- [OpenCal](/functions/calendar/opencal-2) (`WIN31/APPS/CALENDAR/CALFILE2.C:974`)
- [LoadCal](/functions/calendar/loadcal) (`WIN31/APPS/CALENDAR/CALFILE2.C:1021`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
