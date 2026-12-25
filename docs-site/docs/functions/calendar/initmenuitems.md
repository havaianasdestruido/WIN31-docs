---
title: "InitMenuItems function reference · WIN31-docs"
description: "InitMenuItems */ Defined in WIN31/APPS/CALENDAR/CAL.C lines 687 to 769 in the calendar module of WIN31-docs. Signature VOID PASCAL InitMenuItems ()."
keywords: ["InitMenuItems", "InitMenuItems", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/initmenuitems"
sidebar_label: "InitMenuItems"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "InitMenuItems function reference \u00b7 WIN31-docs", "name": "InitMenuItems", "description": "InitMenuItems */ Defined in WIN31/APPS/CALENDAR/CAL.C lines 687 to 769 in the calendar module of WIN31-docs. Signature VOID PASCAL InitMenuItems ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/initmenuitems", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "InitMenuItems", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/initmenuitems"}]}, {"@type": "SoftwareSourceCode", "name": "InitMenuItems", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L687-L769"}]}`}</script>
</Head>

# `InitMenuItems`

InitMenuItems */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L687-L769) |
| Line range | 687–769 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `5f484f90cadb8634…` |
| Symbol ID | `InitMenuItems-61e8e8a5` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L167), lines 167–167

## Signature

```c
VOID PASCAL InitMenuItems ()
```

## Full definition

```c
VOID PASCAL InitMenuItems ()
     {
     register WORD mf1;
     register WORD mf2;
     HMENU         hMenu;
     LONG          lSel;
     unsigned      wFmt;

     /* Get a handle to the menu. */
     hMenu = GetMenu (vhwnd0);

     /* Cut and Copy - enable iff edit control has focus and
	some text is selected.
	Paste - enable iff edit control has focus and the clipboard
	is not empty.
     */
     mf1 = mf2 = MF_GRAYED;
     if (vhwndFocus != vhwnd2B)
	  {
	  /* Focus is not on monthly calendar so it must be on either
	     the appointment edit control or the notes edit control.
	  */

	  /* Enable Cut and Copy if the selection isn't null. */
	  lSel = SendMessage (vhwndFocus, EM_GETSEL, 0, 0L);
	  if (LOWORD (lSel) != HIWORD (lSel))
	       mf1 = MF_ENABLED;

	  /* Enable Paste if the clipboard isn't empty. */
	  if (OpenClipboard (vhwnd0))
	       {
		wFmt = 0;
		/* If clipboard has any text data, enable paste item.  otherwise
		   leave it grayed. */
		while (wFmt = EnumClipboardFormats(wFmt))
		    {
		    if (wFmt == CF_TEXT)
			{
			mf2 = MF_ENABLED;
			break;
			}
		    }
	       CloseClipboard ();
	       }
	  }
     EnableMenuItem (hMenu, IDCM_CUT, mf1);
     EnableMenuItem (hMenu, IDCM_COPY, mf1);
     EnableMenuItem (hMenu, IDCM_PASTE, mf2);

     /* Check day if in day mode, check month if in month mode.
	Uncheck the other.
     */
     mf1 = MF_CHECKED;
     mf2 = MF_UNCHECKED;
     if (!vfDayMode)
	  {
	  mf1 = MF_UNCHECKED;
	  mf2 = MF_CHECKED;
	  }
     CheckMenuItem (hMenu, IDCM_DAY, mf1);
     CheckMenuItem (hMenu, IDCM_MONTH, mf2);

     /* Alarm Set - enable iff focus is on an appointment.
	If enabled, check iff appointment has alarm set.
     */
     mf1 = MF_GRAYED;
     mf2 = MF_UNCHECKED;
     if (vhwndFocus == vhwnd3)
	  {
	  mf1 = MF_ENABLED;
	  if (FAlarm (vlnCur))
	       mf2 = MF_CHECKED;
	  }
     EnableMenuItem (hMenu, IDCM_SET, mf1);
     CheckMenuItem (hMenu, IDCM_SET, mf2);

     /* Options special time - enable if in day mode. */
     mf1 = MF_GRAYED;
     if (vfDayMode)
	  mf1 = MF_ENABLED;
     EnableMenuItem (hMenu, IDCM_SPECIALTIME, mf1);

     }
```

## Description

InitMenuItems */

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `VOID PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`.
- Calls detected in the body (see Calls section): `falarm`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L605) | 605 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L167) | 167 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 605
		  menu items.
	       */
	       InitMenuItems ();
	       break;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 167
int  PASCAL     YcoWnd1 (VOID);
VOID PASCAL     far CalSetFocus (HWND);
VOID PASCAL     InitMenuItems (VOID);
VOID PASCAL     CalWinIniChange(VOID);

```

## Calls

- [FAlarm](/functions/calendar/falarm) — `BOOL PASCAL FAlarm (ln) int ln;`

## Related

- [FCalSize](/functions/calendar/fcalsize) (`WIN31/APPS/CALENDAR/CAL.C:24`)
- [FileDragOpen](/functions/calendar/filedragopen) (`WIN31/APPS/CALENDAR/CAL.C:147`)
- [doDrop](/functions/calendar/dodrop) (`WIN31/APPS/CALENDAR/CAL.C:163`)
- [CalWndProc](/functions/calendar/calwndproc) (`WIN31/APPS/CALENDAR/CAL.C:183`)
- [XcoWnd1](/functions/calendar/xcownd1) (`WIN31/APPS/CALENDAR/CAL.C:628`)
- [YcoWnd1](/functions/calendar/ycownd1) (`WIN31/APPS/CALENDAR/CAL.C:652`)
- [CalSetFocus](/functions/calendar/calsetfocus) (`WIN31/APPS/CALENDAR/CAL.C:677`)
- [CalWinIniChange](/functions/calendar/calwininichange) (`WIN31/APPS/CALENDAR/CAL.C:771`)
