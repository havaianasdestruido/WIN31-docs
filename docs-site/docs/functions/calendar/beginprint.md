---
title: "BeginPrint function reference · WIN31-docs"
description: "BeginPrint - code taken from Cardfile - inprint.c - modified as necessary. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 902 to 943 in the calendar module of"
keywords: ["BeginPrint", "BeginPrint", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/beginprint"
sidebar_label: "BeginPrint"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "BeginPrint function reference \u00b7 WIN31-docs", "name": "BeginPrint", "description": "BeginPrint - code taken from Cardfile - inprint.c - modified as necessary. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 902 to 943 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/beginprint", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "BeginPrint", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/beginprint"}]}, {"@type": "SoftwareSourceCode", "name": "BeginPrint", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L902-L943"}]}`}</script>
</Head>

# `BeginPrint`

BeginPrint - code taken from Cardfile - inprint.c - modified as necessary.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L902-L943) |
| Line range | 902–943 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `ff2828ad9e77c5dd…` |
| Symbol ID | `BeginPrint-7240f710` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L394), lines 394–394

## Signature

```c
int PASCAL BeginPrint ()
```

## Full definition

```c
int PASCAL BeginPrint ()

     {

     char rgchFileAndPort [40];
     char rgchWindowText [CCHSZWINDOWTEXTMAX];
     char *pchFile;
     char *pchPort;
     register char *pch;
     int	iErr;

     /* If can't create print DC, return FALSE to indicate can't print. */
     if (((int)(vhDCPrint = GetPrinterDC())) < 0)
	  return (SP_ERROR);

     /* Show the hour glass cursor. */
     HourGlassOn ();

     vfAbortPrint = FALSE;
     Escape (vhDCPrint, SETABORTPROC, 0,
      (LPSTR)(LONG)MakeProcInstance (FnProcAbortPrint,vhInstance), (LPSTR)0);
     GetWindowText (vhwnd0, (LPSTR)rgchWindowText, CCHSZWINDOWTEXTMAX);

    /* Gotta disable the window before doing the start doc so that the user
     * can't quickly do multiple prints. 
     */
     EnableWindow (vhwnd0, FALSE);

     if ((iErr = Escape(vhDCPrint, STARTDOC, lstrlen((LPSTR)rgchWindowText),
			(LPSTR)rgchWindowText, (LPSTR)0)) < 0) {
     	     EnableWindow (vhwnd0, TRUE);
	     DeleteDC(vhDCPrint);
	     HourGlassOff();
	     return iErr;
     }

     vhwndAbortPrint = CreateDialog (vhInstance, (LPSTR)IDD_ABORTPRINT,
      vhwnd0, MakeProcInstance (FnDlgAbortPrint, vhInstance));

     return (0);

     }
```

## Description

BeginPrint - code taken from Cardfile - inprint.c - modified as necessary. Returns 0 if successful, SP_errorcode (which is \< 0 for error.

### Parameters

This function declares no parameters.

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
- Global(s) declared for this file referenced by name in the body: `vhDCPrint`, `vfAbortPrint`, `vhwndAbortPrint`, `PASCAL`, `iErr`.
- Calls detected in the body (see Calls section): `getprinterdc`, `hourglasson`, `lstrlen`, `hourglassoff`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L167) | 167 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L394) | 394 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 167


     if ((iErr = BeginPrint ()) < 0)
	  {
	  /* Unable to get print DC - display error and give up. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 394
BOOL PASCAL     NewPage (VOID);
BOOL PASCAL     PrintHeaderFooter(BOOL);
int  PASCAL     BeginPrint (VOID);
VOID PASCAL     EndPrint (VOID);
int  FAR PASCAL FnProcAbortPrint (HDC, int);
```

## Calls

- [GetPrinterDC](/functions/calendar/getprinterdc) — `int PASCAL far GetPrinterDC()`
- [HourGlassOff](/functions/calendar/hourglassoff) — `VOID PASCAL HourGlassOff ()`
- [HourGlassOn](/functions/calendar/hourglasson) — `VOID PASCAL HourGlassOn ()`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`

## Related

- [FnPrint](/functions/calendar/fnprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:98`)
- [Print](/functions/calendar/print) (`WIN31/APPS/CALENDAR/CALPRINT.C:144`)
- [atopix](/functions/calendar/atopix) (`WIN31/APPS/CALENDAR/CALPRINT.C:336`)
- [PrintDate](/functions/calendar/printdate) (`WIN31/APPS/CALENDAR/CALPRINT.C:370`)
- [PrintHeading](/functions/calendar/printheading) (`WIN31/APPS/CALENDAR/CALPRINT.C:557`)
- [PrintBlankLn](/functions/calendar/printblankln) (`WIN31/APPS/CALENDAR/CALPRINT.C:592`)
- [PrintLine](/functions/calendar/printline) (`WIN31/APPS/CALENDAR/CALPRINT.C:608`)
- [PrintHeaderFooter](/functions/calendar/printheaderfooter) (`WIN31/APPS/CALENDAR/CALPRINT.C:650`)
- [TranslateString](/functions/calendar/translatestring) (`WIN31/APPS/CALENDAR/CALPRINT.C:707`)
- [NewPage](/functions/calendar/newpage) (`WIN31/APPS/CALENDAR/CALPRINT.C:882`)
- [EndPrint](/functions/calendar/endprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:950`)
- [FnProcAbortPrint](/functions/calendar/fnprocabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:977`)
- [FnDlgAbortPrint](/functions/calendar/fndlgabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:1001`)
- [DestroyAbortWnd](/functions/calendar/destroyabortwnd) (`WIN31/APPS/CALENDAR/CALPRINT.C:1037`)
- [CalPrintAlert](/functions/calendar/calprintalert) (`WIN31/APPS/CALENDAR/CALPRINT.C:1045`)
- [GetPrinterDC](/functions/calendar/getprinterdc) (`WIN31/APPS/CALENDAR/CALPRINT.C:1077`)
- [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) (`WIN31/APPS/CALENDAR/CALPRINT.C:1142`)
