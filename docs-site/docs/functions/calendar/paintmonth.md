---
title: "PaintMonth function reference · WIN31-docs"
description: "PaintMonth */ Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 186 to 306 in the calendar module of WIN31-docs. Signature VOID PASCAL PaintMonth (hDC) HDC hDC;."
keywords: ["PaintMonth", "PaintMonth", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/paintmonth"
sidebar_label: "PaintMonth"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PaintMonth function reference \u00b7 WIN31-docs", "name": "PaintMonth", "description": "PaintMonth */ Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 186 to 306 in the calendar module of WIN31-docs. Signature VOID PASCAL PaintMonth (hDC) HDC hDC;.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/paintmonth", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PaintMonth", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/paintmonth"}]}, {"@type": "SoftwareSourceCode", "name": "PaintMonth", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L186-L306"}]}`}</script>
</Head>

# `PaintMonth`

PaintMonth */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L186-L306) |
| Line range | 186–306 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `add811f9d1ccbe92…` |
| Symbol ID | `PaintMonth-8e3b2c99` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L209), lines 209–209

## Signature

```c
VOID PASCAL PaintMonth (hDC) HDC hDC;
```

## Full definition

```c
VOID PASCAL PaintMonth (hDC)
     HDC  hDC;
     {
     int  xcoBox;
     int  ycoBox;
     int  dx;
     int  dy;
     int  xcoText;
     int  ycoText;
     int  cDay;
     int  cWeek;
     int  cch;
     char *pch;
     int  *pb;	    /* changed from BYTE to int */
     int  *pxcoCur;
     int  *pycoCur;
     char rgchDayAbbrevs[4];
     char rgch[CCHDATEDISP];
     DOSDATE dd;
     extern HANDLE PASCAL hinstTimeDate;
     int iWeekStart;	  /* week no. of month which will appear on top row
			    in monthview */
     int iWeekEnd;	  /* week no. which will appear on last row of
			    month view	*/
     int iDayStart;	  /* weekday which will appear on leftmost column */
     int iDayEnd;	  /* weekday which will appear on rightmost column */
     int i,j,k;
     int yOffset;
     int MarkedBits;	  /* the marked bits extracted from a day */
     RECT rect;

     dd.year  = vd3Sel.wYear + 1980;
     dd.month = vd3Sel.wMonth + 1;

     cch = GetLongDateString(&dd, rgch, GDS_LONG | GDS_NODAY);

     xcoText = (vcxWnd2B - cch * vcxFont) / 2;
     ycoText = 2;

     TextOut(hDC, xcoText, ycoText, (LPSTR)rgch, cch );

     iDayEnd = 7;
     iWeekEnd = vcWeeksMonth + 2;

     /* for an unscrolled window */
     if ((vmScrollPos == 0) && (hmScrollPos == 0))
         {
	 iWeekStart = 0;
	 iDayStart = 0;
	 pb =  vrgbMonth;
	 pycoCur = vrgycoGrid;
         }
     else       /* scrolled window */
         {
	 iWeekStart = vmScrollPos +1;
	 iDayStart  = hmScrollPos;
	 pycoCur   = vrgycoGrid + iWeekStart -(vmScrollPos + 1);
	 pb	   = vrgbMonth + (iWeekStart -1)*7 + iDayStart;
         }

     ycoBox = *pycoCur;
     dy = *pycoCur -ycoBox;
     pxcoCur = vrgxcoGrid;
     pb -= iDayStart - hmScrollPos ;

     /* display "S M T W ..." above month grid */
     for (cDay = iDayStart; cDay < iDayEnd; cDay++ )
         {
         int cchT;
         xcoBox = *pxcoCur++;
         dx = *pxcoCur -xcoBox;
               cchT = LoadString(hinstTimeDate, IDS_DAYABBREVS+cDay,
                                 (LPSTR)rgchDayAbbrevs, 4);

         xcoText = xcoBox + (dx - cchT*vcxFont)/2;
         ycoText = vcyWnd2BTop -vcyLineToLine;
         TextOut (hDC, xcoText, ycoText, (LPSTR)rgchDayAbbrevs, cchT);
         }

     /* draw the month grid and fill in the dates */
     for (cWeek = iWeekStart ; cWeek < iWeekEnd ; cWeek++,pb+=iDayStart)
	  {
	  ycoBox = *pycoCur++;
          dy = *pycoCur - ycoBox;
	  pxcoCur = vrgxcoGrid;

	  for (cDay = iDayStart; cDay < iDayEnd ; cDay++, pb++)
               {
               xcoBox = *pxcoCur++;
               dx = *pxcoCur - xcoBox;

	       if  (*pb !=0)
                    {
                    cch = 2;
		    ByteTo2Digs (*pb & ~(MARK_BOX| TODAY), pch = rgch);

		    if (*pch == '0')
                         {
                         cch--;
			 pch++;
                         }
                    xcoText = xcoBox + (dx - cch * vcxFont) / 2;
		    ycoText = ycoBox + vcyBorder + (dy	- vcyFont) / 2;

		    /* draw mark symbols, if any */
		    if (MarkedBits = ((~CLEARMARKEDBITS) & (*pb)))
			DrawMark (hDC, xcoBox, ycoText, dx, MarkedBits);

		    if (*pb & TODAY)
			 ShowToday (hDC, xcoBox, ycoText, dx);

                    TextOut (hDC, xcoText, ycoText, (LPSTR)pch, cch);
                    }
               }
	  }

     InvertDay (hDC, vd3Sel.wDay);
     /* Don't mess with the caret position if the notes have the focus. */
     if (vhwndFocus == vhwnd2B)
	  PositionCaret ();
     }
```

## Description

PaintMonth */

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hDC`, `hDC`, `hDC`, `xcoBox`, `ycoText`, `dx`, `MarkedBits`, `hDC`, `xcoBox`, `ycoText`, `dx`, `hDC`, `wDay`, `wDay`.
- Calls detected in the body (see Calls section): `byteto2digs`, `drawmark`, `showtoday`, `invertday`, `positioncaret`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalPaint | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L93) | 93 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L209) | 209 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 93
               {
               PaintMonthGrid (hDC);
               PaintMonth (hDC);
               }
          }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 209
VOID PASCAL     BuildMonthGrid (VOID);
VOID PASCAL     PaintMonthGrid (HDC);
VOID PASCAL     PaintMonth (HDC);
VOID PASCAL     DrawMark (HDC, int, int, int, int);
VOID PASCAL     ShowToday (HDC, int, int, int);
```

## Calls

- [ByteTo2Digs](/functions/calendar/byteto2digs) — `VOID PASCAL ByteTo2Digs (b, pch) BYTE b; /* The byte to convert from binary to ASCII. */ char *pch; /* Pointer to output buffer (must be at least 2 chars long. */`
- [DrawMark](/functions/calendar/drawmark) — `VOID PASCAL DrawMark (hDC, xcoBox, ycoText, dx, MarkedBits) HDC hDC; int xcoBox; int ycoText; int dx; int MarkedBits;`
- [InvertDay](/functions/calendar/invertday) — `VOID PASCAL InvertDay (hDC, wDay) HDC hDC; WORD wDay;`
- [PositionCaret](/functions/calendar/positioncaret) — `VOID PASCAL PositionCaret ()`
- [ShowToday](/functions/calendar/showtoday) — `VOID PASCAL ShowToday (hDC, xcoBox, ycoText, dx) HDC hDC; int xcoBox; int ycoText; int dx;`

## Related

- [GetWeekday](/functions/calendar/getweekday) (`WIN31/APPS/CALENDAR/CALMONTH.C:22`)
- [CDaysMonth](/functions/calendar/cdaysmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:36`)
- [SetUpMonth](/functions/calendar/setupmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:61`)
- [BuildMonthGrid](/functions/calendar/buildmonthgrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:105`)
- [PaintMonthGrid](/functions/calendar/paintmonthgrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:161`)
- [DrawMark](/functions/calendar/drawmark) (`WIN31/APPS/CALENDAR/CALMONTH.C:333`)
- [ShowToday](/functions/calendar/showtoday) (`WIN31/APPS/CALENDAR/CALMONTH.C:394`)
- [InvertDay](/functions/calendar/invertday) (`WIN31/APPS/CALENDAR/CALMONTH.C:408`)
- [PositionCaret](/functions/calendar/positioncaret) (`WIN31/APPS/CALENDAR/CALMONTH.C:425`)
- [MapDayToRect](/functions/calendar/mapdaytorect) (`WIN31/APPS/CALENDAR/CALMONTH.C:445`)
- [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:474`)
- [DtFromPd3](/functions/calendar/dtfrompd3) (`WIN31/APPS/CALENDAR/CALMONTH.C:505`)
- [GetMarkedDays](/functions/calendar/getmarkeddays) (`WIN31/APPS/CALENDAR/CALMONTH.C:540`)
- [MonthMode](/functions/calendar/monthmode) (`WIN31/APPS/CALENDAR/CALMONTH.C:580`)
