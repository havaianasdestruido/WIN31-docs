---
title: "FCalKey function reference · WIN31-docs"
description: "FCalKey ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 295 to 367 in the calendar module of WIN31-docs. Signature BOOL PASCAL FCalKey (hwnd, kc, lParam)"
keywords: ["FCalKey", "FCalKey", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fcalkey"
sidebar_label: "FCalKey"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FCalKey function reference \u00b7 WIN31-docs", "name": "FCalKey", "description": "FCalKey ****/ Defined in WIN31/APPS/CALENDAR/CALMON2.C lines 295 to 367 in the calendar module of WIN31-docs. Signature BOOL PASCAL FCalKey (hwnd, kc, lParam)", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fcalkey", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FCalKey", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fcalkey"}]}, {"@type": "SoftwareSourceCode", "name": "FCalKey", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L295-L367"}]}`}</script>
</Head>

# `FCalKey`

FCalKey ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L295-L367) |
| Line range | 295–367 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `b8cd0b87732e8330…` |
| Symbol ID | `FCalKey-bc004471` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L229), lines 229–229

## Signature

```c
BOOL PASCAL FCalKey (hwnd, kc, lParam) HWND hwnd; WORD kc; /* The virtual key code. */ LONG lParam;
```

## Full definition

```c
BOOL PASCAL FCalKey (hwnd, kc, lParam)
     HWND hwnd;
     WORD kc;       /* The virtual key code. */
     LONG lParam;
     {
     register int  iTemp;

     if (!vfDayMode && hwnd == vhwnd2B)
          {
          vd3To = vd3Sel;
          switch (kc)
               {
               case VK_LEFT:
                    if (vd3To.wDay != 0)
                         MoveSelCurMonth (vd3To.wDay - 1);
                    else
                        if (FMonthPrev ())
                            MoveSelNewMonth (CDaysMonth (&vd3To) - 1);
                    break;

               case VK_RIGHT:
                    if ((iTemp = vd3To.wDay + 1) < vcDaysMonth)
                         MoveSelCurMonth ((WORD)iTemp);
                    else
                        if (FMonthNext ())
                            MoveSelNewMonth (0);
                    break;

               case VK_UP:
                    if ((iTemp = vd3To.wDay - 7) >= 0)
                         MoveSelCurMonth ((WORD)iTemp);
                    else
                        if (FMonthPrev ())
                            MoveSelNewMonth (CDaysMonth (&vd3To) + iTemp);
                    break;


               case VK_DOWN:
                    if ((iTemp = vd3To.wDay + 7) < vcDaysMonth)
                         MoveSelCurMonth ((WORD)iTemp);
                    else
                         {
                         iTemp -= vcDaysMonth;
                         if (FMonthNext ())
                              MoveSelNewMonth (iTemp);
                         }
                    break;

               case VK_PRIOR:
                    ShowMonthPrevNext (FALSE);
                    break;

               case VK_NEXT:
                    ShowMonthPrevNext (TRUE);
                    break;

               case VK_TAB:
                    /* Switch to the notes area. */
                    CalSetFocus (vhwnd2C);
                    break;

               case VK_RETURN:
		    /* Switch to day mode for the selected day. */
                    DayMode (&vd3Sel);
                    break;

               default:
                    return (FALSE);
               }
          return (TRUE);
          }
     return (FALSE);
     }
```

## Description

FCalKey ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared as `hwnd`. See the source comment above. |
| `kc` | Declared as `kc`. See the source comment above. |
| `lParam` | Declared as `lParam`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `code`, `code`, `hwnd`, `kc`, `lParam`.
- Calls detected in the body (see Calls section): `moveselcurmonth`, `fmonthprev`, `moveselnewmonth`, `cdaysmonth`, `fmonthnext`, `showmonthprevnext`, `calsetfocus`, `daymode`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L504) | 504 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L229) | 229 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 504

	  case WM_KEYDOWN:
	       fActed = FCalKey (hwnd, wParam, lParam);
	       break;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 229
BOOL PASCAL     FScrollMonth (int, WORD);
BOOL PASCAL     FHorizScrollMonth (int, WORD); /* added 11/3/88 for hscroll */
BOOL PASCAL     FCalKey (HWND, WORD, LONG);
VOID PASCAL     MoveSelCurMonth (WORD);
VOID PASCAL     InvalidateMonth (VOID);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [CDaysMonth](/functions/calendar/cdaysmonth) — `int PASCAL CDaysMonth (pd3) D3 *pd3;`
- [DayMode](/functions/calendar/daymode) — `VOID PASCAL DayMode (pd3) D3 *pd3;`
- [FMonthNext](/functions/calendar/fmonthnext) — `BOOL PASCAL FMonthNext ()`
- [FMonthPrev](/functions/calendar/fmonthprev) — `BOOL PASCAL FMonthPrev ()`
- [MoveSelCurMonth](/functions/calendar/moveselcurmonth) — `VOID PASCAL MoveSelCurMonth (wDaySel) WORD wDaySel; /* The new day to select. */`
- [MoveSelNewMonth](/functions/calendar/moveselnewmonth) — `VOID PASCAL MoveSelNewMonth (wDaySel) WORD wDaySel;`
- [ShowMonthPrevNext](/functions/calendar/showmonthprevnext) — `VOID PASCAL ShowMonthPrevNext (BOOL fNext)`

## Related

- [FMonthPrev](/functions/calendar/fmonthprev) (`WIN31/APPS/CALENDAR/CALMON2.C:22`)
- [FMonthNext](/functions/calendar/fmonthnext) (`WIN31/APPS/CALENDAR/CALMON2.C:41`)
- [ShowMonthPrevNext](/functions/calendar/showmonthprevnext) (`WIN31/APPS/CALENDAR/CALMON2.C:61`)
- [UpdateMonth](/functions/calendar/updatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:80`)
- [MouseSelectDay](/functions/calendar/mouseselectday) (`WIN31/APPS/CALENDAR/CALMON2.C:111`)
- [FScrollMonth](/functions/calendar/fscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:149`)
- [FHorizScrollMonth](/functions/calendar/fhorizscrollmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:228`)
- [MoveSelCurMonth](/functions/calendar/moveselcurmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:373`)
- [MoveSelNewMonth](/functions/calendar/moveselnewmonth) (`WIN31/APPS/CALENDAR/CALMON2.C:400`)
- [JumpDate](/functions/calendar/jumpdate) (`WIN31/APPS/CALENDAR/CALMON2.C:420`)
- [InvalidateMonth](/functions/calendar/invalidatemonth) (`WIN31/APPS/CALENDAR/CALMON2.C:447`)
- [FFetchTargetDate](/functions/calendar/ffetchtargetdate) (`WIN31/APPS/CALENDAR/CALMON2.C:455`)
