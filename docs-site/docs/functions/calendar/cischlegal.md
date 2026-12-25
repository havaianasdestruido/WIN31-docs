---
title: "cIsChLegal function reference · WIN31-docs"
description: "** Check for legal MS-DOS filename characters. Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 509 to 532 in the calendar module of WIN31-docs."
keywords: ["cIsChLegal", "cIsChLegal", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/cischlegal"
sidebar_label: "cIsChLegal"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "cIsChLegal function reference \u00b7 WIN31-docs", "name": "cIsChLegal", "description": "** Check for legal MS-DOS filename characters. Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 509 to 532 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cischlegal", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "cIsChLegal", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cischlegal"}]}, {"@type": "SoftwareSourceCode", "name": "cIsChLegal", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L509-L532"}]}`}</script>
</Head>

# `cIsChLegal`

** Check for legal MS-DOS filename characters.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L509-L532) |
| Line range | 509–532 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #if 0; #ifndef CRISPY / #else |
| Source hash (SHA-256) | `b25f6f136f3f1d13…` |
| Symbol ID | `cIsChLegal-dd7e8db1` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L308), lines 308–308

## Signature

```c
BOOL PASCAL cIsChLegal(ch) int ch;
```

## Full definition

```c
BOOL PASCAL cIsChLegal(ch)
int	ch;
{
	register char	 *pch = rgchNg;
	register int ich = 0;

	if (ch < ' ')
	    return FALSE;

	rgchNg[CCHNG-1] = ch;
#ifdef DBCS
        while (ch != *pch){
	    if( IsDBCSLeadByte( *pch ) )
		ich++;
            ich++;
            pch = AnsiNext(pch);
        }
#else
	while (ch != *pch++)
	    ich++;
#endif

	return (ich == CCHNG-1);
}
```

## Description

** Check for legal MS-DOS filename characters. return TRUE if legal, FALSE otherwise. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `ch` | Declared as `ch`. See the source comment above. |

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
- Build conditions enclosing this definition: #if 0; #ifndef CRISPY / #else.
- Global(s) declared for this file referenced by name in the body: `rgchNg`, `pch`, `pch`, `ich`, `FALSE`, `FALSE`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| cDlgCheckFilename | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L408) | 408 | call | confirmed |
| cDlgCheckFilename | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L435) | 435 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L308) | 308 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 408
		cchT = 0;
		s = 2;
	    } else if (*pch == 0 || !cIsChLegal(*pch)) {
		return FALSE;

```

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 435
		cchT = 0;
		s = 3;
	    } else if (!cIsChLegal(*pch))
		return FALSE;
	    else if (*pch == 0)
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 308
BOOL FAR PASCAL FnDaySettings (HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL FnMarkDay ( HWND, unsigned, WORD, LONG); /* added 11/8/88 */
BOOL PASCAL     cIsChLegal (int);
BOOL PASCAL     cFSearchSpec (char *);
int  PASCAL     AlertBox (char *, char *, WORD);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [cDlgOpen](/functions/calendar/cdlgopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:84`)
- [cDlgfnOpen](/functions/calendar/cdlgfnopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:116`)
- [cDlgCheckOkEnable](/functions/calendar/cdlgcheckokenable) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:315`)
- [cDlgAddCorrectExtension](/functions/calendar/cdlgaddcorrectextension) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:327`)
- [cDlgCheckFilename](/functions/calendar/cdlgcheckfilename) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:373`)
- [cFSearchSpec](/functions/calendar/cfsearchspec) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:536`)
