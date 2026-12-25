---
title: "AlarmCheck function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 321–378. Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 321 to 378 in the calendar module of"
keywords: ["AlarmCheck", "AlarmCheck", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/alarmcheck"
sidebar_label: "AlarmCheck"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "AlarmCheck function reference \u00b7 WIN31-docs", "name": "AlarmCheck", "description": "Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 321\u2013378. Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 321 to 378 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/alarmcheck", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "AlarmCheck", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/alarmcheck"}]}, {"@type": "SoftwareSourceCode", "name": "AlarmCheck", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L321-L378"}]}`}</script>
</Head>

# `AlarmCheck`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 321–378.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L321-L378) |
| Line range | 321–378 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `f4cb25106466f04f…` |
| Symbol ID | `AlarmCheck-b3184804` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L415), lines 415–415

## Signature

```c
VOID FAR PASCAL AlarmCheck ()
```

## Full definition

```c
VOID FAR PASCAL AlarmCheck ()

     {

     FT   ftTemp;

     /* If the current time plus the early ring period is greater than or
        equal to the next alarm time, trigger the alarm.
     */
     ftTemp = vftCur;
     AddMinsToFt (&ftTemp, vcMinEarlyRing);
     if (CompareFt (&ftTemp, &vftAlarmNext) > -1)
          {
          /* Sound the alarm if sound is enabled.  Give the first beep
             right now and the rest at one second intervals in the timer
             message routine.
          */
          if (vfSound)
               {
               MessageBeep (ALARMBEEP);
               vcAlarmBeeps = CALARMBEEPS - 1;
               }

          if (vftAlarmFirst.dt == DTNIL)
               {
               /* This is the first unacknowledged alarm - remember it. */
               vftAlarmFirst = vftAlarmNext;

               if (GetActiveWindow () == vhwnd0)
                    {
                    /* We are the active window, so process the alarm now. */
                    ProcessAlarms ();
                    return;
                    }

               /* Not the active window, so fall through. */
               }

          /* Let the user know there are unacknowledged alarms. */
          StartStopFlash (TRUE);

          /* The next alarm is the first one > the one that just went off.
             GetNextAlarm looks for >=, so add one minute.
             Do not go to the disk - only arm the next alarm if it's in
             memory.  Note that this is absolutely necessary in the case
             where we don't have the focus (the user is doing something
             else, so it would be rude to start spinning the the disk and
             possibly asking for the correct floppy to be inserted).  In
             the case where we are active but the alarm acknowledgement
             dialog is already up, it would actually be OK to go to the disk,
             but I have decided it would be too confusing for the user if
             a disk I/O error were to occur at this point.
          */
          ftTemp = vftAlarmNext;
          AddMinsToFt (&ftTemp, 1);
          GetNextAlarm (&vftAlarmNext, &ftTemp, FALSE, (HWND)NULL);
          }
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `VOID FAR PASCAL`.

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

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Global(s) declared for this file referenced by name in the body: `FAR`, `FAR`, `FAR`, `FAR`, `FAR`.
- Calls detected in the body (see Calls section): `addminstoft`, `compareft`, `processalarms`, `startstopflash`, `getnextalarm`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L157) | 157 | call | confirmed |
| ProcessAlarms | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L248) | 248 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L298) | 298 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1162) | 1162 | call | confirmed |
| CalTimer | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L314) | 314 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L415) | 415 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 157
               */
               vftAlarmNext = ftTemp;
               AlarmCheck ();
               }
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 248
                     than DTNIL, so this loop will continue.
                  */
                  AlarmCheck();
                  }
               else
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 298
                       seen the alarm.
                    */
                    AlarmCheck ();

                    /* Changing the alarm controls makes the file dirty.
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1162
      */
     GetNextAlarm (&vftCur, &vftCur, TRUE, (HWND)NULL);
     AlarmCheck ();

     /* The load went Ok - make this the open calendar file. */
```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 314
            resynchronization).
         */
         AlarmCheck ();
         }
    }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 415
BOOL FAR PASCAL FKeyFiltered (MSG *);
VOID FAR PASCAL CalTimer (BOOL);
VOID FAR PASCAL AlarmCheck (VOID);
VOID FAR PASCAL AddMinsToFt (FT *, WORD);
int  FAR PASCAL CompareFt (FT *, FT *);
```

## Calls

- [AddMinsToFt](/functions/calendar/addminstoft) — `VOID FAR PASCAL AddMinsToFt (pft, cMin) FT *pft; WORD cMin; /* Not to exceed the minutes in one day (1440). */`
- [CompareFt](/functions/calendar/compareft) — `int FAR PASCAL CompareFt (pft1, pft2) FT *pft1; FT *pft2;`
- [GetNextAlarm](/functions/calendar/getnextalarm) — `VOID PASCAL far GetNextAlarm (pftStart, pftStop, fDisk, hwnd) FT *pftStart; /* Start looking at alarms \>= this. */ FT *pftStop; /* Stop when find alarm \>= this. If an alarm \>= this is found, arm it. */ BOOL fDisk; /* Ok to read from disk if this is TRUE. If FALSE, give up if the next alarm is not in memory. */ HWND hwnd; /* If not null, use this handle to send the triggered alarms to the list box in the alarm acknowledgement dialog box. */`
- [ProcessAlarms](/functions/calendar/processalarms) — `VOID PASCAL far ProcessAlarms ()`
- [StartStopFlash](/functions/calendar/startstopflash) — `VOID PASCAL far StartStopFlash (fStart) BOOL fStart; /* FALSE means stop flashing, TRUE means start flashing. */`

## Related

- [WinMain](/functions/calendar/winmain) (`WIN31/APPS/CALENDAR/CALMAIN.C:20`)
- [FKeyFiltered](/functions/calendar/fkeyfiltered) (`WIN31/APPS/CALENDAR/CALMAIN.C:74`)
- [CalTimer](/functions/calendar/caltimer) (`WIN31/APPS/CALENDAR/CALMAIN.C:187`)
- [AddMinsToFt](/functions/calendar/addminstoft) (`WIN31/APPS/CALENDAR/CALMAIN.C:383`)
- [CompareFt](/functions/calendar/compareft) (`WIN31/APPS/CALENDAR/CALMAIN.C:413`)
