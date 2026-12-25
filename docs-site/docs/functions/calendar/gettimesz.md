---
title: "GetTimeSz function reference · WIN31-docs"
description: "GetTimeSz - convert the time into a zero terminated ASCII string. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 153 to 196 in the calendar module of WIN31-docs."
keywords: ["GetTimeSz", "GetTimeSz", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/gettimesz"
sidebar_label: "GetTimeSz"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "GetTimeSz function reference \u00b7 WIN31-docs", "name": "GetTimeSz", "description": "GetTimeSz - convert the time into a zero terminated ASCII string. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 153 to 196 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/gettimesz", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "GetTimeSz", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/gettimesz"}]}, {"@type": "SoftwareSourceCode", "name": "GetTimeSz", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L153-L196"}]}`}</script>
</Head>

# `GetTimeSz`

GetTimeSz - convert the time into a zero terminated ASCII string.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L153-L196) |
| Line range | 153–196 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `94e90b3fef2c2740…` |
| Symbol ID | `GetTimeSz-c48b4e93` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L176), lines 176–176

## Signature

```c
int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */
```

## Full definition

```c
int PASCAL GetTimeSz (tm, sz)
     TM   tm;            /* The time to convert. */
     char *sz;           /* pointer to the buffer to receive the string -
                            the caller should allocate CCHTIMESZ chars. */
     {
#ifndef NOCOMMON
    DOSTIME dt;

    dt.minutes = tm % 60;
    dt.hour = tm / 60;
    return(GetTimeString(&dt, sz, GTS_LEADINGZEROS | GTS_LEADINGSPACE));
#else
     WORD wHour;

     /* Put in the boiler plate. */
     CopySz (sz + 2, ":    ");

     wHour = tm / 60;

     if (!vfHour24)
          {
          CopySz (sz + 5, "am");
          if (wHour > 11)
               {
               /* Change to pm, and adjust down the hour. */
               *(sz + 5) = 'p';
               wHour -= 12;
               }
          /* Convert the 0 hour (midnight) to 12 (am is already selected). */
          if (wHour == 0)
               wHour = 12;
          }

     /* Convert the hours to ASCII. */
     ByteTo2Digs ((BYTE)wHour, sz);

     /* Change leading 0 to space if in 12 hour mode. */
     if (!vfHour24 && *sz == '0')
          *sz = ' ';

     /* Convert the minutes to ASCII. */
     ByteTo2Digs ((BYTE)(tm % 60), sz + 3);
#endif
     }
```

## Description

GetTimeSz - convert the time into a zero terminated ASCII string. ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `tm` | Declared as `tm`. See the source comment above. |
| `sz` | Declared as `sz`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `tm`, `sz`, `sz`, `sz`, `sz`, `sz`, `dt`, `sz`.
- Calls detected in the body (see Calls section): `copysz`, `byteto2digs`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWinIniChange | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L847) | 847 | call | confirmed |
| DispTime | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L142) | 142 | call | confirmed |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L435) | 435 | call | confirmed |
| FnSpecialTime | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L384) | 384 | call | confirmed |
| FnDaySettings | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L541) | 541 | call | confirmed |
| DateTimeAlert | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L933) | 933 | call | confirmed |
| DayPaint | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L178) | 178 | call | confirmed |
| ScrollDownDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L485) | 485 | call | confirmed |
| ScrollUpDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L617) | 617 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L358) | 358 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L416) | 416 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L176) | 176 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 847
    if(hDispDC = GetDC(NULL))
      {
	GetTimeSz ( SAMPLETIME, sz);
	iSuffixWid = LOWORD(GetTextExtent(hDispDC,&sz[6],lstrlen((LPSTR)&sz[6])));
	cchTimeMaxDBCS =iSuffixWid / LOWORD(GetTextExtent(hDispDC,vszBlank,1));
```

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 142

     /* Convert the time into an ASCII string. */
     GetTimeSz (vftCur.tm, sz);
     lstrcat((LPSTR)sz, (LPSTR)"  ");

```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 435
                         if (hwnd != (HWND)NULL)
                              {
                              cch = GetTimeSz(pqr -> tm, rgchAlarm);
                              rgchAlarm[cch] = ' ';
                              CopySz(&rgchAlarm[cch + 1], pqr -> qd);
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 384
	       if ((tm = vtld [vlnCur].tm) % vcMinInterval != 0)
		    {
		    GetTimeSz (tm, szTime);
		    SetDlgItemText (hwnd, IDCN_EDIT, (LPSTR)szTime);
		    }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 541
	       CheckRadioButton (hwnd, IDCN_HOUR12, IDCN_HOUR24,
		idcnHourFormat = IDCN_HOUR12 + vfHour24);
	       GetTimeSz (vtmStart, szTime);
	       SetDlgItemText (hwnd, IDCN_STARTINGTIME, (LPSTR)szTime);

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 933
		}
	    else
		GetTimeSz(vftCur.tm, pch2);
	    break;
        }
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 178
	       DrawAlarmBell (hDC, ycoText);

	  cch = GetTimeSz (tm = vtld [ln].tm, sz);

	  /* Display am or pm only for the first appointment in the window
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 485
	       {
	       hDC = CalGetDC (vhwnd2B);
	       cch = GetTimeSz (tmFirstOld, sz);
               iwidthtm = LOWORD (GetTextExtent (hDC, sz, 5)); /* width of time string
							       + the blank following it */
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 617
               TextOut(hDC, vxcoAmPm, vycoQdFirst, sz , lstrlen(sz));
#else
	       cch = GetTimeSz (vtld[0].tm, sz);
               TextOut (hDC, vxcoApptTime, vycoQdFirst, (LPSTR)sz, cch);
#endif
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 358
     /* Calculate some coordinates within wnd2B for day mode. */
     hDC=GetDC(NULL);
     GetTimeSz ( SAMPLETIME, psz);
     BlankWidth = LOWORD(GetTextExtent (hDC, vszBlank, 1));

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 416
		    *(vpchPrintBuf+viLeftMarginLen) = '*';

	       cchTime = GetTimeSz (pqr -> tm, vpchPrintBuf + viLeftMarginLen + 2);

	       /* Print am/pm strings only for first line printed and noon */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 176
VOID PASCAL     DrawArrowBorder (int);
VOID PASCAL far DispTime (HDC);
int  PASCAL     GetTimeSz (TM, char *);
VOID PASCAL     ByteTo2Digs (BYTE, char *);
char * PASCAL   CopySz (char *, char *);
```

## Calls

- [ByteTo2Digs](/functions/calendar/byteto2digs) — `VOID PASCAL ByteTo2Digs (b, pch) BYTE b; /* The byte to convert from binary to ASCII. */ char *pch; /* Pointer to output buffer (must be at least 2 chars long. */`
- [CopySz](/functions/calendar/copysz) — `char * PASCAL CopySz (szDst, szSrc) char *szDst; char *szSrc;`

## Related

- [CalPaint](/functions/calendar/calpaint) (`WIN31/APPS/CALENDAR/CAL2.C:31`)
- [DrawArrow](/functions/calendar/drawarrow) (`WIN31/APPS/CALENDAR/CAL2.C:105`)
- [DrawArrowBorder](/functions/calendar/drawarrowborder) (`WIN31/APPS/CALENDAR/CAL2.C:119`)
- [DispTime](/functions/calendar/disptime) (`WIN31/APPS/CALENDAR/CAL2.C:132`)
- [ByteTo2Digs](/functions/calendar/byteto2digs) (`WIN31/APPS/CALENDAR/CAL2.C:202`)
- [CopySz](/functions/calendar/copysz) (`WIN31/APPS/CALENDAR/CAL2.C:217`)
- [DispDate](/functions/calendar/dispdate) (`WIN31/APPS/CALENDAR/CAL2.C:228`)
- [GetDateDisp](/functions/calendar/getdatedisp) (`WIN31/APPS/CALENDAR/CAL2.C:266`)
- [FillBuf](/functions/calendar/fillbuf) (`WIN31/APPS/CALENDAR/CAL2.C:285`)
- [WordToASCII](/functions/calendar/wordtoascii) (`WIN31/APPS/CALENDAR/CAL2.C:302`)
- [GetDashDateSel](/functions/calendar/getdashdatesel) (`WIN31/APPS/CALENDAR/CAL2.C:340`)
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) (`WIN31/APPS/CALENDAR/CAL2.C:374`)
- [SkipSpace](/functions/calendar/skipspace) (`WIN31/APPS/CALENDAR/CAL2.C:396`)
- [FGetWord](/functions/calendar/fgetword) (`WIN31/APPS/CALENDAR/CAL2.C:409`)
- [ChUpperCase](/functions/calendar/chuppercase) (`WIN31/APPS/CALENDAR/CAL2.C:441`)
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
