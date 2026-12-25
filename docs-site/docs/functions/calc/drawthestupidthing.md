---
title: "DrawTheStupidThing function reference · WIN31-docs"
description: "Paint the body of the calculator. Defined in WIN31/APPS/CALC/SCIDRAW.C lines 87 to 240 in the calc module of WIN31-docs. Signature void NEAR"
keywords: ["DrawTheStupidThing", "DrawTheStupidThing", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/drawthestupidthing"
sidebar_label: "DrawTheStupidThing"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DrawTheStupidThing function reference \u00b7 WIN31-docs", "name": "DrawTheStupidThing", "description": "Paint the body of the calculator. Defined in WIN31/APPS/CALC/SCIDRAW.C lines 87 to 240 in the calc module of WIN31-docs. Signature void NEAR", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/drawthestupidthing", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "DrawTheStupidThing", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/drawthestupidthing"}]}, {"@type": "SoftwareSourceCode", "name": "DrawTheStupidThing", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDRAW.C#L87-L240"}]}`}</script>
</Head>

# `DrawTheStupidThing`

Paint the body of the calculator.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIDRAW.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDRAW.C#L87-L240) |
| Line range | 87–240 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `1c6b870d16dcebcd…` |
| Symbol ID | `DrawTheStupidThing-ad234440` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L244), lines 244–244

## Signature

```c
void NEAR DrawTheStupidThing(void)
```

## Full definition

```c
void NEAR DrawTheStupidThing(void)
    {
    HDC            hDC;
    short          n, m,        /* Index values for key position, etc.    */
                   nx, nk=0,
                   yHigh=HIGH1, /* Height of a key.                       */
                   nTemp,       /* Some temps.                            */
                   nTemp1,
                   x, y,        /* Upper left of place to draw a key.     */
                   xSub,        /* Will contain pixel count of key text.  */
                   nBrush;      /* brush index.                           */
    DWORD          dwColor,     /* Color of the background brush to use.  */
                   dwLastColor=-1; /* Last color used.                    */
    PAINTSTRUCT    ps;          /* For BeginPaint.                        */
    HCURSOR        hCursor;     /* Handle to save cursor.                 */
    HPEN           hPen,        /* Used to make a color pen to draw key.  */
                   hPenOld;
    HANDLE         hTemp;       /* Used to check results of creates.      */
    short          yShift=nCalc*(yHigh+SEP); /* Amount to shift up.down.  */

    /* Array holding coordinates to draw rectangles on Scientific.        */
    RECT           rect;
    static  RECT   rectx[9]={130, 22, 235, 36,
                               4, 22, 124, 36,
                              87, 38, 164, 52,
                             168, 38, 187, 52,
                             194, 38, 209, 52,
                             216, 38, 235, 52,
                              94,  4, 235, 17,

                             /* These are for standard */
                              96, 21, 116, 34,
                              22,  4, 122, 17
                            };


    hCursor=SetCursor(LoadCursor(NULL,IDC_WAIT)); /*Do the hourglass trot.*/
    ShowCursor(TRUE);

    hDC=BeginPaint(hgWnd, &ps);
    hPenOld=SelectObject(hDC, GetStockObject(BLACK_PEN));
    hTemp=CreateSolidBrush(GetSysColor(COLOR_WINDOW));
    SelectObject(hDC, hTemp);

    /* Fill the background since the DefDlgProc no longer does it in      */
    /* Win3.0.  hBrushBk loaded in scimain.c--WinMain. Paintstruct has the*/
    /* window rect that needs filling.                                    */

    FillRect(hDC, &ps.rcPaint, hBrushBk);

    /* Draw boxes for indicators.  Faster and less code than using static */
    /* rectangles from the RC file.                                       */


    n=7+(nCalc*2); /* Either 7 or 9 depending on nCalc                 */

    for (nx=nCalc*7; nx<n; nx++)
        {
        rect.left=rectx[nx].left;
        rect.right=rectx[nx].right;
        rect.top=rectx[nx].top;
        rect.bottom=rectx[nx].bottom;

        MapDialogRect(hgWnd, &rect);
        Rectangle(hDC, rect.left, rect.top, rect.right, rect.bottom);
        }

    n=0;
    m=0;

    /* This nukes the COLOR_WINDOW brush create for the rectangles.       */
    hTemp=GetStockObject(WHITE_BRUSH);
    if (hTemp)
        DeleteObject(SelectObject(hDC, hTemp));

    for (nx=0; nx < NUMKEYS; nx++)
        {
        if (keys[nx].type==nCalc)
            continue;

        nk++;

        if (nk>=nK[nCalc]-2)
            {
            xAdd=tmw/3;
            x=BORDER+((nk-(nK[nCalc]-2))*(tmw+xAdd+SEP));
            y=TOPROW-yShift;
            }
        else
            {
            xAdd=0;
            x=xBordAdd+BORDER+(n*(tmw+SEP));
            y=ROW0+(m*(yHigh+SEP))-yShift;
            }

        /* If this is a color display, color the keys.  Otherwise B&W.    */
        if (bColor)
            {
            dwColor=color[keys[nx].kc];        /* Get pen index.          */

            /* Only create another pen if needed.                         */
            if (dwColor!=dwLastColor)
                hPen=CreatePen(0, 1, dwColor); /* Create the colored brush*/

            if (hPen)
                {
                hTemp=SelectObject(hDC, hPen);         /* Select it.  */

                /* Don't delete the gray pen that we're using a lot.  */
                if (hTemp !=hPen)
                    DeleteObject(hTemp);
                }

            dwLastColor=dwColor;
            SetTextColor(hDC, color[keys[nx].tc]);
            }


        /* Draw the key.                                                  */
        RoundRect(hDC, x, y*YV, x+tmw+xAdd, (y+yHigh)*YV, 10,20);

        /* Get length of text to write inside key.                        */
	nTemp=lstrlen(rgpsz[nx]);

        /* Get the pixel width of the key text so we can center it.       */
	xSub=LOWORD(GetTextExtent(hDC, rgpsz[nx], nTemp));

        /* Draw the text, centered inside the key. For x,  tmw+xAdd is the*/
        /* width of the key, xSub is the width of the text.  Therefore,   */
        /* Start text at x + ((tmw+xAdd)/2) - (xSub/2).  Below is an      */
        /* equivalent formula.  The Y is basically calculated from the    */
        /* text height, and yHigh is sed to center the text vertically.   */

        TextOut(hDC,(2*x+tmw+xAdd-xSub)/2,
                    tmy*((2*y)+yHigh-8)/16,
		    rgpsz[nx], nTemp);

        m=(m+1) % nRow[nCalc];
        if (!m) n++;
        }
    SelectObject(hDC, hPenOld);

    /* All done, clean up.                                                */
    EndPaint(hgWnd, &ps);

    /* Brush was only created in a color environment.                     */
    if (bColor)
        DeleteObject(hPen);

    /* Restore the cursor.                                                */
    SetCursor(hCursor);
    ShowCursor(FALSE);
    return;
    }
```

## Description

Paint the body of the calculator. */

### Parameters

This function declares no parameters.

### Returns

No value is returned (the declaration has no non-void return type).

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
- Global(s) declared for this file referenced by name in the body: `hgWnd`, `keys`, `rgpsz`, `nCalc`, `bColor`, `color`, `hBrushBk`.
- Calls detected in the body (see Calls section): `lstrlen`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L244) | 244 | call | confirmed |
| CalcWndProc | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L49) | 49 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 244
void   NEAR ColorInit (DWORD);  /* Config option */
double NEAR DoOperation (short, double);
void   NEAR DrawTheStupidThing(void);
void   NEAR FlipThePuppy(WORD);
short  NEAR GetKey(WORD, WORD);
```

```c
// File: WIN31/APPS/CALC/SCIPROC.C, line 49
        case WM_PAINT:
            /* Draw the keys and indicator boxes.                         */
            DrawTheStupidThing();

				/* if an error is pending, then redisplay the error message */
```

## Calls

- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`

## Related

- [FlipThePuppy](/functions/calc/flipthepuppy) (`WIN31/APPS/CALC/SCIDRAW.C:30`)
