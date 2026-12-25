---
title: "cFSearchSpec function reference · WIN31-docs"
description: "** return TRUE iff 0 terminated string contains a '*' or '\\' */ Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 536 to 551 in the calendar module of WIN31-docs."
keywords: ["cFSearchSpec", "cFSearchSpec", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/cfsearchspec"
sidebar_label: "cFSearchSpec"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "cFSearchSpec function reference \u00b7 WIN31-docs", "name": "cFSearchSpec", "description": "** return TRUE iff 0 terminated string contains a '*' or '\\' */ Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 536 to 551 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cfsearchspec", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "cFSearchSpec", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cfsearchspec"}]}, {"@type": "SoftwareSourceCode", "name": "cFSearchSpec", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L536-L551"}]}`}</script>
</Head>

# `cFSearchSpec`

** return TRUE iff 0 terminated string contains a '*' or '\\' */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L536-L551) |
| Line range | 536–551 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #if 0 |
| Source hash (SHA-256) | `3c08dae534c6eab8…` |
| Symbol ID | `cFSearchSpec-1c8f4a90` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L309), lines 309–309

## Signature

```c
BOOL PASCAL cFSearchSpec(sz) register char *sz;
```

## Full definition

```c
BOOL  PASCAL cFSearchSpec(sz)
register char	 *sz;
{
#ifdef DBCS
    for (; *sz;sz=AnsiNext(sz)){
	if (*sz == '*' || *sz == '?')
	    return TRUE;
    }
#else
    for (; *sz;sz++) {
	if (*sz == '*' || *sz == '?')
	    return TRUE;
    }
#endif
    return FALSE;
}
```

## Description

** return TRUE iff 0 terminated string contains a '*' or '\\' */

### Parameters

| Parameter | Notes |
| --- | --- |
| `sz` | Declared as `sz`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `TRUE`, `FALSE`, `FALSE`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| cDlgfnOpen | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L178) | 178 | call | confirmed |
| cDlgfnOpen | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L193) | 193 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L309) | 309 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 178
		/* Try to open directory.  If successful, fill listbox with
		   contents of new directory.  Otherwise, open datafile. */
                if (cFSearchSpec(rgch))
                    {
                    if (DlgDirList(hwnd, (LPSTR)rgch, IDCN_LISTBOXDIR, idPathSave, ATTRDIRLIST))
```

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 193
		/* If no directory list and filename contained search spec,
		   honk and don't try to open. */
		if (cFSearchSpec(szFileNameSave)) {
		    MessageBeep(0);
		    break;
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 309
BOOL FAR PASCAL FnMarkDay ( HWND, unsigned, WORD, LONG); /* added 11/8/88 */
BOOL PASCAL     cIsChLegal (int);
BOOL PASCAL     cFSearchSpec (char *);
int  PASCAL     AlertBox (char *, char *, WORD);
VOID PASCAL     ConvertUpperSz (char *);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [cDlgOpen](/functions/calendar/cdlgopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:84`)
- [cDlgfnOpen](/functions/calendar/cdlgfnopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:116`)
- [cDlgCheckOkEnable](/functions/calendar/cdlgcheckokenable) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:315`)
- [cDlgAddCorrectExtension](/functions/calendar/cdlgaddcorrectextension) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:327`)
- [cDlgCheckFilename](/functions/calendar/cdlgcheckfilename) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:373`)
- [cIsChLegal](/functions/calendar/cischlegal) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:509`)
