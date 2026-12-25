---
title: "InsertSpecial function reference · WIN31-docs"
description: "Notes about special times - 9/13/85 - MLC: I want to explain some things about special times Defined in WIN31/APPS/CALENDAR/CALSPECL.C lines 70 to 102 in the"
keywords: ["InsertSpecial", "InsertSpecial", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/insertspecial"
sidebar_label: "InsertSpecial"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "InsertSpecial function reference \u00b7 WIN31-docs", "name": "InsertSpecial", "description": "Notes about special times - 9/13/85 - MLC: I want to explain some things about special times Defined in WIN31/APPS/CALENDAR/CALSPECL.C lines 70 to 102 in the", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/insertspecial", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "InsertSpecial", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/insertspecial"}]}, {"@type": "SoftwareSourceCode", "name": "InsertSpecial", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L70-L102"}]}`}</script>
</Head>

# `InsertSpecial`

Notes about special times - 9/13/85 - MLC: I want to explain some things about special times because the design is not as clean as it should be and can lead to some confusion.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L70-L102) |
| Line range | 70–102 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `b169f7c49381fe31…` |
| Symbol ID | `InsertSpecial-0ec35bce` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L380), lines 380–380

## Signature

```c
VOID PASCAL InsertSpecial ()
```

## Full definition

```c
VOID PASCAL InsertSpecial ()

     {

     QR   qrNew;

     /* Record the current edits and prevent them from later using an
        invalid tld (which we are about to invalidate by fooling around
        with the tqr).
     */
     CalSetFocus ((HWND)NULL);

     /* Insert a new QR for the special time with the special time bit set.
        The special time bit prevents keeps the QR in the tqr even though
        it has no appointment text and the alarm is not set.
        Note that FSearchTqr was called by the Special Time dialog so
        votqrNext is already set up.
     */
     qrNew.cb = CBQRHEAD + 1;
     qrNew.fAlarm = FALSE;
     qrNew.fSpecial = TRUE;
     qrNew.tm = vtmSpecial;
     qrNew.qd [0] = '\0';

     if (FInsertQr (votqrNext, &qrNew))
          {
          /* Adjust up the scroll bar range. */
          AdjustDayScrollRange (1);

          /* Fix up the display. */
          SpecialTimeFin ();
          }
     }
```

## Description

Notes about special times - 9/13/85 - MLC: I want to explain some things about special times because the design is not as clean as it should be and can lead to some confusion. As I originally planned it, a special time was defined to be an appointment time that had been inserted with the Options Special Time Insert command. An appointment time inserted this way had the fSpecial bit set in its associated QR. This is still the case, but from the user's point of view the definition of a special time is different. The problem was that user confusion could result from the original definition. For example, suppose that with the interval set to 15 minutes, the user types text into a 9:15 appointment. At some point he switches the interval to 60 minutes. The 9:15 appointment is still present because it has data associated with it, and given the 60 minute interval, it sure looks like a special time to the user (particularly if he is looking at it days later and doesn't remember that it was inserted when he had the interval set to 15 minutes). He tries to deleted it with the Options Special Time Delete command, but since its fSpecial bit is not set, he is told that it is not a special time, which totally confuses him, and he sues Tandy Trower. The only way to get rid of the 9:15 appointment is to make it "empty" (no text, no alarm). So to avoid user confusion I ended up saying that for purposes of the Options Special Time Delete command, a special time is any time that does not fall on a regular interval given the current interval setting. The fSpecial bit now serves only one semi-rediculous purpose: With the interval set to 60, the user inserts the special time of 10:30. He types no text into that time, and there is no alarm set. He switches to 30 minute interval, and then back to 60 minute interval. Were it not for the fSpecial bit, the appointment would have disappeared because in 30 minute mode it would not look like a special time. But the fSpecial bit keeps the appointment from going away. I now consider the whole business of the fSpecial bit to be unnecessary baggage, and I am tempted to get rid of it. I am short on time, and it's not really worth making such a change at this late stage, so I won't, but if I had it to do over, I would not have the fSpecial bit. My apologies in advance to anyone who has to work on special times - I hope this explanation helps. InsertSpecial - insert a special time. */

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
- Calls detected in the body (see Calls section): `calsetfocus`, `finsertqr`, `adjustdayscrollrange`, `specialtimefin`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L355) | 355 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L380) | 380 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 355
                    {
		    if (vfInsert)
                         InsertSpecial ();
                    else
                         DeleteSpecial ();
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 380

/* From calspecl.c : */
VOID PASCAL     InsertSpecial (VOID);
VOID PASCAL     DeleteSpecial (VOID);
VOID PASCAL     SpecialTimeFin (VOID);
```

## Calls

- [AdjustDayScrollRange](/functions/calendar/adjustdayscrollrange) — `VOID PASCAL AdjustDayScrollRange (ctm) int ctm; /* Can be negative or positive. */`
- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [FInsertQr](/functions/calendar/finsertqr) — `BOOL PASCAL FInsertQr (otqr, pqr) WORD otqr; QR *pqr;`
- [SpecialTimeFin](/functions/calendar/specialtimefin) — `VOID PASCAL SpecialTimeFin ()`

## Related

- [DeleteSpecial](/functions/calendar/deletespecial) (`WIN31/APPS/CALENDAR/CALSPECL.C:107`)
- [SpecialTimeFin](/functions/calendar/specialtimefin) (`WIN31/APPS/CALENDAR/CALSPECL.C:172`)
