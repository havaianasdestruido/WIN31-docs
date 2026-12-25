---
title: "DayPaint function reference · WIN31-docs"
description: "DayPaint */ Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 146 to 230 in the calendar module of WIN31-docs. Signature VOID PASCAL DayPaint (hDC) HDC hDC;."
keywords: ["DayPaint", "DayPaint", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/daypaint"
sidebar_label: "DayPaint"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DayPaint function reference \u00b7 WIN31-docs", "name": "DayPaint", "description": "DayPaint */ Defined in WIN31/APPS/CALENDAR/CALDAY.C lines 146 to 230 in the calendar module of WIN31-docs. Signature VOID PASCAL DayPaint (hDC) HDC hDC;.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/daypaint", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DayPaint", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/daypaint"}]}, {"@type": "SoftwareSourceCode", "name": "DayPaint", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L146-L230"}]}`}</script>
</Head>

# `DayPaint`

DayPaint */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L146-L230) |
| Line range | 146–230 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `da34295821b28d83…` |
| Symbol ID | `DayPaint-e5f3a141` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L240), lines 240–240

## Signature

```c
VOID PASCAL DayPaint (hDC) HDC hDC;
```

## Full definition

```c
VOID PASCAL DayPaint (hDC)

HDC  hDC;

     {

#ifdef DBCS
     char sz [CCHTIMESZ + 6];	/* room for DBCS time suffix */
#else
     char sz [CCHTIMESZ];
#endif
     register int  ycoText;
     register int  ln;
     int  cch;
     TM   tm;
     char *pchQd;
     RECT rectQd;
     BYTE *pbTqr;
     LONG lSel;
     WORD otqr;

     pbTqr = PbTqrLock ();
     rectQd.right = vxcoQdMax ;
     rectQd.left = vxcoQdFirst;

     for (ln = 0; ln < vcln; ln++)
	  {
	  ycoText = YcoFromLn (ln);

	  if (FAlarm (ln))
	       DrawAlarmBell (hDC, ycoText);

	  cch = GetTimeSz (tm = vtld [ln].tm, sz);

	  /* Display am or pm only for the first appointment in the window
	     and for noon.
	  */
	  if (ln != 0 && tm != TMNOON)
	      cch = 5;

          TextOut (hDC, vxcoApptTime, ycoText, (LPSTR)sz, cch);

	  rectQd.top = YcoFromLn (ln);
	  rectQd.bottom = rectQd.top + vcyFont;
	  pchQd = "";
	  if ((otqr = vtld [ln].otqr) != OTQRNIL)
	       pchQd = (char *)(pbTqr + otqr + CBQRHEAD);

	  DrawText (hDC, (LPSTR)pchQd, -1, (LPRECT)&rectQd,
		    DT_NOPREFIX | DT_SINGLELINE | DT_LEFT | DT_TOP);
	  if (ln == vlnCur)
	       {
	       /* We have just painted the appointment that has the
		  edit control.  In order to keep "flashing" to a minimum,
		  we want to prevent the edit control from repainting,
		  but we do need to get the highlight back up.
		  So:
		  1) Validate the edit control to prevent repainting.
		  2) Disable redraw.
		  3) Fetch and save the current selection.
		  4) Set the selection to null (redraw is off, so this
		     will not affect the highlight).
		  5) Enable redraw.
		  6) Set the selection back to the saved value.  Since redraw
		     is enabled this will highlight the selected characters.
	       */
#ifdef DISABLE
	       ValidateRect (vhwnd3, (LPRECT)NULL);
	       SendMessage (vhwnd3, WM_SETREDRAW, FALSE, 0L);
	       lSel = SendMessage (vhwnd3, EM_GETSEL, 0, 0L);
	       SendMessage (vhwnd3, EM_SETSEL, 0, 0L);
	       SendMessage (vhwnd3, WM_SETREDRAW, TRUE, 0L);
	       SendMessage (vhwnd3, EM_SETSEL, 0, lSel);
#else
               /* don't try to be fancy.  If only part of hilight in update
                * region, there was bug with selection being half inverted,
                * half normal.  This solved it.  10-Jun-1987.
                */
               lSel = SendMessage (vhwnd3, EM_GETSEL, 0, 0L);
               SendMessage (vhwnd3, EM_SETSEL, 0, lSel);
#endif
	       }
	  }
     DrUnlockCur ();
     }
```

## Description

DayPaint */

### Parameters

| Parameter | Notes |
| --- | --- |
| `hDC` | Declared as `hDC`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `hDC`, `tm`, `tm`, `ln`, `ln`, `ln`.
- Calls detected in the body (see Calls section): `pbtqrlock`, `ycofromln`, `falarm`, `drawalarmbell`, `gettimesz`, `drunlockcur`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalPaint | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L89) | 89 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L240) | 240 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 89

          if (vfDayMode)
               DayPaint (hDC);
          else
               {
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 240
VOID PASCAL     DayMode (D3 *);
VOID PASCAL     SwitchToDate (D3 *);
VOID PASCAL     DayPaint (HDC);
VOID PASCAL     FillTld (TM);
VOID PASCAL     ScrollDownTld (int);
```

## Calls

- [DrawAlarmBell](/functions/calendar/drawalarmbell) — `VOID PASCAL DrawAlarmBell (hDC, yco) HDC hDC; int yco;`
- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [FAlarm](/functions/calendar/falarm) — `BOOL PASCAL FAlarm (ln) int ln;`
- [GetTimeSz](/functions/calendar/gettimesz) — `int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */`
- [PbTqrLock](/functions/calendar/pbtqrlock) — `BYTE * PASCAL PbTqrLock ()`
- [YcoFromLn](/functions/calendar/ycofromln) — `int PASCAL YcoFromLn (ln) int ln;`

## Related

- [DayMode](/functions/calendar/daymode) (`WIN31/APPS/CALENDAR/CALDAY.C:31`)
- [SwitchToDate](/functions/calendar/switchtodate) (`WIN31/APPS/CALENDAR/CALDAY.C:93`)
- [FillTld](/functions/calendar/filltld) (`WIN31/APPS/CALENDAR/CALDAY.C:235`)
- [ScrollDownTld](/functions/calendar/scrolldowntld) (`WIN31/APPS/CALENDAR/CALDAY.C:284`)
- [ScrollUpTld](/functions/calendar/scrolluptld) (`WIN31/APPS/CALENDAR/CALDAY.C:299`)
- [FGetNextLd](/functions/calendar/fgetnextld) (`WIN31/APPS/CALENDAR/CALDAY.C:311`)
- [FGetPrevLd](/functions/calendar/fgetprevld) (`WIN31/APPS/CALENDAR/CALDAY.C:341`)
- [FScrollDay](/functions/calendar/fscrollday) (`WIN31/APPS/CALENDAR/CALDAY.C:376`)
- [ScrollDownDay](/functions/calendar/scrolldownday) (`WIN31/APPS/CALENDAR/CALDAY.C:438`)
- [ScrollUpDay](/functions/calendar/scrollupday) (`WIN31/APPS/CALENDAR/CALDAY.C:549`)
- [InvalidateParentQdEc](/functions/calendar/invalidateparentqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:668`)
- [YcoFromLn](/functions/calendar/ycofromln) (`WIN31/APPS/CALENDAR/CALDAY.C:690`)
- [LnFromYco](/functions/calendar/lnfromyco) (`WIN31/APPS/CALENDAR/CALDAY.C:701`)
- [SetQdEc](/functions/calendar/setqdec) (`WIN31/APPS/CALENDAR/CALDAY.C:714`)
