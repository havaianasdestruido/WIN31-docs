---
title: "CalTerminate function reference · WIN31-docs"
description: "Destroy Global Objects. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 764 to 782 in the calendar module of WIN31-docs. Signature BOOL PASCAL"
keywords: ["CalTerminate", "CalTerminate", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/calterminate"
sidebar_label: "CalTerminate"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CalTerminate function reference \u00b7 WIN31-docs", "name": "CalTerminate", "description": "Destroy Global Objects. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 764 to 782 in the calendar module of WIN31-docs. Signature BOOL PASCAL", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calterminate", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CalTerminate", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calterminate"}]}, {"@type": "SoftwareSourceCode", "name": "CalTerminate", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L764-L782"}]}`}</script>
</Head>

# `CalTerminate`

Destroy Global Objects.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L764-L782) |
| Line range | 764–782 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `b293bb0a66764dd4…` |
| Symbol ID | `CalTerminate-5b2ecd8a` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L405), lines 405–405

## Signature

```c
BOOL PASCAL CalTerminate(iLevel) int iLevel;
```

## Full definition

```c
BOOL PASCAL CalTerminate(iLevel)
    int iLevel;
    {
    /* Note case statement falls thru every arm. */
    switch (iLevel)
        {
	case 2:
            DeleteDC (vhDCMemory);
	    DeletePrintHandles(); /* Added for PrintDlg Setup. */
	case 1:
            DeleteBitmaps();

	case 0:
	    DestroyBrushes();
        }

    /* Leave handy value in ax for calinit to return. */
    return FALSE;
    }
```

## Description

Destroy Global Objects. iLevel determines which objects will be deleted. Always returns FALSE */

### Parameters

| Parameter | Notes |
| --- | --- |
| `iLevel` | Declared as `iLevel`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `iLevel`.
- Calls detected in the body (see Calls section): `deleteprinthandles`, `deletebitmaps`, `destroybrushes`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L229) | 229 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L148) | 148 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L167) | 167 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L170) | 170 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L173) | 173 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L186) | 186 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L197) | 197 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L204) | 204 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L214) | 214 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L221) | 221 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L227) | 227 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L239) | 239 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L421) | 421 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L405) | 405 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 229

		    /* Free all global objects */
		    CalTerminate(2);

		    /* Terminate with exit code 0, meaning no errors. */
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 148
     if (!CreateBrushes ())
        /* Destroy any brushes that were created on failure. */
        return CalTerminate(0);

     /* construct default filter string in the required format for
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 167
     /* Get cursors. */
     if (!(vhcsrArrow = LoadCursor (NULL, IDC_ARROW)))
        return CalTerminate(0);

     if (!(vhcsrIbeam = LoadCursor (NULL, IDC_IBEAM)))
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 170

     if (!(vhcsrIbeam = LoadCursor (NULL, IDC_IBEAM)))
        return CalTerminate(0);

     if (!(vhcsrWait = LoadCursor (NULL, IDC_WAIT)))
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 173

     if (!(vhcsrWait = LoadCursor (NULL, IDC_WAIT)))
	return CalTerminate(0);


```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 186

	  if (!(WndClass.hIcon = LoadIcon (hInstance, MAKEINTRESOURCE(1))))
            return CalTerminate(0);

          WndClass.lpszMenuName  = MAKEINTRESOURCE(1);
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 197
	  /* Register CalWndMain. */
	  if (!RegisterClass ((LPWNDCLASS)&WndClass))
	       return CalTerminate(0);

          WndClass.lpszMenuName  = (LPSTR)NULL;
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 204
	  /* Register CalWndSub. */
	  if (!RegisterClass ((LPWNDCLASS)&WndClass))
	       return CalTerminate(0);
	  }

```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 214
	      vrglpfnDialog[i]=MakeProcInstance(vrglpfnDialog [i], hInstance);
	      if (!vrglpfnDialog[i])
		  return CalTerminate(0);
	      }
	  }
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 221
     vhAccel=LoadAccelerators(hInstance, MAKEINTRESOURCE(1));
     if (!vhAccel)
	return CalTerminate(0);

     /*   Get bitmaps.
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 227
      */
     if (!LoadBitmaps(hInstance))
	return CalTerminate(1);


```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 239
     vhDCMemory=CreateCompatibleDC(hDC);
     if (!vhDCMemory)
	return CalTerminate(1);

     /* Release the the DC.  */
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 421
                               hInstance, NULL)))

	return CalTerminate(2);


```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 405
BOOL PASCAL far CalInit (HANDLE, HANDLE, LPSTR, int);
BOOL PASCAL     AllocDr ();
BOOL PASCAL     CalTerminate(int);
BOOL PASCAL     LoadBitmaps(HANDLE);
VOID PASCAL     DeleteBitmaps(VOID);
```

## Calls

- [DeleteBitmaps](/functions/calendar/deletebitmaps) — `VOID PASCAL DeleteBitmaps()`
- [DeletePrintHandles](/functions/calendar/deleteprinthandles) — `void NEAR PASCAL DeletePrintHandles()`
- [DestroyBrushes](/functions/calendar/destroybrushes) — `VOID PASCAL DestroyBrushes ()`

## Related

- [DeletePrintHandles](/functions/calendar/deleteprinthandles) (`WIN31/APPS/CALENDAR/CALINIT.C:31`)
- [CalInit](/functions/calendar/calinit) (`WIN31/APPS/CALENDAR/CALINIT.C:41`)
- [ProcessShellOptions](/functions/calendar/processshelloptions) (`WIN31/APPS/CALENDAR/CALINIT.C:653`)
- [AllocDr](/functions/calendar/allocdr) (`WIN31/APPS/CALENDAR/CALINIT.C:718`)
- [LoadBitmaps](/functions/calendar/loadbitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:736`)
- [DeleteBitmaps](/functions/calendar/deletebitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:749`)
