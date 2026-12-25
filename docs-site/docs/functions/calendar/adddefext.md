---
title: "AddDefExt function reference · WIN31-docs"
description: "If sz does not have extension, append \".TXT\" */ Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 795 to 808 in the calendar module of WIN31-docs."
keywords: ["AddDefExt", "AddDefExt", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/adddefext"
sidebar_label: "AddDefExt"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "AddDefExt function reference \u00b7 WIN31-docs", "name": "AddDefExt", "description": "If sz does not have extension, append \".TXT\" */ Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 795 to 808 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/adddefext", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "AddDefExt", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/adddefext"}]}, {"@type": "SoftwareSourceCode", "name": "AddDefExt", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L795-L808"}]}`}</script>
</Head>

# `AddDefExt`

If sz does not have extension, append ".TXT" */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L795-L808) |
| Line range | 795–808 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `f486c1068751a32c…` |
| Symbol ID | `AddDefExt-38711053` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L312), lines 312–312

## Signature

```c
VOID PASCAL AddDefExt (sz) LPSTR sz;
```

## Full definition

```c
VOID PASCAL AddDefExt (sz)
    LPSTR sz;
    {
    LPSTR pch1;
    register int ch;

    pch1 = sz + lstrlen(sz);

    while ((ch = *pch1) != '.' && ch != '\\' && ch != ':' && pch1 > sz)
	pch1 = AnsiPrev(sz, pch1);

    if (*pch1 != '.')
	lstrcat(sz, (LPSTR)vrgsz[IDS_FILEEXTENSION]);
    }
```

## Description

If sz does not have extension, append ".TXT" */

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `sz`.
- Calls detected in the body (see Calls section): `lstrlen`, `lstrcat`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L622) | 622 | call | confirmed |
| ProcessShellOptions | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L678) | 678 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L312) | 312 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 622
	{
		/* Try to load the file. */
		AddDefExt(lpszCmdLine);
		hFile [IDFILEORIGINAL] = OpenFile (lpszCmdLine,
			(OFSTRUCT FAR *)&OFStruct [IDFILEORIGINAL], OF_READ);
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 678
    /* Get the filename. */
	lstrcpy((LPSTR)szFileName, lpszCmdLine);
	AddDefExt(szFileName);
#if 0
	ShowWindow(hwnd,SW_SHOWMINNOACTIVE);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 312
int  PASCAL     AlertBox (char *, char *, WORD);
VOID PASCAL     ConvertUpperSz (char *);
VOID PASCAL     AddDefExt (LPSTR);
VOID PASCAL     CheckButtonEnable (HWND, int, unsigned);
BOOL PASCAL     FCheckSave (BOOL);
```

## Calls

- [lstrcat](/functions/calc/lstrcat) — `PASCAL lstrcat (LPSTR, LPSTR)`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`

## Related

- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) (`WIN31/APPS/CALENDAR/CALCMD2.C:28`)
- [FnPageSetup](/functions/calendar/fnpagesetup) (`WIN31/APPS/CALENDAR/CALCMD2.C:91`)
- [CheckMarginNums](/functions/calendar/checkmarginnums) (`WIN31/APPS/CALENDAR/CALCMD2.C:162`)
- [FnDate](/functions/calendar/fndate) (`WIN31/APPS/CALENDAR/CALCMD2.C:225`)
- [FnControls](/functions/calendar/fncontrols) (`WIN31/APPS/CALENDAR/CALCMD2.C:280`)
- [FnSpecialTime](/functions/calendar/fnspecialtime) (`WIN31/APPS/CALENDAR/CALCMD2.C:356`)
- [FnDaySettings](/functions/calendar/fndaysettings) (`WIN31/APPS/CALENDAR/CALCMD2.C:517`)
- [FnMarkDay](/functions/calendar/fnmarkday) (`WIN31/APPS/CALENDAR/CALCMD2.C:641`)
- [AlertBox](/functions/calendar/alertbox) (`WIN31/APPS/CALENDAR/CALCMD2.C:715`)
- [MergeStrings](/functions/calendar/mergestrings) (`WIN31/APPS/CALENDAR/CALCMD2.C:743`)
- [CheckButtonEnable](/functions/calendar/checkbuttonenable) (`WIN31/APPS/CALENDAR/CALCMD2.C:815`)
- [FCheckSave](/functions/calendar/fchecksave) (`WIN31/APPS/CALENDAR/CALCMD2.C:833`)
- [RecordEdits](/functions/calendar/recordedits) (`WIN31/APPS/CALENDAR/CALCMD2.C:885`)
- [DateTimeAlert](/functions/calendar/datetimealert) (`WIN31/APPS/CALENDAR/CALCMD2.C:898`)
