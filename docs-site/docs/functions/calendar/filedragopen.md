---
title: "FileDragOpen function reference · WIN31-docs"
description: "FileDragOpen and doDrop added to support dragged files from WinFile This code taken from Notepad Defined in WIN31/APPS/CALENDAR/CAL.C lines 147 to 159 in the"
keywords: ["FileDragOpen", "FileDragOpen", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/filedragopen"
sidebar_label: "FileDragOpen"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FileDragOpen function reference \u00b7 WIN31-docs", "name": "FileDragOpen", "description": "FileDragOpen and doDrop added to support dragged files from WinFile This code taken from Notepad Defined in WIN31/APPS/CALENDAR/CAL.C lines 147 to 159 in the", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/filedragopen", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FileDragOpen", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/filedragopen"}]}, {"@type": "SoftwareSourceCode", "name": "FileDragOpen", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L147-L159"}]}`}</script>
</Head>

# `FileDragOpen`

FileDragOpen and doDrop added to support dragged files from WinFile This code taken from Notepad, only the variable names have been changed to protect the innocent (and fit the architecture).

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L147-L159) |
| Line range | 147–159 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `9e5634f3cc8901c1…` |
| Symbol ID | `FileDragOpen-cbb697b5` |
| libclang USR | `c:@F@FileDragOpen` |

## Signature

```c
void FileDragOpen(LPSTR lpstrFile)
```

## Full definition

```c
void FileDragOpen(LPSTR lpstrFile)
{
  if (FCheckSave(FALSE))
    {
      SendMessage(vhwnd0, WM_SYSCOMMAND, SC_RESTORE, 0);

/* Possible OEM to ANSI conversion of ptNewName required. */
      hFile[IDFILEORIGINAL] = OpenFile(lpstrFile,
                                    (LPOFSTRUCT) &OFStruct[IDFILEORIGINAL], 0);
      if (hFile[IDFILEORIGINAL] != -1)
          LoadCal();
    }
}
```

## Description

FileDragOpen and doDrop added to support dragged files from WinFile This code taken from Notepad, only the variable names have been changed to protect the innocent (and fit the architecture). 31 July 1991 Clark Cyr

### Parameters

| Parameter | Notes |
| --- | --- |
| `lpstrFile` | Declared as `LPSTR lpstrFile`. See the source comment above. |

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
- Calls detected in the body (see Calls section): `fchecksave`, `loadcal`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| doDrop | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L175) | 175 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 175
      DragQueryFile(wParam, 0, (LPSTR) szDragFileName, CCHFILESPECMAX);
      SetActiveWindow(hwnd);
      FileDragOpen((LPSTR) szDragFileName); 
    }
  DragFinish((HANDLE)wParam);	/* Delete structure alocated for WM_DROPFILES*/
```

## Calls

- [FCheckSave](/functions/calendar/fchecksave) — `BOOL PASCAL FCheckSave (fSysModal) BOOL fSysModal;`
- [LoadCal](/functions/calendar/loadcal) — `VOID PASCAL LoadCal ()`

## Related

- [FCalSize](/functions/calendar/fcalsize) (`WIN31/APPS/CALENDAR/CAL.C:24`)
- [doDrop](/functions/calendar/dodrop) (`WIN31/APPS/CALENDAR/CAL.C:163`)
- [CalWndProc](/functions/calendar/calwndproc) (`WIN31/APPS/CALENDAR/CAL.C:183`)
- [XcoWnd1](/functions/calendar/xcownd1) (`WIN31/APPS/CALENDAR/CAL.C:628`)
- [YcoWnd1](/functions/calendar/ycownd1) (`WIN31/APPS/CALENDAR/CAL.C:652`)
- [CalSetFocus](/functions/calendar/calsetfocus) (`WIN31/APPS/CALENDAR/CAL.C:677`)
- [InitMenuItems](/functions/calendar/initmenuitems) (`WIN31/APPS/CALENDAR/CAL.C:687`)
- [CalWinIniChange](/functions/calendar/calwininichange) (`WIN31/APPS/CALENDAR/CAL.C:771`)
