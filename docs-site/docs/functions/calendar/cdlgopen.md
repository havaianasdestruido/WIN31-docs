---
title: "cDlgOpen function reference · WIN31-docs"
description: "commented out unused code . Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 84 to 112 in the calendar module of WIN31-docs."
keywords: ["cDlgOpen", "cDlgOpen", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/cdlgopen"
sidebar_label: "cDlgOpen"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "cDlgOpen function reference \u00b7 WIN31-docs", "name": "cDlgOpen", "description": "commented out unused code . Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 84 to 112 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cdlgopen", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "cDlgOpen", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cdlgopen"}]}, {"@type": "SoftwareSourceCode", "name": "cDlgOpen", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L84-L112"}]}`}</script>
</Head>

# `cDlgOpen`

commented out unused code .

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L84-L112) |
| Line range | 84–112 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #if 0 |
| Source hash (SHA-256) | `cd5adb5bf92a7dee…` |
| Symbol ID | `cDlgOpen-cb567a5c` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L436-L437), lines 436–437

## Signature

```c
int PASCAL cDlgOpen(hInstance, hwndParent, idDlgIn, idEditIn, idListboxIn, idPathIn, szExtIn, cbFileNameMaxIn, szFileNameIn, rgbOpenIn, pfp) HANDLE hInstance; HWND hwndParent; int idDlgIn, idEditIn, idListboxIn, idPathIn; char *szExtIn; int cbFileNameMaxIn; char *szFileNameIn; OFSTRUCT * rgbOpenIn; int *pfp;
```

## Full definition

```c
int PASCAL cDlgOpen(hInstance, hwndParent, idDlgIn, idEditIn, idListboxIn, idPathIn,
		szExtIn, cbFileNameMaxIn, szFileNameIn, rgbOpenIn, pfp)
HANDLE	hInstance;
HWND	hwndParent;
int	idDlgIn, idEditIn, idListboxIn, idPathIn;
char	*szExtIn;
int	cbFileNameMaxIn;
char	*szFileNameIn;
OFSTRUCT *	 rgbOpenIn;
int	*pfp;
{
    BOOL    fResult;
    FARPROC lpProc;

    idEditSave = idEditIn;
    idListboxSave = idListboxIn;
    idPathSave = idPathIn;
    szExtSave = szExtIn;
    /* Limit for bytes in filename is max bytes in filename less
       space for extension and 0 terminator. */
    cbRootNameMax = cbFileNameMaxIn - CBEXTMAX - 1;
    szFileNameSave = szFileNameIn;
    rgbOpenSave = rgbOpenIn;
    pfpSave = pfp;
    lpProc = MakeProcInstance(cDlgfnOpen, hInstance);
    fResult = DialogBox(hInstance, MAKEINTRESOURCE(idDlgIn), hwndParent, lpProc );
    FreeProcInstance(lpProc);
    return fResult;
}
```

## Description

commented out unused code . L.Raman 12/12/90 */ int far DlgfnOpen(); */ void far cDlgCheckOkEnable(); */ BOOL far cDlgCheckFileName();*/ ** Display dialog box for opening files. Allow user to interact with dialogbox, change directories as necessary, and try to open file if user selects one. Automatically append extension to filename if necessary. The open dialog box contains an edit field, listbox, static field, and OK and CANCEL buttons. This routine correctly parses filenames containing KANJI characters. Input -	hInstance if app module instance handle. hwndParent is window handle of parent window idDlgIn is dialog id idEditIn is id of edit field idListboxIn is id of listbox idPathIn is id of static field which gets path name szExtIn is pointer to zero terminated string containing default extension to be added to filenames. cbFileNameMaxIn is number of bytes in edit field buffer. Output - *pfp gets value of file handle if file is opened. or -1 if file could not be opened. rgbOpenIn is initialized with file info by OpenFile() szFileNameIn gets name of selected file (fully qualified) Any leading blanks are removed from sszFileName. Trailing blanks are replaced with a 0 terminator. Returns - -1 if dialogbox() fails (out of memory). 0 if user presses cancel 1 if user enters legal filename and presses ok 2 if user enters illegal file name and presses ok

### Parameters

| Parameter | Notes |
| --- | --- |
| `hInstance` | Declared as `hInstance`. See the source comment above. |
| `hwndParent` | Declared as `hwndParent`. See the source comment above. |
| `idDlgIn` | Declared as `idDlgIn`. See the source comment above. |
| `idEditIn` | Declared as `idEditIn`. See the source comment above. |
| `idListboxIn` | Declared as `idListboxIn`. See the source comment above. |
| `idPathIn` | Declared as `idPathIn`. See the source comment above. |
| `szExtIn` | Declared as `szExtIn`. See the source comment above. |
| `cbFileNameMaxIn` | Declared as `cbFileNameMaxIn`. See the source comment above. |
| `szFileNameIn` | Declared as `szFileNameIn`. See the source comment above. |
| `rgbOpenIn` | Declared as `rgbOpenIn`. See the source comment above. |
| `pfp` | Declared as `pfp`. See the source comment above. |

### Returns

Returns a value of the declared type `int`.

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
- Global(s) declared for this file referenced by name in the body: `idEditSave`, `idListboxSave`, `idPathSave`, `szExtSave`, `szFileNameSave`, `pfpSave`, `rgbOpenSave`, `cbRootNameMax`, `hInstance`, `hwndParent`, `szExtIn`, `cbFileNameMaxIn`, `szFileNameIn`, `rgbOpenIn`, `pfp`.
- Calls detected in the body (see Calls section): `cdlgfnopen`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| OpenCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L951) | 951 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L436) | 436 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 951
     lstrcat((LPSTR)szExtension, (LPSTR)vrgsz[IDS_FILEEXTENSION]);

     wResult = cDlgOpen (vhInstance, vhwnd0, IDD_OPEN,	IDCN_EDIT,
	    	             IDCN_LISTBOX, IDCN_PATH, szExtension, CCHFILESPECMAX,
    	    	         szNewFileSpec, (OFSTRUCT *)&OFStruct[IDFILEORIGINAL], &hFile[IDFILEORIGINAL]);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 436
/* include file for common routines */

int PASCAL far cDlgOpen(HANDLE, HWND, int, int, int, int,
		char *, int, char *, OFSTRUCT *, int *);

```

## Calls

- [cDlgfnOpen](/functions/calendar/cdlgfnopen) — `int far PASCAL cDlgfnOpen(hwnd, msg, wParam, lParam) HWND hwnd; unsigned msg; WORD wParam; LONG lParam;`

## Related

- [cDlgfnOpen](/functions/calendar/cdlgfnopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:116`)
- [cDlgCheckOkEnable](/functions/calendar/cdlgcheckokenable) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:315`)
- [cDlgAddCorrectExtension](/functions/calendar/cdlgaddcorrectextension) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:327`)
- [cDlgCheckFilename](/functions/calendar/cdlgcheckfilename) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:373`)
- [cIsChLegal](/functions/calendar/cischlegal) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:509`)
- [cFSearchSpec](/functions/calendar/cfsearchspec) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:536`)
