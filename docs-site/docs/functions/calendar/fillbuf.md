---
title: "FillBuf function reference · WIN31-docs"
description: "***/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 285 to 294 in the calendar module of WIN31-docs. Signature BYTE * PASCAL FillBuf (pb, cb, b) BYTE *pb; int cb"
keywords: ["FillBuf", "FillBuf", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fillbuf"
sidebar_label: "FillBuf"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FillBuf function reference \u00b7 WIN31-docs", "name": "FillBuf", "description": "***/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 285 to 294 in the calendar module of WIN31-docs. Signature BYTE * PASCAL FillBuf (pb, cb, b) BYTE *pb; int cb", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fillbuf", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FillBuf", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fillbuf"}]}, {"@type": "SoftwareSourceCode", "name": "FillBuf", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L285-L294"}]}`}</script>
</Head>

# `FillBuf`

***/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L285-L294) |
| Line range | 285–294 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `36daae10977d5af2…` |
| Symbol ID | `FillBuf-c010bda2` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L181), lines 181–181

## Signature

```c
BYTE * PASCAL FillBuf (pb, cb, b) BYTE *pb; int cb; BYTE b;
```

## Full definition

```c
BYTE * PASCAL FillBuf (pb, cb, b)
     BYTE *pb;
     int  cb;
     BYTE b;
     {
     while (cb--)
          *pb++ = b;

     return (pb);
     }
```

## Description

***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `pb` | Declared as `pb`. See the source comment above. |
| `cb` | Declared as `cb`. See the source comment above. |
| `b` | Declared as `b`. See the source comment above. |

### Returns

Returns a value of the declared type `BYTE * PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `cb`, `b`, `b`, `pb`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L682) | 682 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L183) | 183 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L412) | 412 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L420) | 420 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L422) | 422 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L447) | 447 | call | confirmed |
| PrintHeading | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L574) | 574 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L181) | 181 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 682
             Unused bytes are set to 0 and are reserved for future use.
          */
          FillBuf (bkBuf, CBBK, 0);
          pb = BltByte ((BYTE *)vrgbMagic,       (BYTE *)bkBuf, CBMAGIC);
          pb = BltByte ((BYTE *)&vcddUsed,       (BYTE *)pb, CBCDD);
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 183
           */

          FillBuf ((BYTE *)&WndClass, sizeof (WNDCLASS), 0);

	  if (!(WndClass.hIcon = LoadIcon (hInstance, MAKEINTRESOURCE(1))))
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 412
		  goto error0;

	       FillBuf (vpchPrintBuf, CCHPRINTBUF, ' ');
	       if (pqr -> fAlarm)
		    *(vpchPrintBuf+viLeftMarginLen) = '*';
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 420
	       /* Print am/pm strings only for first line printed and noon */
	       if (!(fFirstLine || ((fFirstPM && pqr->tm >= TMNOON))))
		   FillBuf (vpchPrintBuf+viLeftMarginLen+5+2, cchTime-5, ' ');

	       FillBuf (vpchPrintBuf, viLeftMarginLen, ' '); /* pad margin space
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 422
		   FillBuf (vpchPrintBuf+viLeftMarginLen+5+2, cchTime-5, ' ');

	       FillBuf (vpchPrintBuf, viLeftMarginLen, ' '); /* pad margin space
							      with blanks */
	       pchTemp = vpchPrintBuf + viLeftMarginLen + cchTime+2;
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 447
                   /* Note that 11 = strlen[* + Time + AM/PM + Space] */

                   FillBuf (vpchPrintBuf, viLeftMarginLen+11-nx, ' ');
                   vpchPrintBuf[viLeftMarginLen+11-nx]=0;
                   lstrcat(vpchPrintBuf, szTemp);
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 574
	  GetD3FromDt (dt, &d3);

	  FillBuf (vpchPrintBuf, viLeftMarginLen, ' '); /* pad margin space
							   with blanks */
	  GetDateDisp (&d3, vpchPrintBuf + viLeftMarginLen);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 181
VOID PASCAL far DispDate (HDC, D3 *);
VOID PASCAL     GetDateDisp (D3 *, char *);
BYTE * PASCAL   FillBuf (BYTE *, int, BYTE);
char * PASCAL   WordToASCII (WORD, char *, BOOL);
VOID PASCAL     GetDashDateSel (char *);
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CalPaint](/functions/calendar/calpaint) (`WIN31/APPS/CALENDAR/CAL2.C:31`)
- [DrawArrow](/functions/calendar/drawarrow) (`WIN31/APPS/CALENDAR/CAL2.C:105`)
- [DrawArrowBorder](/functions/calendar/drawarrowborder) (`WIN31/APPS/CALENDAR/CAL2.C:119`)
- [DispTime](/functions/calendar/disptime) (`WIN31/APPS/CALENDAR/CAL2.C:132`)
- [GetTimeSz](/functions/calendar/gettimesz) (`WIN31/APPS/CALENDAR/CAL2.C:153`)
- [ByteTo2Digs](/functions/calendar/byteto2digs) (`WIN31/APPS/CALENDAR/CAL2.C:202`)
- [CopySz](/functions/calendar/copysz) (`WIN31/APPS/CALENDAR/CAL2.C:217`)
- [DispDate](/functions/calendar/dispdate) (`WIN31/APPS/CALENDAR/CAL2.C:228`)
- [GetDateDisp](/functions/calendar/getdatedisp) (`WIN31/APPS/CALENDAR/CAL2.C:266`)
- [WordToASCII](/functions/calendar/wordtoascii) (`WIN31/APPS/CALENDAR/CAL2.C:302`)
- [GetDashDateSel](/functions/calendar/getdashdatesel) (`WIN31/APPS/CALENDAR/CAL2.C:340`)
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) (`WIN31/APPS/CALENDAR/CAL2.C:374`)
- [SkipSpace](/functions/calendar/skipspace) (`WIN31/APPS/CALENDAR/CAL2.C:396`)
- [FGetWord](/functions/calendar/fgetword) (`WIN31/APPS/CALENDAR/CAL2.C:409`)
- [ChUpperCase](/functions/calendar/chuppercase) (`WIN31/APPS/CALENDAR/CAL2.C:441`)
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
