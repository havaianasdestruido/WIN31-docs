---
title: "FGetWord function reference · WIN31-docs"
description: "FGetWord - convert ASCII digits into a word in the range 0 to 65535 inclusive. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 409 to 432 in the calendar module of"
keywords: ["FGetWord", "FGetWord", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fgetword"
sidebar_label: "FGetWord"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FGetWord function reference \u00b7 WIN31-docs", "name": "FGetWord", "description": "FGetWord - convert ASCII digits into a word in the range 0 to 65535 inclusive. Defined in WIN31/APPS/CALENDAR/CAL2.C lines 409 to 432 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fgetword", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FGetWord", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fgetword"}]}, {"@type": "SoftwareSourceCode", "name": "FGetWord", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L409-L432"}]}`}</script>
</Head>

# `FGetWord`

FGetWord - convert ASCII digits into a word in the range 0 to 65535 inclusive.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L409-L432) |
| Line range | 409–432 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #ifdef NOCOMMON |
| Source hash (SHA-256) | `dec14bfba781fee5…` |
| Symbol ID | `FGetWord-4cf01cda` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L186), lines 186–186

## Signature

```c
BOOL PASCAL FGetWord (ppch, pw) char **ppch; WORD *pw;
```

## Full definition

```c
BOOL PASCAL FGetWord (ppch, pw)
     char **ppch;
     WORD *pw;
     {
     LONG l;
     char ch;

     l = 0;

     /* Must see at least one digit. */
     if (!isdigit (**ppch))
          return (FALSE);

     while (isdigit (ch = **ppch))
          {
          l = l * 10 + (ch - '0');
          (*ppch)++;
          if (l > 65535)
               return (FALSE);
          }

     *pw = (WORD)l;
     return (TRUE);
     }
```

## Description

FGetWord - convert ASCII digits into a word in the range 0 to 65535 inclusive. ***/

### Parameters

| Parameter | Notes |
| --- | --- |
| `ppch` | Declared as `ppch`. See the source comment above. |
| `pw` | Declared as `pw`. See the source comment above. |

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
- Build conditions enclosing this definition: #ifdef NOCOMMON.
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `ppch`, `pw`, `ch`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L186) | 186 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 186
BOOL PASCAL     FGetTmFromTimeSz (char *, TM *);
VOID PASCAL     SkipSpace (char **);
BOOL PASCAL     FGetWord (char **, WORD *);
char PASCAL     ChUpperCase (char);
BOOL PASCAL     FDigit (char);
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
- [WordToASCII](/functions/calendar/wordtoascii) (`WIN31/APPS/CALENDAR/CAL2.C:302`)
- [GetDashDateSel](/functions/calendar/getdashdatesel) (`WIN31/APPS/CALENDAR/CAL2.C:340`)
- [FGetTmFromTimeSz](/functions/calendar/fgettmfromtimesz) (`WIN31/APPS/CALENDAR/CAL2.C:374`)
- [SkipSpace](/functions/calendar/skipspace) (`WIN31/APPS/CALENDAR/CAL2.C:396`)
- [ChUpperCase](/functions/calendar/chuppercase) (`WIN31/APPS/CALENDAR/CAL2.C:441`)
- [FD3FromDateSz](/functions/calendar/fd3fromdatesz) (`WIN31/APPS/CALENDAR/CAL2.C:457`)
- [GetD3FromDt](/functions/calendar/getd3fromdt) (`WIN31/APPS/CALENDAR/CAL2.C:480`)
- [SetEcText](/functions/calendar/setectext) (`WIN31/APPS/CALENDAR/CAL2.C:522`)
