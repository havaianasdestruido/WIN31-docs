---
title: "DrawMark function reference · WIN31-docs"
description: "DrawMark ***/ VOID PASCAL DrawMark (hDC, xcoBox, ycoText, dx, MarkedBits) purpose : To extract the Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 333 to 389"
keywords: ["DrawMark", "DrawMark", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/drawmark"
sidebar_label: "DrawMark"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DrawMark function reference \u00b7 WIN31-docs", "name": "DrawMark", "description": "DrawMark ***/ VOID PASCAL DrawMark (hDC, xcoBox, ycoText, dx, MarkedBits) purpose : To extract the Defined in WIN31/APPS/CALENDAR/CALMONTH.C lines 333 to 389", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drawmark", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DrawMark", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drawmark"}]}, {"@type": "SoftwareSourceCode", "name": "DrawMark", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L333-L389"}]}`}</script>
</Head>

# `DrawMark`

DrawMark ***/ VOID PASCAL DrawMark (hDC, xcoBox, ycoText, dx, MarkedBits) purpose : To extract the marked bits one by one and draw the corresp.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L333-L389) |
| Line range | 333–389 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `6585b6c866fefc09…` |
| Symbol ID | `DrawMark-f9bd5e6b` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L210), lines 210–210

## Signature

```c
VOID PASCAL DrawMark (hDC, xcoBox, ycoText, dx, MarkedBits) HDC hDC; int xcoBox; int ycoText; int dx; int MarkedBits;
```

## Full definition

```c
VOID PASCAL DrawMark (hDC, xcoBox, ycoText, dx, MarkedBits)
     HDC  hDC;
     int  xcoBox;
     int  ycoText;
     int  dx;
     int  MarkedBits;
     {
     int  xcoLeft;	  /* left x coordinate of box mark */
     int  xcoRight;	  /* right x coordinate of box mark */
     int  ycoTop;	  /* top y coordinate of box mark */
     int  ycoBottom;	  /* bottom y coordinate of box mark */

     /* Note - the assumption is that numeric digits will not have
        descenders.  Therefore, we subtract out the descent when
        calculating the space below the date digits in the monthly
        calendar display.
     */
     xcoLeft = xcoBox + (dx - 2 * vcxFont) / 2 - 2 * vcxBorder;
     xcoRight = xcoLeft + 2 * vcxFont + 6 * vcxBorder;
     ycoTop = ycoText - 2 * vcyBorder;
     ycoBottom = ycoText + vcyFont + max (vcyBorder - vcyDescent, 0);

     if (MarkedBits & MARK_BOX)   /* a box-type mark */
         {
         PatBlt (hDC, xcoLeft, ycoTop, xcoRight - xcoLeft + 1, vcyBorder, PATCOPY);
         PatBlt (hDC, xcoLeft, ycoBottom, xcoRight - xcoLeft + 1, vcyBorder, PATCOPY);

         PatBlt (hDC, xcoLeft, ycoTop, vcxBorder, ycoBottom - ycoTop + 1, PATCOPY);
         PatBlt (hDC, xcoRight, ycoTop, vcxBorder, ycoBottom - ycoTop + 1, PATCOPY);
         }

     if (MarkedBits & MARK_CIRCLE)	 /* a "o" -type mark */
	    Ellipse (hDC, xcoLeft - 7*vcxBorder, ycoBottom +2*vcyBorder,
		     xcoLeft - 3*vcxBorder, ycoBottom + 6*vcyBorder);

     if (MarkedBits & MARK_PARENTHESES)  /* a parentheses-type mark */
         {
         TextOut ( hDC, xcoLeft - 4*vcxFont/3,ycoText, vszMarkLeftParen, 1);
         TextOut ( hDC, xcoRight + 2*vcxBorder,ycoText, vszMarkRightParen,1);
         }

     if (MarkedBits & MARK_CROSS)     /* an "x" mark */
         {
         MoveTo (hDC, xcoLeft - 2*vcxBorder, ycoTop - 2*vcxBorder);
         LineTo (hDC, xcoLeft - 7*vcxBorder, ycoTop -6*vcxBorder);
         MoveTo (hDC, xcoLeft - 6*vcxBorder, ycoTop - 2*vcxBorder);
         LineTo (hDC, xcoLeft - vcxBorder, ycoTop -6*vcxBorder);
         }

     if (MarkedBits & MARK_UNDERSCORE)  /* a "_" mark */
         {
/*
         ycoBottom = ycoText + 14 * vcyBorder;
*/
         PatBlt (hDC, xcoLeft, ycoBottom, xcoRight - xcoLeft + 1, vcyBorder, PATCOPY);
         }
     }
```

## Description

DrawMark ***/ VOID PASCAL DrawMark (hDC, xcoBox, ycoText, dx, MarkedBits) purpose : To extract the marked bits one by one and draw the corresp. mark symbols next to the selected day in month mode. paramteters : hDC - the display context xcoBox - the x-coordinate of the left vertical edge of box containing selected day ycoText - y-coordinate of text to be written in box dx - width of box MarkedBits - variable with bits set corresp. to marks on selected day returns : none called by : PaintMonth **********************************************************************/

### Parameters

| Parameter | Notes |
| --- | --- |
| `hDC` | Declared as `hDC`. See the source comment above. |
| `xcoBox` | Declared as `xcoBox`. See the source comment above. |
| `ycoText` | Declared as `ycoText`. See the source comment above. |
| `dx` | Declared as `dx`. See the source comment above. |
| `MarkedBits` | Declared as `MarkedBits`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hDC`, `hDC`, `hDC`, `xcoBox`, `ycoText`, `dx`, `MarkedBits`, `hDC`, `xcoBox`, `ycoText`, `dx`, `hDC`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| PaintMonth | [WIN31/APPS/CALENDAR/CALMONTH.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMONTH.C#L292) | 292 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L210) | 210 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMONTH.C, line 292
		    /* draw mark symbols, if any */
		    if (MarkedBits = ((~CLEARMARKEDBITS) & (*pb)))
			DrawMark (hDC, xcoBox, ycoText, dx, MarkedBits);

		    if (*pb & TODAY)
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 210
VOID PASCAL     PaintMonthGrid (HDC);
VOID PASCAL     PaintMonth (HDC);
VOID PASCAL     DrawMark (HDC, int, int, int, int);
VOID PASCAL     ShowToday (HDC, int, int, int);
VOID PASCAL     InvertDay (HDC, WORD);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [GetWeekday](/functions/calendar/getweekday) (`WIN31/APPS/CALENDAR/CALMONTH.C:22`)
- [CDaysMonth](/functions/calendar/cdaysmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:36`)
- [SetUpMonth](/functions/calendar/setupmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:61`)
- [BuildMonthGrid](/functions/calendar/buildmonthgrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:105`)
- [PaintMonthGrid](/functions/calendar/paintmonthgrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:161`)
- [PaintMonth](/functions/calendar/paintmonth) (`WIN31/APPS/CALENDAR/CALMONTH.C:186`)
- [ShowToday](/functions/calendar/showtoday) (`WIN31/APPS/CALENDAR/CALMONTH.C:394`)
- [InvertDay](/functions/calendar/invertday) (`WIN31/APPS/CALENDAR/CALMONTH.C:408`)
- [PositionCaret](/functions/calendar/positioncaret) (`WIN31/APPS/CALENDAR/CALMONTH.C:425`)
- [MapDayToRect](/functions/calendar/mapdaytorect) (`WIN31/APPS/CALENDAR/CALMONTH.C:445`)
- [FMapCoToIGrid](/functions/calendar/fmapcotoigrid) (`WIN31/APPS/CALENDAR/CALMONTH.C:474`)
- [DtFromPd3](/functions/calendar/dtfrompd3) (`WIN31/APPS/CALENDAR/CALMONTH.C:505`)
- [GetMarkedDays](/functions/calendar/getmarkeddays) (`WIN31/APPS/CALENDAR/CALMONTH.C:540`)
- [MonthMode](/functions/calendar/monthmode) (`WIN31/APPS/CALENDAR/CALMONTH.C:580`)
