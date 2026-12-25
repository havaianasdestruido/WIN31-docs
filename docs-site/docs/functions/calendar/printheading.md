---
title: "PrintHeading function reference · WIN31-docs"
description: "PrintHeading - print the heading if it hasn't been printed yet. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 557 to 585 in the calendar module of WIN31-docs."
keywords: ["PrintHeading", "PrintHeading", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/printheading"
sidebar_label: "PrintHeading"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PrintHeading function reference \u00b7 WIN31-docs", "name": "PrintHeading", "description": "PrintHeading - print the heading if it hasn't been printed yet. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 557 to 585 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/printheading", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PrintHeading", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/printheading"}]}, {"@type": "SoftwareSourceCode", "name": "PrintHeading", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L557-L585"}]}`}</script>
</Head>

# `PrintHeading`

PrintHeading - print the heading if it hasn't been printed yet.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L557-L585) |
| Line range | 557–585 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `88091fe77d7afe40…` |
| Symbol ID | `PrintHeading-5f208f45` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L389), lines 389–389

## Signature

```c
BOOL PASCAL PrintHeading (dt) DT dt;
```

## Full definition

```c
BOOL PASCAL PrintHeading (dt)
     DT   dt;
     {
     D3   d3;
     if (vclnDate == 0)
	  {
	  /* The heading has not yet been printed - print it out
	     now since we now know that the date is not empty.
	  */

	  /* First put out the lines between dates if this date is
	     not being printed at the top of a page.
	  */
	  vclnPrinted++;
	  /* Convert the date into an ASCII string. */
	  GetD3FromDt (dt, &d3);

	  FillBuf (vpchPrintBuf, viLeftMarginLen, ' '); /* pad margin space
							   with blanks */
	  GetDateDisp (&d3, vpchPrintBuf + viLeftMarginLen);

	  if (!PrintLine ())
		return FALSE;
	  if (!PrintBlankLn (CLNAFTERHEADING))
		return FALSE;
	  }

     return TRUE;
     }
```

## Description

PrintHeading - print the heading if it hasn't been printed yet. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `dt` | Declared as `dt`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `vclnPrinted`, `vclnDate`, `vpchPrintBuf`, `PASCAL`, `dt`, `dt`.
- Calls detected in the body (see Calls section): `getd3fromdt`, `fillbuf`, `getdatedisp`, `printline`, `printblankln`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L409) | 409 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L469) | 469 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L389) | 389 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 409
	  if (pqr -> fAlarm || pqr -> cb != CBQRHEAD)
	       {
	       if (!PrintHeading (dt))
		  goto error0;

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 469
              }
          else
              if (!PrintHeading (dt))
                 goto error0;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 389
VOID FAR PASCAL Print (VOID);
BOOL PASCAL     PrintDate (int, DT, BOOL);
BOOL PASCAL     PrintHeading (DT);
BOOL PASCAL     PrintBlankLn (int);
BOOL PASCAL     PrintLine (VOID);
```

## Calls

- [FillBuf](/functions/calendar/fillbuf) — `BYTE * PASCAL FillBuf (pb, cb, b) BYTE *pb; int cb; BYTE b;`
- [GetD3FromDt](/functions/calendar/getd3fromdt) — `VOID PASCAL GetD3FromDt (dt, pd3) DT dt; D3 *pd3;`
- [GetDateDisp](/functions/calendar/getdatedisp) — `VOID PASCAL GetDateDisp (pd3, sz) D3 *pd3; char *sz;`
- [PrintBlankLn](/functions/calendar/printblankln) — `int PASCAL PrintBlankLn (cln) int cln;`
- [PrintLine](/functions/calendar/printline) — `BOOL PASCAL PrintLine ()`

## Related

- [FnPrint](/functions/calendar/fnprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:98`)
- [Print](/functions/calendar/print) (`WIN31/APPS/CALENDAR/CALPRINT.C:144`)
- [atopix](/functions/calendar/atopix) (`WIN31/APPS/CALENDAR/CALPRINT.C:336`)
- [PrintDate](/functions/calendar/printdate) (`WIN31/APPS/CALENDAR/CALPRINT.C:370`)
- [PrintBlankLn](/functions/calendar/printblankln) (`WIN31/APPS/CALENDAR/CALPRINT.C:592`)
- [PrintLine](/functions/calendar/printline) (`WIN31/APPS/CALENDAR/CALPRINT.C:608`)
- [PrintHeaderFooter](/functions/calendar/printheaderfooter) (`WIN31/APPS/CALENDAR/CALPRINT.C:650`)
- [TranslateString](/functions/calendar/translatestring) (`WIN31/APPS/CALENDAR/CALPRINT.C:707`)
- [NewPage](/functions/calendar/newpage) (`WIN31/APPS/CALENDAR/CALPRINT.C:882`)
- [BeginPrint](/functions/calendar/beginprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:902`)
- [EndPrint](/functions/calendar/endprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:950`)
- [FnProcAbortPrint](/functions/calendar/fnprocabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:977`)
- [FnDlgAbortPrint](/functions/calendar/fndlgabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:1001`)
- [DestroyAbortWnd](/functions/calendar/destroyabortwnd) (`WIN31/APPS/CALENDAR/CALPRINT.C:1037`)
- [CalPrintAlert](/functions/calendar/calprintalert) (`WIN31/APPS/CALENDAR/CALPRINT.C:1045`)
- [GetPrinterDC](/functions/calendar/getprinterdc) (`WIN31/APPS/CALENDAR/CALPRINT.C:1077`)
- [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) (`WIN31/APPS/CALENDAR/CALPRINT.C:1142`)
