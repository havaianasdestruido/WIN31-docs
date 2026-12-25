---
title: "cDlgCheckFilename function reference · WIN31-docs"
description: "** Check for legal filename. Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 373 to 505 in the calendar module of WIN31-docs."
keywords: ["cDlgCheckFilename", "cDlgCheckFilename", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/cdlgcheckfilename"
sidebar_label: "cDlgCheckFilename"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "cDlgCheckFilename function reference \u00b7 WIN31-docs", "name": "cDlgCheckFilename", "description": "** Check for legal filename. Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 373 to 505 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cdlgcheckfilename", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "cDlgCheckFilename", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cdlgcheckfilename"}]}, {"@type": "SoftwareSourceCode", "name": "cDlgCheckFilename", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L373-L505"}]}`}</script>
</Head>

# `cDlgCheckFilename`

** Check for legal filename.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L373-L505) |
| Line range | 373–505 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #if 0 |
| Source hash (SHA-256) | `7a22c54c7e1c3c55…` |
| Symbol ID | `cDlgCheckFilename-6ab6a085` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L439), lines 439–439

## Signature

```c
BOOL PASCAL cDlgCheckFilename(pch) register char *pch;
```

## Full definition

```c
BOOL  PASCAL cDlgCheckFilename(pch)
register char	*pch;
{
#ifndef CRISPY

    OFSTRUCT	ofT;
    return (OpenFile((LPSTR)pch, (LPOFSTRUCT)&ofT, OF_PARSE) == 0);
}
#else


    int     cchFN;
    register int     cchT;
    char	*pchIn;
    char	*pchFirst;
    char	*pchSave;
    int     s;
    BOOL	fBackSlash;

    s = 0;
    fBackSlash = FALSE;
    pchIn = pch;
    for (;; pch = (char *)AnsiNext((LPSTR)pch)) {

	switch (s) {

	/* Trim leading blanks */
	case 0:
	    if (*pch == ' ')
		break;

	    if (*pch == '\\') {
		pchFirst = pch;
		cchT = 0;
		s = 2;
	    } else if (*pch == 0 || !cIsChLegal(*pch)) {
		return FALSE;

	    } else {
		pchFirst = pch;
		cchT = 1;
		if (*pch == '.')
		    s = 5;
		else
		    s = 1;
	    }
	    break;

	/* Volume, drive, subdirectory	node or filename */
	case 1:
	    if (*pch == ':' && cchT == 1) {
		if (*(pch-1) < 'A' || *(pch-1) > 'Z')
		    return FALSE;
		s = 2;
		cchT--;
	    } else if (*pch == '\\') {
		if (*(pch+1) == '\\')
		    return FALSE;
		cchT = 0;
	     } else if (*pch == '.') {
		cchT = 0;
		s = 3;
	    } else if (!cIsChLegal(*pch))
		return FALSE;
	    else if (*pch == 0)
		goto RetGood;
	    else if (cchT++) {
		s++;
	    }
	    break;

	/* sub directory node or filename */
	case 2:
	    if (*pch == '\\') {
		if (*(pch+1) == '\\')
		    return FALSE;
		fBackSlash = TRUE;
		cchT = 0;
	    } else if (*pch == '.') {
		if (*pch+1 == '.') {
		    if (fBackSlash || cchT)
			return FALSE;
		    s = 5;
		    cchT = 1;
		} else {
		    s++;
		    cchT = 0;
		}
	    } else if (*pch == 0)
		goto RetGood;
	    else if (cchT++ > 7 || *pch == ' ' || !IsChLegal(*pch))
		return FALSE;
	    break;

	/* up to three characters in extension */
	case 3:
	    if (*pch == 0) {
		goto   RetGood;
	    }

	    if (cchT++ > 2 || *pch == '.' || !IsChLegal(*pch))
		return FALSE;

	    if (*pch == ' ') {
		pchSave = pch;
		s++;
	    }
	    break;

	/* Trim trailing blanks */
	case 4:
	    if (*pch == 0) {
		*pchSave = 0;
		goto RetGood;
	    } else if (*pch != ' ')
		return FALSE;
	    break;

	/* check for ..\ */
	case 5:
	    if (*pch++ != '.' || *pch != '\\')
		return FALSE;
	    cchT = 0;
	    fBackSlash = TRUE;
	    s = 2;
	    break;
	}
    }
RetGood:
    if (pchFirst != pchIn)
	lstrcpy((LPSTR)pchIn, (LPSTR)pchFirst);
    return TRUE;
}
```

## Description

** Check for legal filename. Strip leading blanks and 0 terminate */

### Parameters

| Parameter | Notes |
| --- | --- |
| `pch` | Declared as `pch`. See the source comment above. |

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
- Build conditions enclosing this definition: #if 0.
- Global(s) declared for this file referenced by name in the body: `pch`, `cchFN`, `cchT`, `pchIn`, `pchFirst`, `pchSave`, `s`, `fBackSlash`, `TRUE`, `pch`, `FALSE`, `FALSE`.
- Calls detected in the body (see Calls section): `cischlegal`, `lstrcpy`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| cDlgfnOpen | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L201) | 201 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L439) | 439 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 201
		   name, try to open the file. */
		AnsiUpper((LPSTR)szFileNameSave);
		if (cDlgCheckFileName(szFileNameSave)) {
		    result = 1;
		    *pfpSave = OpenFile((LPSTR)szFileNameSave, (LPOFSTRUCT)rgbOpenSave, OF_PROMPT+OF_CANCEL);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 439
		char *, int, char *, OFSTRUCT *, int *);

BOOL PASCAL   far cDlgCheckFileName(char *);
void PASCAL   far DlgCheckOkEnable(HWND, int, unsigned);
int  PASCAL   far GetPrinterDC(VOID);
```

## Calls

- [cIsChLegal](/functions/calendar/cischlegal) — `BOOL PASCAL cIsChLegal(ch) int ch;`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`

## Related

- [cDlgOpen](/functions/calendar/cdlgopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:84`)
- [cDlgfnOpen](/functions/calendar/cdlgfnopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:116`)
- [cDlgCheckOkEnable](/functions/calendar/cdlgcheckokenable) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:315`)
- [cDlgAddCorrectExtension](/functions/calendar/cdlgaddcorrectextension) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:327`)
- [cIsChLegal](/functions/calendar/cischlegal) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:509`)
- [cFSearchSpec](/functions/calendar/cfsearchspec) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:536`)
