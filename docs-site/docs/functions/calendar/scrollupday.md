---
title: "ScrollUpDay function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALDAY.C, lines 549–663. Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 549 to 663 in the calendar module of WIN31-docs."
keywords: ["ScrollUpDay", "ScrollUpDay", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/scrollupday"
sidebar_label: "ScrollUpDay"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ScrollUpDay function reference \u00b7 WIN31-docs", "name": "ScrollUpDay", "description": "Function defined in WIN31/APPS/CALENDAR/CALDAY.C, lines 549\u2013663. Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 549 to 663 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/scrollupday", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ScrollUpDay", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/scrollupday"}]}, {"@type": "SoftwareSourceCode", "name": "ScrollUpDay", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L549-L663"}]}`}</script>
</Head>

# `ScrollUpDay`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALDAY.C, lines 549–663.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L549-L663) |
| Line range | 549–663 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `f2d533705da6af2f…` |
| Symbol ID | `ScrollUpDay-07998baf` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L246), lines 246–246

## Signature

```c
VOID PASCAL far ScrollUpDay (ctmNew, fScrollBar) int ctmNew; BOOL fScrollBar;
```

## Full definition

```c
VOID PASCAL far ScrollUpDay (ctmNew, fScrollBar)

int  ctmNew;
BOOL fScrollBar;
     {

     register int ctm;
     register int ln;
     LD   ldTemp;
     RECT rect;
     HDC  hDC;


     /* Register current edits and hide the caret. */
     if (vhwndFocus == vhwnd3)
	  CalSetFocus ((HWND)NULL);

     for (ctm = 0; ctm < (ctmNew) && FGetNextLd (vtld [vlnLast].tm, &ldTemp);
      ctm++)
	  {
	  ScrollUpTld (1);
	  vtld [vlnLast] = ldTemp;
	  }

     if (ctm != 0)
	  {
	  GetClientRect (vhwnd2B, (LPRECT)&rect);
	  rect.top = vycoQdFirst;
	  rect.bottom = vycoQdMax;
          ScrollWindow (vhwnd2B, 0, -ctm * vcyLineToLine, &rect, &rect);

          if (wID==SB_PAGEDOWN)
              {
              /* Fix the problem of not repainting some times when scrolling */
              rect.top=vycoQdFirst;
              rect.bottom =vycoQdMax-(ctm*vcyLineToLine);
              rect.right=vxcoQdMax;
              rect.left=0;
              InvalidateRect(vhwnd2B, &rect, TRUE);
              }

	  /* If in 12 hour mode, put am/pm on first appointment in the window. */
	  if (!vfHour24)
	       {
#if FIXEDFONTWIDTH
               char *sz;
	       extern char PASCAL sz1159[];
               extern char PASCAL sz2359[];
#else
#ifdef DBCS
	       char sz[CCHTIMESZ + 6];	/* room for DBCS suffix */
#else
               char sz[CCHTIMESZ];
#endif //DBCS
               int cch;
#endif

               hDC = CalGetDC (vhwnd2B);

/* This has the problem that spaces do not have the same width as numbers
   in the new system fonts.  Depending on vxcoAmPm as the constant position
   for where AM and PM should be offset is no longer safe.  This is just a
   bandaid and should be written correctly later.  17 July 1989  Clark Cyr */

#if FIXEDFONTWIDTH
               sz=(vtld[0].tm < TMNOON ? sz1159 : sz2359);
               TextOut(hDC, vxcoAmPm, vycoQdFirst, sz , lstrlen(sz));
#else
	       cch = GetTimeSz (vtld[0].tm, sz);
               TextOut (hDC, vxcoApptTime, vycoQdFirst, (LPSTR)sz, cch);
#endif
	       ReleaseDC (vhwnd2B, hDC);
               }

         }
     /* Need to reset focus even if nothing has scrolled since
	the focus got turned off above.
     */
     ln = vlnLast;
     if (fScrollBar)
          ln = max (vlnCur - ctm, 0);

     vfUpdate = FALSE;
     SetQdEc (ln);
     vfUpdate = TRUE;

     /* When SetQdEc validates the appointment edit control, the
	corresponding rectangle of its parent (wnd2B) gets validated
	too.  If this is in the portion of wnd2B that was invalidated
	by the scroll, we must invalidate it now so it gets painted
	by DayPaint.
	We brought in ctm new lines at the bottom of wnd2B, so if the
	new ln (the position of the appointment edit control) is
	greater than vlnLast - ctm, it's in the invalidated portion of wnd2B.
	Note that if ctm == 0, ln can't be greater, so this case is OK.
     */
     if (ln > vlnLast - ctm)
	  InvalidateParentQdEc (ln);

     if (ctm != 0)
	  {
	  rect.top = YcoFromLn(vlnLast);
	  rect.bottom = rect.top + vcyLineToLine;
	  InvalidateRect(vhwnd2B, (LPRECT)&rect, TRUE);
	  UpdateWindow (vhwnd2B);
	  AdjustDayScrollPos (ctm);

	  /* Need to update edit ctl window incase obscurred by popup. */
	  if (AnyPopup() && vhwnd3)
	      {
	      InvalidateRect(vhwnd3, (LPRECT)NULL, TRUE);
	      UpdateWindow(vhwnd3);
	      }
	  }
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `ctmNew` | Declared in the signature as `ctmNew`. No further role is stated in the source comments. |
| `fScrollBar` | Declared in the signature as `fScrollBar`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `VOID PASCAL far`.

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
- Global(s) declared for this file referenced by name in the body: `wID`, `vfUpdate`, `PASCAL`, `PASCAL`, `PASCAL`, `hDC`, `tm`, `tm`, `ctmNew`, `fScrollBar`, `ctmNew`, `fScrollBar`, `ln`, `ln`, `ln`.
- Calls detected in the body (see Calls section): `calsetfocus`, `fgetnextld`, `scrolluptld`, `calgetdc`, `lstrlen`, `gettimesz`, `setqdec`, `invalidateparentqdec`, `ycofromln`, `adjustdayscrollpos`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FScrollDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L394) | 394 | call | confirmed |
| FScrollDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L402) | 402 | call | confirmed |
| FKeyFiltered | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L131) | 131 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L246) | 246 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 394

          case SB_LINEDOWN:
               ScrollUpDay (1, TRUE);
	       break;

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 402

	  case SB_PAGEDOWN:
               ScrollUpDay (vlnLast, TRUE);
	       break;

```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 131
                     */
                    if (vlnCur == vlnLast)
                         ScrollUpDay (1, FALSE);
                    else
                         SetQdEc (vlnCur + 1);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 246
BOOL PASCAL     FGetPrevLd (TM, LD *);
BOOL PASCAL     FScrollDay (int, WORD);
VOID PASCAL far ScrollUpDay (int, BOOL);
VOID PASCAL far ScrollDownDay (int, BOOL, BOOL);
VOID PASCAL     InvalidateParentQdEc (int);
```

## Calls

- [AdjustDayScrollPos](/functions/calendar/adjustdayscrollpos) — `VOID PASCAL AdjustDayScrollPos (ctm) int ctm; /* Positive to increase thumb position (towards bottom of window), negative to decrease thumb (towards top of window). */`
- [CalGetDC](/functions/calendar/calgetdc) — `HDC PASCAL far CalGetDC (hwnd) HWND hwnd;`
- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [FGetNextLd](/functions/calendar/fgetnextld) — `BOOL PASCAL FGetNextLd (tm, pld) TM tm; LD *pld;`
- [GetTimeSz](/functions/calendar/gettimesz) — `int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */`
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) — `VOID PASCAL InvalidateParentQdEc (ln) int ln;`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`
- [ScrollUpTld](/functions/calendar/scrolluptld) — `VOID PASCAL ScrollUpTld (cld) int cld;`
- [SetQdEc](/functions/calendar/setqdec) — `VOID PASCAL far SetQdEc (ln) int ln;`
- [YcoFromLn](/functions/calendar/ycofromln) — `int PASCAL YcoFromLn (ln) int ln;`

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
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:668`)
- [YcoFromLn](/functions/calendar/ycofromln) (`WIN31/APPS/CALENDAR/CALDAY.C:690`)
- [LnFromYco](/functions/calendar/lnfromyco) (`WIN31/APPS/CALENDAR/CALDAY.C:701`)
- [SetQdEc](/functions/calendar/setqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:714`)
