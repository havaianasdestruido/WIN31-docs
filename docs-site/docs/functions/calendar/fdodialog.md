---
title: "FDoDialog function reference · WIN31-docs"
description: "FDoDialog - Do modal dialog. Defined in WIN31/APPS/CALENDAR/CALCMD.C lines 414 to 426 in the calendar module of WIN31-docs."
keywords: ["FDoDialog", "FDoDialog", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fdodialog"
sidebar_label: "FDoDialog"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FDoDialog function reference \u00b7 WIN31-docs", "name": "FDoDialog", "description": "FDoDialog - Do modal dialog. Defined in WIN31/APPS/CALENDAR/CALCMD.C lines 414 to 426 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fdodialog", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FDoDialog", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fdodialog"}]}, {"@type": "SoftwareSourceCode", "name": "FDoDialog", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L414-L426"}]}`}</script>
</Head>

# `FDoDialog`

FDoDialog - Do modal dialog.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L414-L426) |
| Line range | 414–426 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `6774972695adee1c…` |
| Symbol ID | `FDoDialog-62b98c24` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L294), lines 294–294

## Signature

```c
BOOL PASCAL FDoDialog (idd) int idd; /* Dialog id */
```

## Full definition

```c
BOOL PASCAL FDoDialog (idd)
     int  idd;           /* Dialog id */
     {
     register BOOL fTemp;

     fTemp = DialogBox (vhInstance, MAKEINTRESOURCE (idd), vhwnd0,
			vrglpfnDialog [idd - 1]);
     /* Tell AlertBox there is no longer a dialog active. */
     vhwndDialog = (HWND)NULL;

     return (fTemp);

     }
```

## Description

FDoDialog - Do modal dialog. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `idd` | Declared as `idd`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `idd`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L303) | 303 | call | confirmed |
| ProcessAlarms | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L255) | 255 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L104) | 104 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L108) | 108 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L152) | 152 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L262) | 262 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L282) | 282 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L352) | 352 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L362) | 362 | call | confirmed |
| ProcessShellOptions | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L710) | 710 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L294) | 294 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 303
            #ifdef DISABLE
	       if (wParam == IDCM_ABOUT)
		    FDoDialog (IDD_ABOUT);
	       else
            #endif
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 255
                      here after the user presses the OK button.
                   */
                   FDoDialog (IDD_ACKALARMS);
                  }
               }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 104

          case IDCM_PAGESETUP:
               FDoDialog (IDD_PAGESETUP);
	       break;

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 108

          case IDCM_PRINT:
	       if (FDoDialog (IDD_PRINT))
                    Print ();
               break;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 152

          case IDCM_REMOVE:
               if (FDoDialog (IDD_REMOVE))
                    Remove ();
               break;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 262

          case IDCM_DATE:
               if (FDoDialog (IDD_DATE))
                    {
                    if (vfDayMode)
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 282

          case IDCM_CONTROLS:
               if (FDoDialog (IDD_CONTROLS))
                    {
                    /* It's possible that the user just increased the
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 352

          case IDCM_SPECIALTIME:
               if (FDoDialog (IDD_SPECIALTIME))
                    {
		    if (vfInsert)
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 362

          case IDCM_DAYSETTINGS:
               if (FDoDialog (IDD_DAYSETTINGS))
                    {
                    /* Changing the day settings makes the file dirty.
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 710

/* Bug 10922:  Bring up the dialog before printing.  10 Sept 1991  Clark Cyr */
       if (FDoDialog (IDD_PRINT))
   	   Print ();

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 294
/* From calcmd.c : */
VOID PASCAL     CalCommand (HWND, int, LONG);
BOOL PASCAL     FDoDialog (int);


```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CalCommand](/functions/calendar/calcommand) (`WIN31/APPS/CALENDAR/CALCMD.C:26`)
