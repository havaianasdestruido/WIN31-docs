---
title: "doDrop function reference · WIN31-docs"
description: "Proccess file drop/drag options. Defined in WIN31/APPS/CALENDAR/CAL.C lines 163 to 178 in the calendar module of WIN31-docs."
keywords: ["doDrop", "doDrop", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/dodrop"
sidebar_label: "doDrop"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "doDrop function reference \u00b7 WIN31-docs", "name": "doDrop", "description": "Proccess file drop/drag options. Defined in WIN31/APPS/CALENDAR/CAL.C lines 163 to 178 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/dodrop", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "doDrop", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/dodrop"}]}, {"@type": "SoftwareSourceCode", "name": "doDrop", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L163-L178"}]}`}</script>
</Head>

# `doDrop`

Proccess file drop/drag options.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L163-L178) |
| Line range | 163–178 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `f830bdaeffff3ea8…` |
| Symbol ID | `doDrop-7ca4609e` |
| libclang USR | `c:@F@doDrop` |

## Signature

```c
void doDrop(WORD wParam, HWND hwnd)
```

## Full definition

```c
void doDrop(WORD wParam, HWND hwnd)
{
  char szDragFileName[CCHFILESPECMAX];

  if (DragQueryFile(wParam,0xFFFF,NULL,0))  /* # of files dropped */
    {
      /* If user draged/dropped a file regardless of keys pressed
       * at the time, open the first selected file from file
       * manager.
       */
      DragQueryFile(wParam, 0, (LPSTR) szDragFileName, CCHFILESPECMAX);
      SetActiveWindow(hwnd);
      FileDragOpen((LPSTR) szDragFileName); 
    }
  DragFinish((HANDLE)wParam);	/* Delete structure alocated for WM_DROPFILES*/
}
```

## Description

Proccess file drop/drag options. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `wParam` | Declared as `WORD wParam`. See the source comment above. |
| `hwnd` | Declared as `HWND hwnd`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `hwnd`, `hwnd`, `wParam`, `hwnd`.
- Calls detected in the body (see Calls section): `filedragopen`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L614) | 614 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 614
/* file drag/drop support   31 July 1991    Clark Cyr */
        case WM_DROPFILES:
             doDrop(wParam, hwnd);
             break;

```

## Calls

- [FileDragOpen](/functions/calendar/filedragopen) — `void FileDragOpen(LPSTR lpstrFile)`

## Related

- [FCalSize](/functions/calendar/fcalsize) (`WIN31/APPS/CALENDAR/CAL.C:24`)
- [FileDragOpen](/functions/calendar/filedragopen) (`WIN31/APPS/CALENDAR/CAL.C:147`)
- [CalWndProc](/functions/calendar/calwndproc) (`WIN31/APPS/CALENDAR/CAL.C:183`)
- [XcoWnd1](/functions/calendar/xcownd1) (`WIN31/APPS/CALENDAR/CAL.C:628`)
- [YcoWnd1](/functions/calendar/ycownd1) (`WIN31/APPS/CALENDAR/CAL.C:652`)
- [CalSetFocus](/functions/calendar/calsetfocus) (`WIN31/APPS/CALENDAR/CAL.C:677`)
- [InitMenuItems](/functions/calendar/initmenuitems) (`WIN31/APPS/CALENDAR/CAL.C:687`)
- [CalWinIniChange](/functions/calendar/calwininichange) (`WIN31/APPS/CALENDAR/CAL.C:771`)
