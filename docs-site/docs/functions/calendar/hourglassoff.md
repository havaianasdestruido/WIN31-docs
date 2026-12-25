---
title: "HourGlassOff function reference · WIN31-docs"
description: "HourGlassOff - restore the cursor to what it was before we put up the hour glass. Defined in WIN31/APPS/CALENDAR/CALREM.C lines 237 to 244 in the calendar"
keywords: ["HourGlassOff", "HourGlassOff", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/hourglassoff"
sidebar_label: "HourGlassOff"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "HourGlassOff function reference \u00b7 WIN31-docs", "name": "HourGlassOff", "description": "HourGlassOff - restore the cursor to what it was before we put up the hour glass. Defined in WIN31/APPS/CALENDAR/CALREM.C lines 237 to 244 in the calendar", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/hourglassoff", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "HourGlassOff", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/hourglassoff"}]}, {"@type": "SoftwareSourceCode", "name": "HourGlassOff", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L237-L244"}]}`}</script>
</Head>

# `HourGlassOff`

HourGlassOff - restore the cursor to what it was before we put up the hour glass.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L237-L244) |
| Line range | 237–244 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `eed52ce46aa41308…` |
| Symbol ID | `HourGlassOff-e1149d1e` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L289), lines 289–289

## Signature

```c
VOID PASCAL HourGlassOff ()
```

## Full definition

```c
VOID PASCAL HourGlassOff ()

     {

     if (--vcHourGlassOn == 0)
          SetCursor (vhcsrPrev);

     }
```

## Description

HourGlassOff - restore the cursor to what it was before we put up the hour glass.

### Parameters

This function declares no parameters.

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
- Global(s) declared for this file referenced by name in the body: `vcHourGlassOn`, `vhcsrPrev`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L457) | 457 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L186) | 186 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L387) | 387 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L430) | 430 | call | confirmed |
| CleanSlate | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L933) | 933 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1181) | 1181 | call | confirmed |
| BeginPrint | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L934) | 934 | call | confirmed |
| EndPrint | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L968) | 968 | call | confirmed |
| Remove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L196) | 196 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L289) | 289 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 457
     /* End of tdd reached - there is no next alarm. */
Exit0:
     HourGlassOff ();

     }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 186
        AlertBox (vrgsz[IDS_NOCREATE], szFileSpec,
                  MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
        HourGlassOff();
        return FALSE;
        }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 387

     /* The waiting is over. */
     HourGlassOff ();

     return (TRUE);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 430

     /* The waiting is over. */
     HourGlassOff ();

     return (FALSE);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 933
          }
     /* The waiting is over. */
     HourGlassOff ();
     }

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1181

     /* The waiting is over. */
     HourGlassOff ();
     return;

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 934
     	     EnableWindow (vhwnd0, TRUE);
	     DeleteDC(vhDCPrint);
	     HourGlassOff();
	     return iErr;
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 968

     /* The waiting is over. */
     HourGlassOff ();

     }
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 196

     /* The waiting is over. */
     HourGlassOff ();

     }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 289
VOID PASCAL     Remove (VOID);
VOID PASCAL     HourGlassOn (VOID);
VOID PASCAL     HourGlassOff (VOID);


```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [FnRemove](/functions/calendar/fnremove) (`WIN31/APPS/CALENDAR/CALREM.C:27`)
- [GetRangeOfDates](/functions/calendar/getrangeofdates) (`WIN31/APPS/CALENDAR/CALREM.C:74`)
- [Remove](/functions/calendar/remove) (`WIN31/APPS/CALENDAR/CALREM.C:120`)
- [HourGlassOn](/functions/calendar/hourglasson) (`WIN31/APPS/CALENDAR/CALREM.C:220`)
