---
title: "ProcessShellOptions function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALINIT.C, lines 653–714. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 653 to 714 in the calendar module of"
keywords: ["ProcessShellOptions", "ProcessShellOptions", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/processshelloptions"
sidebar_label: "ProcessShellOptions"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ProcessShellOptions function reference \u00b7 WIN31-docs", "name": "ProcessShellOptions", "description": "Function defined in WIN31/APPS/CALENDAR/CALINIT.C, lines 653\u2013714. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 653 to 714 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/processshelloptions", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ProcessShellOptions", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/processshelloptions"}]}, {"@type": "SoftwareSourceCode", "name": "ProcessShellOptions", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L653-L714"}]}`}</script>
</Head>

# `ProcessShellOptions`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALINIT.C, lines 653–714.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L653-L714) |
| Line range | 653–714 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `c3d1153f4c331015…` |
| Symbol ID | `ProcessShellOptions-a2704550` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L26-L27), lines 26–27

## Signature

```c
BOOL PASCAL ProcessShellOptions( LPSTR lpszCmdLine,HWND hwnd)
```

## Full definition

```c
BOOL PASCAL	ProcessShellOptions(
	LPSTR lpszCmdLine,HWND hwnd)
{
	char szFileName[170];
	HANDLE hTempFile;

	AnsiUpper(lpszCmdLine);

	while (*lpszCmdLine == ' ' || *lpszCmdLine == '\t')
    		lpszCmdLine++;

	if (lpszCmdLine[0] != '/' || lpszCmdLine[1] != 'P')
		return FALSE;

	lpszCmdLine += 2;

	// skip blanks
    while (*lpszCmdLine == ' ' || *lpszCmdLine == '\t')
    	lpszCmdLine++;
   
	if (!*lpszCmdLine)
		return FALSE;

    /* Get the filename. */
	lstrcpy((LPSTR)szFileName, lpszCmdLine);
	AddDefExt(szFileName);
#if 0
	ShowWindow(hwnd,SW_SHOWMINNOACTIVE);
#else
/* Show normal size, as per 3.1 style guidelines.  29 July 1991  Clark Cyr */
	CleanSlate (TRUE);
	ShowWindow(hwnd, SW_NORMAL);
#endif

	hTempFile = hFile[IDFILEORIGINAL] = OpenFile (szFileName, &OFStruct [IDFILEORIGINAL], 
			OF_READ);

	LoadCal();

	if (hTempFile == -1)
	{
    	MessageBox(NULL,(LPSTR)vszFileNotFound,NULL, MB_OK|MB_ICONEXCLAMATION);
		return TRUE;
	}

	
	// need to set the first and last dates for which appts have to be 
	// printed. 
	// Since the data structures are utterly incomprehensible,
	// the following method appeared to provide the easiest solution
	vdtFrom = DTFIRST;		// from 1/1/1980 
	vdtTo = DTLAST;			// to December 31, 2099. 

    FSearchTdd (vdtFrom, &vitddFirst);	// first day in the file
    FSearchTdd (vdtTo, &vitddMax);		// last day in the file

/* Bug 10922:  Bring up the dialog before printing.  10 Sept 1991  Clark Cyr */
       if (FDoDialog (IDD_PRINT))
   	   Print ();

	return TRUE;
}
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `lpszCmdLine` | Declared in the signature as `LPSTR lpszCmdLine`. No further role is stated in the source comments. |
| `hwnd` | Declared in the signature as `HWND hwnd`. No further role is stated in the source comments. |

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

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `lpszCmdLine`.
- Calls detected in the body (see Calls section): `lstrcpy`, `adddefext`, `cleanslate`, `loadcal`, `fsearchtdd`, `fdodialog`, `print`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L26) | 26 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L612) | 612 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 26
#define GSM(SM) GetSystemMetrics(SM)

BOOL PASCAL	ProcessShellOptions(
	LPSTR lpszCmdLine,HWND hwnd);

```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 612
     CalWinIniChange();

	if (ProcessShellOptions(lpszCmdLine,vhwnd0))
	{
		PostMessage(vhwnd0, WM_CLOSE, 0, 0L);
```

## Calls

- [AddDefExt](/functions/calendar/adddefext) — `VOID PASCAL AddDefExt (sz) LPSTR sz;`
- [CleanSlate](/functions/calendar/cleanslate) — `VOID PASCAL CleanSlate (fShowDate) BOOL fShowDate;`
- [FDoDialog](/functions/calendar/fdodialog) — `BOOL PASCAL FDoDialog (idd) int idd; /* Dialog id */`
- [FSearchTdd](/functions/calendar/fsearchtdd) — `BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */`
- [LoadCal](/functions/calendar/loadcal) — `VOID PASCAL LoadCal ()`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`
- [Print](/functions/calendar/print) — `VOID FAR PASCAL Print ()`

## Related

- [DeletePrintHandles](/functions/calendar/deleteprinthandles) (`WIN31/APPS/CALENDAR/CALINIT.C:31`)
- [CalInit](/functions/calendar/calinit) (`WIN31/APPS/CALENDAR/CALINIT.C:41`)
- [AllocDr](/functions/calendar/allocdr) (`WIN31/APPS/CALENDAR/CALINIT.C:718`)
- [LoadBitmaps](/functions/calendar/loadbitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:736`)
- [DeleteBitmaps](/functions/calendar/deletebitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:749`)
- [CalTerminate](/functions/calendar/calterminate) (`WIN31/APPS/CALENDAR/CALINIT.C:764`)
