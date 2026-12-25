---
title: "Remove function reference · WIN31-docs"
description: "Remove - remove the dates within the range vd3From through vd3To. Defined in WIN31/APPS/CALENDAR/CALREM.C lines 120 to 198 in the calendar module of WIN31-docs."
keywords: ["Remove", "Remove", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/remove"
sidebar_label: "Remove"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "Remove function reference \u00b7 WIN31-docs", "name": "Remove", "description": "Remove - remove the dates within the range vd3From through vd3To. Defined in WIN31/APPS/CALENDAR/CALREM.C lines 120 to 198 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/remove", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "Remove", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/remove"}]}, {"@type": "SoftwareSourceCode", "name": "Remove", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L120-L198"}]}`}</script>
</Head>

# `Remove`

Remove - remove the dates within the range vd3From through vd3To.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L120-L198) |
| Line range | 120–198 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `b781e47dd82f0a0e…` |
| Symbol ID | `Remove-36f5fdd2` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L287), lines 287–287

## Signature

```c
VOID PASCAL Remove ()
```

## Full definition

```c
VOID PASCAL Remove ()

     {

     register int idr;
     register DR *pdr;

     /* Show the hour glass cursor. */
     HourGlassOn ();

     /* Record edits and disable focus so edits don't get recorded later
        into a DR that has been removed.
     */
     CalSetFocus ((HWND)NULL);

     /* Free up any DRs within the range of dates to be removed. */
     for (idr = 0; idr < CDR; idr++)
          {
          /* Get a pointer to the DR. */
          pdr = PdrLock (idr);

          if (pdr -> dt >= vdtFrom && pdr -> dt <= vdtTo)
               pdr -> dt = DTNIL;

          /* Unlock the DR. */
          DrUnlock (idr);
          }

     /* Get rid of the dates. */
     ShrinkTdd (vitddFirst, vitddMax - vitddFirst);

     /* It's possible that the armed alarm has just been wiped out.  If so,
        we need to arm a higher one (if there is one).  By calling GetNextAlarm
        with vftAlarmNext, the current alarm will be kept if it hasn't been
        removed.  If it has been removed, the next highest alarm will get
        armed.  Note - there is no need to call AlarmCheck here - the
        new alarm is greater than or equal to the old one, and the old
        one had not gone off yet.
     */
     GetNextAlarm (&vftAlarmNext, &vftAlarmNext, TRUE, (HWND)NULL);

     /* The date being displayed may have been removed, so update the
        display accordingly.  In day mode, only removing the day being
        displayed matters, but in month mode, removing any marked days
        in the current month requires a redisplay.  It doesn't seem worth
        the trouble to check for these cases and only update the display
        for them, so the display is updated in all cases.
     */
     if (vfDayMode)
          {
          /* This can't fail since the selected date is either still in
             memory (it wasn't removed) or it was removed and won't require
             disk I/O to create (since it has no longer has any data).
             Note that SwitchToDate will set the focus (which we turned
             off above).
          */
          SwitchToDate (&vd3Sel);
          }
     else
          {
          /* Reset the focus.
             Call UpdateMonth since marked days in the current month may
             have been removed.  UpdateMonth will also call SetNotesEc,
             which is necessary since the notes for the selected date may
             have been removed.  Note that vwDaySticky has not changed,
             so the correct day will get selected by UpdateMonth.
          */
          CalSetFocus (vhwndFocus);
          vd3To = vd3Sel;
          UpdateMonth ();
          }

     /* Remove makes the file dirty. */
     vfDirty = TRUE;

     /* The waiting is over. */
     HourGlassOff ();

     }
```

## Description

Remove - remove the dates within the range vd3From through vd3To. Call with vdtFrom \<= vdtTo since Remove depends on this. Also, vitddFirst \<= vitddLast.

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
- Calls detected in the body (see Calls section): `hourglasson`, `calsetfocus`, `pdrlock`, `drunlock`, `shrinktdd`, `getnextalarm`, `switchtodate`, `updatemonth`, `hourglassoff`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L153) | 153 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L287) | 287 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 153
          case IDCM_REMOVE:
               if (FDoDialog (IDD_REMOVE))
                    Remove ();
               break;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 287
/* From calrem.c : */
BOOL FAR PASCAL FnRemove (HWND, unsigned, WORD, LONG);
VOID PASCAL     Remove (VOID);
VOID PASCAL     HourGlassOn (VOID);
VOID PASCAL     HourGlassOff (VOID);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [DrUnlock](/functions/calendar/drunlock) — `VOID PASCAL DrUnlock (idr) int idr;`
- [GetNextAlarm](/functions/calendar/getnextalarm) — `VOID PASCAL far GetNextAlarm (pftStart, pftStop, fDisk, hwnd) FT *pftStart; /* Start looking at alarms \>= this. */ FT *pftStop; /* Stop when find alarm \>= this. If an alarm \>= this is found, arm it. */ BOOL fDisk; /* Ok to read from disk if this is TRUE. If FALSE, give up if the next alarm is not in memory. */ HWND hwnd; /* If not null, use this handle to send the triggered alarms to the list box in the alarm acknowledgement dialog box. */`
- [HourGlassOff](/functions/calendar/hourglassoff) — `VOID PASCAL HourGlassOff ()`
- [HourGlassOn](/functions/calendar/hourglasson) — `VOID PASCAL HourGlassOn ()`
- [PdrLock](/functions/calendar/pdrlock) — `DR * PASCAL PdrLock (idr) int idr;`
- [ShrinkTdd](/functions/calendar/shrinktdd) — `VOID PASCAL ShrinkTdd (itdd, cdd) int itdd; /* The index of the first DD to be deleted. */ int cdd; /* The number of DD to be deleted. */`
- [SwitchToDate](/functions/calendar/switchtodate) — `VOID PASCAL SwitchToDate (pd3) D3 *pd3;`
- [UpdateMonth](/functions/calendar/updatemonth) — `VOID PASCAL far UpdateMonth ()`

## Related

- [FnRemove](/functions/calendar/fnremove) (`WIN31/APPS/CALENDAR/CALREM.C:27`)
- [GetRangeOfDates](/functions/calendar/getrangeofdates) (`WIN31/APPS/CALENDAR/CALREM.C:74`)
- [HourGlassOn](/functions/calendar/hourglasson) (`WIN31/APPS/CALENDAR/CALREM.C:220`)
- [HourGlassOff](/functions/calendar/hourglassoff) (`WIN31/APPS/CALENDAR/CALREM.C:237`)
