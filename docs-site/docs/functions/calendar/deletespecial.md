---
title: "DeleteSpecial function reference · WIN31-docs"
description: "DeleteSpecial - delete a special time. Defined in WIN31/APPS/CALENDAR/CALSPECL.C lines 107 to 167 in the calendar module of WIN31-docs."
keywords: ["DeleteSpecial", "DeleteSpecial", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/deletespecial"
sidebar_label: "DeleteSpecial"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DeleteSpecial function reference \u00b7 WIN31-docs", "name": "DeleteSpecial", "description": "DeleteSpecial - delete a special time. Defined in WIN31/APPS/CALENDAR/CALSPECL.C lines 107 to 167 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deletespecial", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DeleteSpecial", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/deletespecial"}]}, {"@type": "SoftwareSourceCode", "name": "DeleteSpecial", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L107-L167"}]}`}</script>
</Head>

# `DeleteSpecial`

DeleteSpecial - delete a special time.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L107-L167) |
| Line range | 107–167 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `5eb0310f6ba0e76e…` |
| Symbol ID | `DeleteSpecial-e66e9804` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L381), lines 381–381

## Signature

```c
VOID PASCAL DeleteSpecial ()
```

## Full definition

```c
VOID PASCAL DeleteSpecial ()

     {

     register BOOL fAlarm;
     register DR   *pdr;
     int  itdd;
     FT   ftTemp;

     /* Note that FSearchTqr was
        called by the special time dialog code, and the result was
        TRUE.  Therefore, votqrCur has been set up.
     */

     /* Record the current edits and prevent them from later using an
        invalid tld (which we are about to invalidate by fooling around
        with the tqr).
     */
     CalSetFocus ((HWND)NULL);

     /* Before deleting the QR, see if it had an alarm. */
     fAlarm = ((QR *)(PbTqrFromPdr (pdr = PdrLockCur ()) + votqrCur))
      -> fAlarm;
     ftTemp.dt = pdr -> dt;
     DrUnlockCur ();

     /* Delete the QR for the special time. */
     DeleteQr (votqrCur);

     if (fAlarm)
          {
          /* There is an alarm for the special time we're deleting.
             Decrement the count of alarms for this date.
          */
          FSearchTdd (ftTemp.dt, &itdd);
          (TddLock () + itdd) -> cAlarms--;
          TddUnlock ();

          ftTemp.tm = vtmSpecial;
          if (CompareFt (&ftTemp, &vftAlarmNext) == 0)
               {
               /* Cancelling the next armed alarm.  Need to arm the one
                  after it.  Since the one we are cancelling has not yet
                  gone off, it can't be time for the one after it to
                  go off either, so there is no need to call AlarmCheck -
                  just let it go off naturally.
                  Note this be done AFTER the QR has been deleted and
                  the count has been decremented so
                  GetNextAlarm doesn't find the same alarm again.
               */
               GetNextAlarm (&vftCur, &vftCur, TRUE, (HWND)NULL);
               }
          }

     /* Adjust down the range of the scroll bar. */
     AdjustDayScrollRange (-1);

     /* Fix up the display. */
     SpecialTimeFin ();

     }
```

## Description

DeleteSpecial - delete a special time. */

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
- Calls detected in the body (see Calls section): `calsetfocus`, `pbtqrfrompdr`, `pdrlockcur`, `drunlockcur`, `deleteqr`, `fsearchtdd`, `tddlock`, `tddunlock`, `compareft`, `getnextalarm`, `adjustdayscrollrange`, `specialtimefin`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L357) | 357 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L381) | 381 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 357
                         InsertSpecial ();
                    else
                         DeleteSpecial ();
                    }
               break;
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 381
/* From calspecl.c : */
VOID PASCAL     InsertSpecial (VOID);
VOID PASCAL     DeleteSpecial (VOID);
VOID PASCAL     SpecialTimeFin (VOID);

```

## Calls

- [AdjustDayScrollRange](/functions/calendar/adjustdayscrollrange) — `VOID PASCAL AdjustDayScrollRange (ctm) int ctm; /* Can be negative or positive. */`
- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [CompareFt](/functions/calendar/compareft) — `int FAR PASCAL CompareFt (pft1, pft2) FT *pft1; FT *pft2;`
- [DeleteQr](/functions/calendar/deleteqr) — `VOID PASCAL DeleteQr (otqr) WORD otqr;`
- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [FSearchTdd](/functions/calendar/fsearchtdd) — `BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */`
- [GetNextAlarm](/functions/calendar/getnextalarm) — `VOID PASCAL far GetNextAlarm (pftStart, pftStop, fDisk, hwnd) FT *pftStart; /* Start looking at alarms \>= this. */ FT *pftStop; /* Stop when find alarm \>= this. If an alarm \>= this is found, arm it. */ BOOL fDisk; /* Ok to read from disk if this is TRUE. If FALSE, give up if the next alarm is not in memory. */ HWND hwnd; /* If not null, use this handle to send the triggered alarms to the list box in the alarm acknowledgement dialog box. */`
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) — `BYTE * PASCAL PbTqrFromPdr (pdr) DR *pdr;`
- [PdrLockCur](/functions/calendar/pdrlockcur) — `DR * PASCAL PdrLockCur ()`
- [SpecialTimeFin](/functions/calendar/specialtimefin) — `VOID PASCAL SpecialTimeFin ()`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

## Related

- [InsertSpecial](/functions/calendar/insertspecial) (`WIN31/APPS/CALENDAR/CALSPECL.C:70`)
- [SpecialTimeFin](/functions/calendar/specialtimefin) (`WIN31/APPS/CALENDAR/CALSPECL.C:172`)
