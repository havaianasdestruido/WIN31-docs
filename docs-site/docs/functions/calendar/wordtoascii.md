---
title: "WordToASCII function reference · WIN31-docs"
description: "***/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 302 to 329 in the calendar module of WIN31-docs. Signature char * PASCAL WordToASCII (w, pch, fLeadZero) WORD"
keywords: ["WordToASCII", "WordToASCII", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/wordtoascii"
sidebar_label: "WordToASCII"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "WordToASCII function reference \u00b7 WIN31-docs", "name": "WordToASCII", "description": "***/ Defined in WIN31/APPS/CALENDAR/CAL2.C lines 302 to 329 in the calendar module of WIN31-docs. Signature char * PASCAL WordToASCII (w, pch, fLeadZero) WORD", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/wordtoascii", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "WordToASCII", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/wordtoascii"}]}, {"@type": "SoftwareSourceCode", "name": "WordToASCII", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L302-L329"}]}`}</script>
</Head>

# `WordToASCII`

***/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L302-L329) |
| Line range | 302–329 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #ifndef NOCOMMON |
| Source hash (SHA-256) | `4e8fd0d071ab4122…` |
| Symbol ID | `WordToASCII-fcb0c8f2` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L182), lines 182–182

## Signature

```c
char * PASCAL WordToASCII (w, pch, fLeadZero) WORD w; /* Word to convert. */ char *pch; /* Pointer to output buffer. */ BOOL fLeadZero; /* TRUE for leading zeroes, FALSE to suppress leading zeroes. */
```

## Full definition

```c
char * PASCAL WordToASCII (w, pch, fLeadZero)
     WORD  w;                      /* Word to convert. */
     char *pch;                    /* Pointer to output buffer. */
     BOOL  fLeadZero;              /* TRUE for leading zeroes,
                                      FALSE to suppress leading zeroes.
                                    */
     {
     WORD wPlace;
     WORD wDig;

     for (wPlace = 10000; wPlace > 0; wPlace /= 10)
          {
          wDig = w / wPlace;
          w %= wPlace;
          if (wDig != 0 || fLeadZero || wPlace == 1)
               {
               *pch++ = wDig + '0';

               /* After the first digit gets put down, we're no longer
                  going to see leading zeros.  Prevent additional zeroes
                  from being suppressed by setting fLeadZero to TRUE.
               */
               fLeadZero = TRUE;
               }
          }

     return (pch);
     }
```

## Description

***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `w` | Declared as `w`. See the source comment above. |
| `pch` | Declared as `pch`. See the source comment above. |
| `fLeadZero` | Declared as `fLeadZero`. See the source comment above. |

### Returns

Returns a value of the declared type `char * PASCAL`.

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
- Build conditions enclosing this definition: #ifndef NOCOMMON.
- Global(s) declared for this file referenced by name in the body: `no`, `PASCAL`, `pch`, `fLeadZero`, `w`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| GetDashDateSel | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L351) | 351 | call | confirmed |
| GetDashDateSel | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L353) | 353 | call | confirmed |
| GetDashDateSel | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L355) | 355 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L182) | 182 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 351
    GetDateString(&dd, sz, GDS_SHORT);
#else
     sz = WordToASCII ((WORD)(vd3Sel.wMonth + 1), sz, FALSE);
     *sz++ = '-';
     sz = WordToASCII ((WORD)(vd3Sel.wDay + 1), sz, FALSE);
```

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 353
     sz = WordToASCII ((WORD)(vd3Sel.wMonth + 1), sz, FALSE);
     *sz++ = '-';
     sz = WordToASCII ((WORD)(vd3Sel.wDay + 1), sz, FALSE);
     *sz++ = '-';
     *(WordToASCII ((WORD)(vd3Sel.wYear + 1980), sz, FALSE)) = '\0';
```

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 355
     sz = WordToASCII ((WORD)(vd3Sel.wDay + 1), sz, FALSE);
     *sz++ = '-';
     *(WordToASCII ((WORD)(vd3Sel.wYear + 1980), sz, FALSE)) = '\0';
#endif
     }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 182
VOID PASCAL     GetDateDisp (D3 *, char *);
BYTE * PASCAL   FillBuf (BYTE *, int, BYTE);
char * PASCAL   WordToASCII (WORD, char *, BOOL);
VOID PASCAL     GetDashDateSel (char *);
BOOL PASCAL     FGetTmFromTimeSz (char *, TM *);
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
- [FillBuf](/functions/calendar/fillbuf) (`WIN31/APPS/CALENDAR/CAL2.C:285`)
- [GetDashDateSel](/functions/calendar/getdashdatesel) (`WIN31/APPS/CALENDAR/CAL2.C:340`)
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) (`WIN31/APPS/CALENDAR/CAL2.C:374`)
- [SkipSpace](/functions/calendar/skipspace) (`WIN31/APPS/CALENDAR/CAL2.C:396`)
- [FGetWord](/functions/calendar/fgetword) (`WIN31/APPS/CALENDAR/CAL2.C:409`)
- [ChUpperCase](/functions/calendar/chuppercase) (`WIN31/APPS/CALENDAR/CAL2.C:441`)
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
