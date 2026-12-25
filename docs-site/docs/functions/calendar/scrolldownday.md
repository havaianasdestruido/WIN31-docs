---
title: "ScrollDownDay function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALDAY.C, lines 438–544. Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 438 to 544 in the calendar module of WIN31-docs."
keywords: ["ScrollDownDay", "ScrollDownDay", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/scrolldownday"
sidebar_label: "ScrollDownDay"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ScrollDownDay function reference \u00b7 WIN31-docs", "name": "ScrollDownDay", "description": "Function defined in WIN31/APPS/CALENDAR/CALDAY.C, lines 438\u2013544. Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 438 to 544 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/scrolldownday", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ScrollDownDay", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/scrolldownday"}]}, {"@type": "SoftwareSourceCode", "name": "ScrollDownDay", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L438-L544"}]}`}</script>
</Head>

# `ScrollDownDay`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALDAY.C, lines 438–544.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L438-L544) |
| Line range | 438–544 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `d01b916a450deb83…` |
| Symbol ID | `ScrollDownDay-8e8292df` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L247), lines 247–247

## Signature

```c
VOID PASCAL far ScrollDownDay (ctmNew, fScrollBar, fSizing) int ctmNew; BOOL fScrollBar; BOOL fSizing;
```

## Full definition

```c
VOID PASCAL far ScrollDownDay (ctmNew, fScrollBar, fSizing)

int  ctmNew;
BOOL fScrollBar;
BOOL fSizing;

     {

     register int ctm;
     register int ln;
     LD   ldTemp;
     RECT rect;
     HDC  hDC;
     TM   tmFirstOld;
     extern int PASCAL cchTimeMax;

#ifdef DBCS
     char sz[CCHTIMESZ + 6];	/* room for DBCS time suffix */
#else
     char sz[CCHTIMESZ];
#endif

     int iwidthtm;
     int cch;

     /* Register current changes and hide the caret. */
     if (vhwndFocus == vhwnd3)
	  CalSetFocus ((HWND)NULL);

     tmFirstOld = vtld [0].tm;


     for (ctm = 0; ctm <(ctmNew) && FGetPrevLd (vtld [0].tm, &ldTemp) ; ctm++)
	  {
	  ScrollDownTld (1);
	  vtld [0] = ldTemp;
     }

     if (ctm != 0)
	  {
	  /* Get rid of am or pm on top line of window if it's not noon.
	     Note - it's OK to execute this code even if in 24 hour mode
	     since we will just be putting spaces over spaces.
	  */
          if (tmFirstOld != TMNOON)
	       {
	       hDC = CalGetDC (vhwnd2B);
	       cch = GetTimeSz (tmFirstOld, sz);
               iwidthtm = LOWORD (GetTextExtent (hDC, sz, 5)); /* width of time string
							       + the blank following it */
#ifdef DBCS
	       {
	       extern int cchTimeMaxDBCS;   // Initialized in 'CalInit()'
               TextOut (hDC, vxcoApptTime + iwidthtm, vycoQdFirst,
			(LPSTR)vszBlankString, cchTimeMaxDBCS+2);
	       }
#else
               TextOut (hDC, vxcoApptTime + iwidthtm, vycoQdFirst,
			(LPSTR)vszBlankString,cchTimeMax+2);
#endif
	       ReleaseDC (vhwnd2B, hDC);
	       }

	  GetClientRect (vhwnd2B, (LPRECT)&rect);
	  rect.top = vycoQdFirst;
	  rect.bottom = vycoQdMax;
          ScrollWindow (vhwnd2B, 0, ctm * vcyLineToLine, &rect,&rect);
          }

     /* Need to reset focus even if nothing has scrolled since
	the focus got turned off above.
     */
     ln = 0;
     if (fScrollBar)
          ln = min (vlnCur + ctm , vlnLast);

     vfUpdate = FALSE;
     SetQdEc (ln);
     vfUpdate = TRUE;

     /* When SetQdEc validates the appointment edit control, the
	corresponding rectangle of its parent (wnd2B) gets validated
	too.  If this is in the portion of wnd2B that was invalidated
	by the scroll, we must invalidate it now so it gets painted
	by DayPaint.
	We brought in ctm new lines at the top of wnd2B, so if the
	new ln (the position of the appointment edit control) is
	less than ctm, it's in the invalidated portion of wnd2B.
	Note that if ctm == 0, ln can't be less, so this case is OK.
	If we are resizing, whole window will be repainted.
     */
     if (ln < ctm || fSizing)
          InvalidateParentQdEc (ln);

     if (ctm != 0)
          {
	  UpdateWindow (vhwnd2B);
	  AdjustDayScrollPos (-ctm);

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
| `fSizing` | Declared in the signature as `fSizing`. No further role is stated in the source comments. |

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
- Global(s) declared for this file referenced by name in the body: `vfUpdate`, `PASCAL`, `PASCAL`, `PASCAL`, `hDC`, `tm`, `tm`, `code`, `ctmNew`, `fScrollBar`, `fSizing`, `ctmNew`, `fScrollBar`, `ln`, `ln`, `ln`.
- Calls detected in the body (see Calls section): `calsetfocus`, `fgetprevld`, `scrolldowntld`, `calgetdc`, `gettimesz`, `setqdec`, `invalidateparentqdec`, `adjustdayscrollpos`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FCalSize | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L120) | 120 | call | confirmed |
| FScrollDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L390) | 390 | call | confirmed |
| FScrollDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L398) | 398 | call | confirmed |
| FKeyFiltered | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L144) | 144 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L247) | 247 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 120
			    /* If there is going to be extra space at bottom
			       of window, scroll to fill that space. */
			    ScrollDownDay(dln, TRUE, TRUE);

                            }
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 390
	  {
	  case SB_LINEUP:
	       ScrollDownDay (1, TRUE, FALSE);
	       break;

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 398

	  case SB_PAGEUP:
	       ScrollDownDay (vlnLast, TRUE, FALSE);
	       break;

```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 144
                     */
                    if (vlnCur == 0)
                        ScrollDownDay (1, FALSE, FALSE);
                    else
                        SetQdEc (vlnCur-1);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 247
BOOL PASCAL     FScrollDay (int, WORD);
VOID PASCAL far ScrollUpDay (int, BOOL);
VOID PASCAL far ScrollDownDay (int, BOOL, BOOL);
VOID PASCAL     InvalidateParentQdEc (int);
int  PASCAL     YcoFromLn (int);
```

## Calls

- [AdjustDayScrollPos](/functions/calendar/adjustdayscrollpos) — `VOID PASCAL AdjustDayScrollPos (ctm) int ctm; /* Positive to increase thumb position (towards bottom of window), negative to decrease thumb (towards top of window). */`
- [CalGetDC](/functions/calendar/calgetdc) — `HDC PASCAL far CalGetDC (hwnd) HWND hwnd;`
- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [FGetPrevLd](/functions/calendar/fgetprevld) — `BOOL PASCAL FGetPrevLd (tm, pld) TM tm; LD *pld;`
- [GetTimeSz](/functions/calendar/gettimesz) — `int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */`
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) — `VOID PASCAL InvalidateParentQdEc (ln) int ln;`
- [ScrollDownTld](/functions/calendar/scrolldowntld) — `VOID PASCAL ScrollDownTld (cld) int cld;`
- [SetQdEc](/functions/calendar/setqdec) — `VOID PASCAL far SetQdEc (ln) int ln;`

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
- [ScrollUpDay](/functions/calendar/scrollupday) (`WIN31/APPS/CALENDAR/CALDAY.C:549`)
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:668`)
- [YcoFromLn](/functions/calendar/ycofromln) (`WIN31/APPS/CALENDAR/CALDAY.C:690`)
- [LnFromYco](/functions/calendar/lnfromyco) (`WIN31/APPS/CALENDAR/CALDAY.C:701`)
- [SetQdEc](/functions/calendar/setqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:714`)
