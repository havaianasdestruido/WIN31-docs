---
title: "ProcessAlarms function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 181–262. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 181 to 262 in the calendar module of"
keywords: ["ProcessAlarms", "ProcessAlarms", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/processalarms"
sidebar_label: "ProcessAlarms"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "ProcessAlarms function reference \u00b7 WIN31-docs", "name": "ProcessAlarms", "description": "Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 181\u2013262. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 181 to 262 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/processalarms", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "ProcessAlarms", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/processalarms"}]}, {"@type": "SoftwareSourceCode", "name": "ProcessAlarms", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L181-L262"}]}`}</script>
</Head>

# `ProcessAlarms`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 181–262.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L181-L262) |
| Line range | 181–262 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `317194a12c64e094…` |
| Symbol ID | `ProcessAlarms-62b641db` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L370), lines 370–370

## Signature

```c
VOID PASCAL far ProcessAlarms ()
```

## Full definition

```c
VOID PASCAL far ProcessAlarms ()

     {

     static BOOL vfLocked = FALSE;

     /* This routine is locked to prevent reentry.  This is done to prevent
        an alarm dialog from getting put up on top of another one.  In
        addition to being less confusing for the user, this avoids the nasty
        problems of running out of resources (such as stack and heap).
        The reason that reentry may occur is that we arm the next alarm
        in the process of putting up the dialog, and while the dialog is
        waiting for input, timer messages can come in and the next alarm
        can be triggered.  This is a desirable feature
        since it means the user still hears the audible alarm and we flash
        the window if the next alarm goes off before the OK button is pressed
        for the current alarm dialog (a likely scenario if the user is
        not at the machine but left it with the focus on Calendar).
        As soon as the user pushes the OK button for the current dialog,
        another dialog will be put up to show the new alarms.  This is
        done by looping here until there are no new alarms.
     */

     /* Only enter if the routine is not locked. */
     if (!vfLocked)
          {
          /* Lock this routine to prevent reentry. */
          vfLocked = TRUE;

          /* vftAlarmFirst.dt will get set to DTNIL when the next alarm
             gets armed (during the ACKALARMS dialog).  If that alarm
             gets triggered while the dialog box is up, vdtAlarmFirst
             will get set to that alarm time by AlarmCheck.  We continue
             putting up dialog boxes as long as alarms go off while
             the previous one is up.
          */
          while (vftAlarmFirst.dt != DTNIL)
               {
               /* Quit flashing. */
               StartStopFlash (FALSE);

               if (vfMustSyncAlarm)
                  {
                  /* The system clock was changed so we need to
                     resynchronize the alarms.  Tell the user about it.
                  */
                  AlertBox (vszAlarmSync, (char *)NULL,
                   MB_SYSTEMMODAL | MB_OK | MB_ICONEXCLAMATION);

                  /* Now that the user has had his last chance to mess
                     with the clock (could have changed it again
                     during the application modal alert), reset the
                     flag.  We will resync to the latest time that's
                     been read by CalTimer.
                  */
                  vfMustSyncAlarm = FALSE;

                  /* Arm the first alarm >= the current time. */
                  GetNextAlarm (&vftCur, &vftCur, TRUE, (HWND)NULL);

                  /* Say there are no unacknowledged alarms. */
                  vftAlarmFirst.dt = DTNIL;

                  /* See if the alarm must go off immediately.  If so,
                     AlarmCheck will make vftAlarmFirst something other
                     than DTNIL, so this loop will continue.
                  */
                  AlarmCheck();
                  }
               else
                  {
                   /* Show the alarms that have been triggered, returning
                      here after the user presses the OK button.
                   */
                   FDoDialog (IDD_ACKALARMS);
                  }
               }

          /* Unlock this routine. */
          vfLocked = FALSE;
          }
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `VOID PASCAL far`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`.
- Calls detected in the body (see Calls section): `startstopflash`, `alertbox`, `getnextalarm`, `alarmcheck`, `fdodialog`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L538) | 538 | call | confirmed |
| AlarmCheck | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L352) | 352 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L370) | 370 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 538

	  case CM_PROCALARMS:
		ProcessAlarms ();
		break;

```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 352
                    {
                    /* We are the active window, so process the alarm now. */
                    ProcessAlarms ();
                    return;
                    }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 370
BOOL PASCAL     FAlarm (int);
VOID PASCAL     AlarmToggle (VOID);
VOID PASCAL far ProcessAlarms (VOID);
BOOL FAR PASCAL FnAckAlarms (HWND, unsigned, WORD, LONG);
VOID PASCAL far GetNextAlarm (FT *, FT *, BOOL, HWND);
```

## Calls

- [AlarmCheck](/functions/calendar/alarmcheck) — `VOID FAR PASCAL AlarmCheck ()`
- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [FDoDialog](/functions/calendar/fdodialog) — `BOOL PASCAL FDoDialog (idd) int idd; /* Dialog id */`
- [GetNextAlarm](/functions/calendar/getnextalarm) — `VOID PASCAL far GetNextAlarm (pftStart, pftStop, fDisk, hwnd) FT *pftStart; /* Start looking at alarms \>= this. */ FT *pftStop; /* Stop when find alarm \>= this. If an alarm \>= this is found, arm it. */ BOOL fDisk; /* Ok to read from disk if this is TRUE. If FALSE, give up if the next alarm is not in memory. */ HWND hwnd; /* If not null, use this handle to send the triggered alarms to the list box in the alarm acknowledgement dialog box. */`
- [StartStopFlash](/functions/calendar/startstopflash) — `VOID PASCAL far StartStopFlash (fStart) BOOL fStart; /* FALSE means stop flashing, TRUE means start flashing. */`

## Related

- [FAlarm](/functions/calendar/falarm) (`WIN31/APPS/CALENDAR/CALALARM.C:28`)
- [AlarmToggle](/functions/calendar/alarmtoggle) (`WIN31/APPS/CALENDAR/CALALARM.C:53`)
- [FnAckAlarms](/functions/calendar/fnackalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:269`)
- [GetNextAlarm](/functions/calendar/getnextalarm) (`WIN31/APPS/CALENDAR/CALALARM.C:324`)
- [IdrFree](/functions/calendar/idrfree) (`WIN31/APPS/CALENDAR/CALALARM.C:464`)
- [ReadTempDr](/functions/calendar/readtempdr) (`WIN31/APPS/CALENDAR/CALALARM.C:493`)
- [StartStopFlash](/functions/calendar/startstopflash) (`WIN31/APPS/CALENDAR/CALALARM.C:520`)
