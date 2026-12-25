---
title: "FnRemove function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALREM.C, lines 27–69. Defined in WIN31/APPS/CALENDAR/CALREM.C lines 27 to 69 in the calendar module of WIN31-docs."
keywords: ["FnRemove", "FnRemove", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fnremove"
sidebar_label: "FnRemove"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FnRemove function reference \u00b7 WIN31-docs", "name": "FnRemove", "description": "Function defined in WIN31/APPS/CALENDAR/CALREM.C, lines 27\u201369. Defined in WIN31/APPS/CALENDAR/CALREM.C lines 27 to 69 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnremove", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FnRemove", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnremove"}]}, {"@type": "SoftwareSourceCode", "name": "FnRemove", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L27-L69"}]}`}</script>
</Head>

# `FnRemove`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALREM.C, lines 27–69.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L27-L69) |
| Line range | 27–69 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `7617372c016ace1e…` |
| Symbol ID | `FnRemove-829563ce` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L285-L286), lines 285–286

## Signature

```c
BOOL FAR PASCAL FnRemove (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;
```

## Full definition

```c
BOOL FAR PASCAL FnRemove (hwnd, message, wParam, lParam)

HWND hwnd;
unsigned message;
WORD wParam;
LONG lParam;

     {
     DOSDATE dd;
     char   sz[CCHDASHDATE];

     switch (message)
          {
          case WM_INITDIALOG:
               /* Remember the window handle of the dialog for AlertBox. */
               vhwndDialog = hwnd;

               /* Get date string for currently selected day */
               GetDashDateSel (sz);
               SetDlgItemText (hwnd, IDCN_FROMDATE, (LPSTR)sz);
               return (TRUE);

          case WM_COMMAND:
               switch (wParam)
                    {
                    case IDOK:
			 GetRangeOfDates (hwnd);
			 /* line added to fix keyboard hanging problem when
			    Calendar is run under ver 3.0 rel 1.11 */
			 CalSetFocus (GetDlgItem (hwnd, IDCN_FROMDATE));
                         break;

                    case IDCANCEL:
                         EndDialog (hwnd, FALSE);
                         break;
                    }

               return (TRUE);
          }

     /* Tell Windows we did not process the message. */
     return (FALSE);
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared in the signature as `hwnd`. No further role is stated in the source comments. |
| `message` | Declared in the signature as `message`. No further role is stated in the source comments. |
| `wParam` | Declared in the signature as `wParam`. No further role is stated in the source comments. |
| `lParam` | Declared in the signature as `lParam`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `BOOL FAR PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `FAR`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`.
- Calls detected in the body (see Calls section): `getdashdatesel`, `getrangeofdates`, `calsetfocus`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L286) | 286 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 286

/* From calrem.c : */
BOOL FAR PASCAL FnRemove (HWND, unsigned, WORD, LONG);
VOID PASCAL     Remove (VOID);
VOID PASCAL     HourGlassOn (VOID);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [GetDashDateSel](/functions/calendar/getdashdatesel) — `VOID PASCAL GetDashDateSel (sz) char *sz;`
- [GetRangeOfDates](/functions/calendar/getrangeofdates) — `VOID PASCAL GetRangeOfDates (hwnd) HWND hwnd;`

## Related

- [GetRangeOfDates](/functions/calendar/getrangeofdates) (`WIN31/APPS/CALENDAR/CALREM.C:74`)
- [Remove](/functions/calendar/remove) (`WIN31/APPS/CALENDAR/CALREM.C:120`)
- [HourGlassOn](/functions/calendar/hourglasson) (`WIN31/APPS/CALENDAR/CALREM.C:220`)
- [HourGlassOff](/functions/calendar/hourglassoff) (`WIN31/APPS/CALENDAR/CALREM.C:237`)
