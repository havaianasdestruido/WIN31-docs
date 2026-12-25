---
title: "FnAckAlarms function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 269–319. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 269 to 319 in the calendar module of"
keywords: ["FnAckAlarms", "FnAckAlarms", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fnackalarms"
sidebar_label: "FnAckAlarms"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FnAckAlarms function reference \u00b7 WIN31-docs", "name": "FnAckAlarms", "description": "Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 269\u2013319. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 269 to 319 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnackalarms", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FnAckAlarms", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fnackalarms"}]}, {"@type": "SoftwareSourceCode", "name": "FnAckAlarms", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L269-L319"}]}`}</script>
</Head>

# `FnAckAlarms`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 269–319.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L269-L319) |
| Line range | 269–319 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `853aa76ccb6f9676…` |
| Symbol ID | `FnAckAlarms-9a0ecb22` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L371), lines 371–371

## Signature

```c
BOOL FAR PASCAL FnAckAlarms (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;
```

## Full definition

```c
BOOL FAR PASCAL FnAckAlarms (hwnd, message, wParam, lParam)

HWND hwnd;
unsigned message;
WORD wParam;
LONG lParam;

     {

     FT   ftTemp;

     switch (message)
          {
          case WM_INITDIALOG:
               /* Remember the window handle of the dialog for AlertBox. */
               vhwndDialog = hwnd;

               /* Fill the list box, and arm the next alarm.  The first
                  alarm to put in the list box is the first unacknowledged
                  one (which is in vftAlarmFirst).  The next alarm to arm
                  (the one following the last one to go into the list
                  box), is the first one > the current time + the early
                  ring period.  Since GetNextAlarm works with >=, add
                  one more than the early ring period.
               */
               ftTemp = vftCur;
               AddMinsToFt (&ftTemp, vcMinEarlyRing + 1);
               GetNextAlarm (&vftAlarmFirst, &ftTemp, TRUE, hwnd);

               /* Say there are no unacknowledged alarms.  Note that
                  there has not been an opportunity for the alarm just
                  armed by GetNextAlarm to be triggered, since the last
                  thing that routine does is arm the alarm so no error
                  dialogs could have occurred after arming, and consequently
                  we could not have yielded and processed a timer message.
               */
               vftAlarmFirst.dt = DTNIL;
               return (TRUE);

          case WM_COMMAND:
               if (wParam == IDOK)
                    {
                    EndDialog (hwnd, TRUE);
                    return (TRUE);
                    }
               /* Fall into default case if WM_COMMAND is not from IDOK. */
          default:
               /* Tell Windows we did not process the message. */
               return (FALSE);
          }
     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared in the signature as `hwnd`. No further role is stated in the source comments. |
| `message` | Declared in the signature as `message`. No further role is stated in the source comments. |
| `wParam` | Declared in the signature as `wParam`. No further role is stated in the source comments. |
| `lParam` | Declared in the signature as `lParam`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `BOOL FAR PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `FAR`, `PASCAL`, `PASCAL`, `hwnd`, `message`, `wParam`, `lParam`, `hwnd`.
- Calls detected in the body (see Calls section): `addminstoft`, `getnextalarm`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L371) | 371 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 371
VOID PASCAL     AlarmToggle (VOID);
VOID PASCAL far ProcessAlarms (VOID);
BOOL FAR PASCAL FnAckAlarms (HWND, unsigned, WORD, LONG);
VOID PASCAL far GetNextAlarm (FT *, FT *, BOOL, HWND);
int  PASCAL     IdrFree (VOID);
```

## Calls

- [AddMinsToFt](/functions/calendar/addminstoft) — `VOID FAR PASCAL AddMinsToFt (pft, cMin) FT *pft; WORD cMin; /* Not to exceed the minutes in one day (1440). */`
- [GetNextAlarm](/functions/calendar/getnextalarm) — `VOID PASCAL far GetNextAlarm (pftStart, pftStop, fDisk, hwnd) FT *pftStart; /* Start looking at alarms \>= this. */ FT *pftStop; /* Stop when find alarm \>= this. If an alarm \>= this is found, arm it. */ BOOL fDisk; /* Ok to read from disk if this is TRUE. If FALSE, give up if the next alarm is not in memory. */ HWND hwnd; /* If not null, use this handle to send the triggered alarms to the list box in the alarm acknowledgement dialog box. */`

## Related

- [FAlarm](/functions/calendar/falarm) (`WIN31/APPS/CALENDAR/CALALARM.C:28`)
- [AlarmToggle](/functions/calendar/alarmtoggle) (`WIN31/APPS/CALENDAR/CALALARM.C:53`)
- [ProcessAlarms](/functions/calendar/processalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:181`)
- [GetNextAlarm](/functions/calendar/getnextalarm) (`WIN31/APPS/CALENDAR/CALALARM.C:324`)
- [IdrFree](/functions/calendar/idrfree) (`WIN31/APPS/CALENDAR/CALALARM.C:464`)
- [ReadTempDr](/functions/calendar/readtempdr) (`WIN31/APPS/CALENDAR/CALALARM.C:493`)
- [StartStopFlash](/functions/calendar/startstopflash) (`WIN31/APPS/CALENDAR/CALALARM.C:520`)
