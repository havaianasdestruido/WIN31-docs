---
title: "YcoFromLn function reference · WIN31-docs"
description: "YcoFromLn - given line number, return yco within Wnd2B */ Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 690 to 696 in the calendar module of WIN31-docs."
keywords: ["YcoFromLn", "YcoFromLn", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/ycofromln"
sidebar_label: "YcoFromLn"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "YcoFromLn function reference \u00b7 WIN31-docs", "name": "YcoFromLn", "description": "YcoFromLn - given line number, return yco within Wnd2B */ Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 690 to 696 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/ycofromln", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "YcoFromLn", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/ycofromln"}]}, {"@type": "SoftwareSourceCode", "name": "YcoFromLn", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L690-L696"}]}`}</script>
</Head>

# `YcoFromLn`

YcoFromLn - given line number, return yco within Wnd2B */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L690-L696) |
| Line range | 690–696 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `76f64d6d6a4a094d…` |
| Symbol ID | `YcoFromLn-7bd3e3fb` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L249), lines 249–249

## Signature

```c
int PASCAL YcoFromLn (ln) int ln;
```

## Full definition

```c
int  PASCAL YcoFromLn (ln)

int  ln;

     {
     return (vycoQdFirst + ln * vcyLineToLine);
     }
```

## Description

YcoFromLn - given line number, return yco within Wnd2B */

### Parameters

| Parameter | Notes |
| --- | --- |
| `ln` | Declared as `ln`. See the source comment above. |

### Returns

Returns a value of the declared type `int`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `ln`, `ln`, `ln`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L481) | 481 | call | confirmed |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L127) | 127 | call | confirmed |
| DayPaint | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L173) | 173 | call | confirmed |
| DayPaint | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L188) | 188 | call | confirmed |
| ScrollUpDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L650) | 650 | call | confirmed |
| InvalidateParentQdEc | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L676) | 676 | call | confirmed |
| SetQdEc | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L746) | 746 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L249) | 249 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 481
			 */
			 ((POINT *)&lParam) -> x -= vxcoQdFirst;
			 ((POINT *)&lParam) -> y -= YcoFromLn (vlnCur);
			 PostMessage (vhwnd3, message, wParam, lParam);
			 }
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 127

     /* Get rid of or display the alarm bell icon. */
     rect.top = YcoFromLn (ln);
     rect.bottom = rect.top + vcyLineToLine;
     rect.right = (rect.left = vxcoBell) + vcxBell;
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 173
     for (ln = 0; ln < vcln; ln++)
	  {
	  ycoText = YcoFromLn (ln);

	  if (FAlarm (ln))
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 188
          TextOut (hDC, vxcoApptTime, ycoText, (LPSTR)sz, cch);

	  rectQd.top = YcoFromLn (ln);
	  rectQd.bottom = rectQd.top + vcyFont;
	  pchQd = "";
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 650
     if (ctm != 0)
	  {
	  rect.top = YcoFromLn(vlnLast);
	  rect.bottom = rect.top + vcyLineToLine;
	  InvalidateRect(vhwnd2B, (LPRECT)&rect, TRUE);
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 676
     RECT rect;

     rect.top = YcoFromLn (ln);
     rect.bottom = rect.top + vcyFont;
     rect.left = vxcoQdFirst;
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 746
     }

     MoveWindow (vhwnd3, vxcoQdFirst, YcoFromLn (ln),
      vxcoQdMax - vxcoQdFirst , vcyFont, FALSE);

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 249
VOID PASCAL far ScrollDownDay (int, BOOL, BOOL);
VOID PASCAL     InvalidateParentQdEc (int);
int  PASCAL     YcoFromLn (int);
int  PASCAL     LnFromYco (int);
VOID PASCAL far SetQdEc (int);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [DayMode](/functions/calendar/daymode) (`WIN31/APPS/CALENDAR/CALDAY.C:31`)
- [SwitchToDate](/functions/calendar/switchtodate) (`WIN31/APPS/CALENDAR/CALDAY.C:93`)
- [DayPaint](/functions/calendar/daypaint) (`WIN31/APPS/CALENDAR/CALDAY.C:146`)
- [FillTld](/functions/calendar/filltld) (`WIN31/APPS/CALENDAR/CALDAY.C:235`)
- [ScrollDownTld](/functions/calendar/scrolldowntld) (`WIN31/APPS/CALENDAR/CALDAY.C:284`)
- [ScrollUpTld](/functions/calendar/scrolluptld) (`WIN31/APPS/CALENDAR/CALDAY.C:299`)
- [FGetNextLd](/functions/calendar/fgetnextld) (`WIN31/APPS/CALENDAR/CALDAY.C:311`)
- [FGetPrevLd](/functions/calendar/fgetprevld) (`WIN31/APPS/CALENDAR/CALDAY.C:341`)
- [FScrollDay](/functions/calendar/fscrollday) (`WIN31/APPS/CALENDAR/CALDAY.C:376`)
- [ScrollDownDay](/functions/calendar/scrolldownday) (`WIN31/APPS/CALENDAR/CALDAY.C:438`)
- [ScrollUpDay](/functions/calendar/scrollupday) (`WIN31/APPS/CALENDAR/CALDAY.C:549`)
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:668`)
- [LnFromYco](/functions/calendar/lnfromyco) (`WIN31/APPS/CALENDAR/CALDAY.C:701`)
- [SetQdEc](/functions/calendar/setqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:714`)
