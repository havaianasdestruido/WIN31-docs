---
title: "NewPage function reference · WIN31-docs"
description: "NewPage */ Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 882 to 894 in the calendar module of WIN31-docs. Signature BOOL PASCAL NewPage ()."
keywords: ["NewPage", "NewPage", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/newpage"
sidebar_label: "NewPage"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "NewPage function reference \u00b7 WIN31-docs", "name": "NewPage", "description": "NewPage */ Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 882 to 894 in the calendar module of WIN31-docs. Signature BOOL PASCAL NewPage ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/newpage", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "NewPage", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/newpage"}]}, {"@type": "SoftwareSourceCode", "name": "NewPage", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L882-L894"}]}`}</script>
</Head>

# `NewPage`

NewPage */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L882-L894) |
| Line range | 882–894 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2c95202e0970da46…` |
| Symbol ID | `NewPage-d45fe239` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L392), lines 392–392

## Signature

```c
BOOL PASCAL NewPage ()
```

## Full definition

```c
BOOL PASCAL NewPage ()

     {
     int    iErr;

     if ((iErr = Escape(vhDCPrint, NEWFRAME, 0, (LPSTR)NULL, (LPSTR)0)) < 0) {
	 EndPrint();
	 CalPrintAlert(iErr);
	 return FALSE;
     }
     vclnPrinted = 0;
     return TRUE;
     }
```

## Description

NewPage */

### Parameters

This function declares no parameters.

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
- Global(s) declared for this file referenced by name in the body: `vhDCPrint`, `vclnPrinted`, `PASCAL`, `iErr`.
- Calls detected in the body (see Calls section): `endprint`, `calprintalert`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L303) | 303 | call | confirmed |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L321) | 321 | call | confirmed |
| PrintLine | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L617) | 617 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L392) | 392 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 303

		    PrintHeaderFooter( FALSE );
		    if (!NewPage ())
			return;
		    viCurrentPage++;
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 321
	PrintHeaderFooter(FALSE);

     if (NewPage ())
	 EndPrint ();

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 617
                {
		PrintHeaderFooter(FALSE);
		if (!NewPage ())
		    return FALSE;
		viCurrentPage++;
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 392
BOOL PASCAL     PrintBlankLn (int);
BOOL PASCAL     PrintLine (VOID);
BOOL PASCAL     NewPage (VOID);
BOOL PASCAL     PrintHeaderFooter(BOOL);
int  PASCAL     BeginPrint (VOID);
```

## Calls

- [CalPrintAlert](/functions/calendar/calprintalert) — `VOID PASCAL CalPrintAlert(iErr) int iErr;`
- [EndPrint](/functions/calendar/endprint) — `VOID PASCAL EndPrint ()`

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
- [BeginPrint](/functions/calendar/beginprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:902`)
- [EndPrint](/functions/calendar/endprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:950`)
- [FnProcAbortPrint](/functions/calendar/fnprocabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:977`)
- [FnDlgAbortPrint](/functions/calendar/fndlgabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:1001`)
- [DestroyAbortWnd](/functions/calendar/destroyabortwnd) (`WIN31/APPS/CALENDAR/CALPRINT.C:1037`)
- [CalPrintAlert](/functions/calendar/calprintalert) (`WIN31/APPS/CALENDAR/CALPRINT.C:1045`)
- [GetPrinterDC](/functions/calendar/getprinterdc) (`WIN31/APPS/CALENDAR/CALPRINT.C:1077`)
- [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) (`WIN31/APPS/CALENDAR/CALPRINT.C:1142`)
