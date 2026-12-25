---
title: "SpecialTimeFin function reference · WIN31-docs"
description: "SpecialTimeFin */ Defined in WIN31/APPS/CALENDAR/CALSPECL.C lines 172 to 208 in the calendar module of WIN31-docs. Signature VOID PASCAL SpecialTimeFin ()."
keywords: ["SpecialTimeFin", "SpecialTimeFin", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/specialtimefin"
sidebar_label: "SpecialTimeFin"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SpecialTimeFin function reference \u00b7 WIN31-docs", "name": "SpecialTimeFin", "description": "SpecialTimeFin */ Defined in WIN31/APPS/CALENDAR/CALSPECL.C lines 172 to 208 in the calendar module of WIN31-docs. Signature VOID PASCAL SpecialTimeFin ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/specialtimefin", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "SpecialTimeFin", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/specialtimefin"}]}, {"@type": "SoftwareSourceCode", "name": "SpecialTimeFin", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L172-L208"}]}`}</script>
</Head>

# `SpecialTimeFin`

SpecialTimeFin */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L172-L208) |
| Line range | 172–208 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `3bc495b15bad0f46…` |
| Symbol ID | `SpecialTimeFin-ab0cb211` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L382), lines 382–382

## Signature

```c
VOID PASCAL SpecialTimeFin ()
```

## Full definition

```c
VOID PASCAL SpecialTimeFin ()

     {

     register int ln;

     /* Mark the DR and the file as dirty. */
     PdrLockCur () -> fDirty = vfDirty = TRUE;
     DrUnlockCur ();

     /* Fill the tld, using the special time as the starting time.
        In the insert case, FillTld will use the new special time.
        In the delete case, FillTld will use the first appointment
        time greater than the special time that was just deleted.
     */
     FillTld (vtmSpecial);

     /* Find the ln of the new special time (insert) or of the appointment
        time following the old special time (delete).  It's not
        necessarily on the top line since there may not have been
        enough appointment times following it to fill up the screen.
     */
     for (ln = 0; ln < vlnLast && vtld [ln].tm < vtmSpecial; ln++)
          ;

     /* Give it the focus.  (Need to set vhwndFocus before calling
        SetQdEc because we want the focus to go to the appointment
        even if it's currently in the notes area.
     */
     vhwndFocus = vhwnd3;
     SetQdEc (ln);

     /* Set the thumb, and repaint the appointments. */
     SetDayScrollPos (-1);
     InvalidateRect (vhwnd2B, (LPRECT)NULL, TRUE);

     }
```

## Description

SpecialTimeFin */

### Parameters

This function declares no parameters.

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
- Calls detected in the body (see Calls section): `pdrlockcur`, `drunlockcur`, `filltld`, `setqdec`, `setdayscrollpos`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| InsertSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L100) | 100 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L165) | 165 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L382) | 382 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 100

          /* Fix up the display. */
          SpecialTimeFin ();
          }
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 165

     /* Fix up the display. */
     SpecialTimeFin ();

     }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 382
VOID PASCAL     InsertSpecial (VOID);
VOID PASCAL     DeleteSpecial (VOID);
VOID PASCAL     SpecialTimeFin (VOID);


```

## Calls

- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [FillTld](/functions/calendar/filltld) — `VOID PASCAL FillTld (tmFirst) TM tmFirst; /* The first appointment time to display. */`
- [PdrLockCur](/functions/calendar/pdrlockcur) — `DR * PASCAL PdrLockCur ()`
- [SetDayScrollPos](/functions/calendar/setdayscrollpos) — `VOID PASCAL SetDayScrollPos (itm) register int itm;`
- [SetQdEc](/functions/calendar/setqdec) — `VOID PASCAL far SetQdEc (ln) int ln;`

## Related

- [InsertSpecial](/functions/calendar/insertspecial) (`WIN31/APPS/CALENDAR/CALSPECL.C:70`)
- [DeleteSpecial](/functions/calendar/deletespecial) (`WIN31/APPS/CALENDAR/CALSPECL.C:107`)
