---
title: "cDlgAddCorrectExtension function reference · WIN31-docs"
description: "** Given filename or partial filename or search spec or partial search spec, add appropriate Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 327 to 369 in the"
keywords: ["cDlgAddCorrectExtension", "cDlgAddCorrectExtension", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/cdlgaddcorrectextension"
sidebar_label: "cDlgAddCorrectExtension"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "cDlgAddCorrectExtension function reference \u00b7 WIN31-docs", "name": "cDlgAddCorrectExtension", "description": "** Given filename or partial filename or search spec or partial search spec, add appropriate Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 327 to 369 in the", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cdlgaddcorrectextension", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "cDlgAddCorrectExtension", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cdlgaddcorrectextension"}]}, {"@type": "SoftwareSourceCode", "name": "cDlgAddCorrectExtension", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L327-L369"}]}`}</script>
</Head>

# `cDlgAddCorrectExtension`

** Given filename or partial filename or search spec or partial search spec, add appropriate extension.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L327-L369) |
| Line range | 327–369 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #if 0 |
| Source hash (SHA-256) | `cd853cd7ff85d756…` |
| Symbol ID | `cDlgAddCorrectExtension-0b0f7028` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L40), lines 40–40

## Signature

```c
void cDlgAddCorrectExtension(char *szEdit, WORD fSearching)
```

## Full definition

```c
void cDlgAddCorrectExtension(char *szEdit, WORD fSearching)
{
    register char    *pchLast;
    register char    *pchT;
    int ichExt;
    BOOL    fDone = FALSE;
    int     cchEdit;

    pchT = pchLast = (char *)LOWORD((LONG)AnsiPrev((LPSTR)szEdit, (LPSTR)(szEdit + (cchEdit = lstrlen((LPSTR)szEdit)))));

    if ((*pchLast == '.' && *(AnsiPrev((LPSTR)szEdit, (LPSTR)pchLast)) == '.') && cchEdit == 2)
	ichExt = 0;
    else if (*pchLast == '\\' || *pchLast == ':')
	ichExt = 1;
    else {
	ichExt = fSearching ? 0 : 2;
	for (; pchT > szEdit; pchT = (char *)LOWORD((LONG)AnsiPrev((LPSTR)szEdit, (LPSTR)pchT))) {
	    /* If we're not searching and we encounter a period, don't add
	       any extension.  If we are searching, period is assumed to be
	       part of directory name, so go ahead and add extension. However,
	       if we are searching and find a search spec, do not add any
	       extension. */
	    if (fSearching) {
		if (*pchT == '*' || *pchT == '?')
		    return;
	    } else if (*pchT == '.'){
		return;
	    }
	    /* Quit when we get to beginning of last node. */
	    if (*pchT == '\\')
		break;
	}
	/* Special case hack fix since AnsiPrev can not return value less than
	   szEdit. If first char is wild card, return without appending. */
	if (fSearching && (*pchT == '*' || *pchT == '?'))
	    return;
    }
#ifdef DBCS
    lstrcpy((LPSTR)AnsiNext(pchLast), (LPSTR)(szExtSave+ichExt));
#else
    lstrcpy((LPSTR)(pchLast+1), (LPSTR)(szExtSave+ichExt));
#endif
}
```

## Description

** Given filename or partial filename or search spec or partial search spec, add appropriate extension. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `szEdit` | Declared as `char *szEdit`. See the source comment above. |
| `fSearching` | Declared as `WORD fSearching`. See the source comment above. |

### Returns

No value is returned (the declaration has no non-void return type).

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
- Global(s) declared for this file referenced by name in the body: `szExtSave`, `FALSE`, `FALSE`.
- Calls detected in the body (see Calls section): `lstrlen`, `lstrcpy`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L40) | 40 | call | confirmed |
| cDlgfnOpen | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L174) | 174 | call | confirmed |
| cDlgfnOpen | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L190) | 190 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 40
 */

void cDlgAddCorrectExtension(char *szEdit, WORD fSearching);


```

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 174

		/* Append appropriate extension to user's entry */
		cDlgAddCorrectExtension(rgch, TRUE);

		/* Try to open directory.  If successful, fill listbox with
```

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 190


		cDlgAddCorrectExtension(szFileNameSave, FALSE);
		/* If no directory list and filename contained search spec,
		   honk and don't try to open. */
```

## Calls

- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`

## Related

- [cDlgOpen](/functions/calendar/cdlgopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:84`)
- [cDlgfnOpen](/functions/calendar/cdlgfnopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:116`)
- [cDlgCheckOkEnable](/functions/calendar/cdlgcheckokenable) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:315`)
- [cDlgCheckFilename](/functions/calendar/cdlgcheckfilename) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:373`)
- [cIsChLegal](/functions/calendar/cischlegal) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:509`)
- [cFSearchSpec](/functions/calendar/cfsearchspec) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:536`)
