---
title: "AlarmToggle function reference · WIN31-docs"
description: "AlarmToggle - Here on Alarm Set command. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 53 to 174 in the calendar module of WIN31-docs."
keywords: ["AlarmToggle", "AlarmToggle", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/alarmtoggle"
sidebar_label: "AlarmToggle"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "AlarmToggle function reference \u00b7 WIN31-docs", "name": "AlarmToggle", "description": "AlarmToggle - Here on Alarm Set command. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 53 to 174 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/alarmtoggle", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "AlarmToggle", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/alarmtoggle"}]}, {"@type": "SoftwareSourceCode", "name": "AlarmToggle", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L53-L174"}]}`}</script>
</Head>

# `AlarmToggle`

AlarmToggle - Here on Alarm Set command.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L53-L174) |
| Line range | 53–174 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `bdda104fa0883105…` |
| Symbol ID | `AlarmToggle-be62ff4d` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L369), lines 369–369

## Signature

```c
VOID PASCAL AlarmToggle ()
```

## Full definition

```c
VOID PASCAL AlarmToggle ()

     {

     QR   qrNew;
     WORD otqr;
     register QR *pqr;
     TM   tm;
     RECT rect;
     BOOL fAlarm;
     BOOL fEmpty;
     register int ln;
     DT   dt;
     int  itdd;
     FT   ftTemp;
     DR   *pdr;

     if ((otqr = vtld [ln = vlnCur].otqr) == OTQRNIL)
          {
          /* There is no QR for this ln, so we know that it can't
             have an alarm set.  We create a QR for it with the
             alarm flag set.
          */
          qrNew.cb = CBQRHEAD + 1;
          fAlarm = qrNew.fAlarm = TRUE;
          qrNew.fSpecial = FALSE;
          qrNew.tm = tm = vtld [ln].tm;
          qrNew.qd [0] = '\0';

          /* Since we know there
             was no old QR, we know FSearchTqr will not find a
             match - so we ignore it's return value.
             We call it to set up the insertion point in votqrNext.
          */
          FSearchTqr (tm);

          /* If there's not enough room to insert the new QR,
             then the alarm cannot get set, so we don't want to
             alter cAlarm (or any of the
             other stuff that gets altered if the QR is inserted).
             Note that FinsertQr puts up the alert.
          */
          if (!FInsertQr (votqrNext, &qrNew))
               return;

          vtld [ln].otqr = votqrNext;

          /* Adjust up the otqrs in the tld beyond the current ln. */
          AdjustOtqr (ln, CBQRHEAD + 1);
          }

     else

          {
          /* There is a QR for this ln.  Toggle its alarm flag. */
          pqr = (QR *)(PbTqrLock () + otqr);
          fAlarm = pqr -> fAlarm = !pqr -> fAlarm;
          fEmpty = !fAlarm && !pqr -> fSpecial && pqr -> cb == CBQRHEAD + 1;
          DrUnlockCur ();

          if (fEmpty)
               {
               /* We can get rid of this QR now since it has no flags
                  set and it has a null appointment description.
               */
               DeleteQr (otqr);
               vtld [ln].otqr = OTQRNIL;

               /* Adjust down the otqrs in the tld beyond the current ln. */
               AdjustOtqr (ln, -(CBQRHEAD + 1));
               }
          }

     /* Get rid of or display the alarm bell icon. */
     rect.top = YcoFromLn (ln);
     rect.bottom = rect.top + vcyLineToLine;
     rect.right = (rect.left = vxcoBell) + vcxBell;
     InvalidateRect (vhwnd2B, (LPRECT)&rect, TRUE);
     UpdateWindow (vhwnd2B);

     /* Set the dirty flags, and adjust the count of alarms for this date. */
     (pdr = PdrLockCur ()) -> fDirty = vfDirty = TRUE;
     dt = pdr -> dt;
     DrUnlockCur ();
     FSearchTdd (dt, &itdd);
     (TddLock () + itdd) -> cAlarms += fAlarm ? 1 : -1;
     TddUnlock ();

     ftTemp.dt = dt;
     ftTemp.tm = vtld [ln].tm;
     if (fAlarm)
          {
          /* Setting an alarm. */
          if (CompareFt (&ftTemp, &vftAlarmNext) == -1
           && CompareFt (&ftTemp, &vftCur) > -1)
               {
               /* The alarm being set is less than the next armed alarm
                  and it is greater than or equal to the current time.
                  Make it the next alarm, and see if it needs to go off
                  right now.  (Waiting for it to go off "naturally" could
                  result in its being a minutue too late since the alarms
                  are only checked when the minute changes.)
               */
               vftAlarmNext = ftTemp;
               AlarmCheck ();
               }
          }
     else
          {
          /* Cancelling an alarm. */
          if (CompareFt (&ftTemp, &vftAlarmNext) == 0)
               {
               /* Cancelling the next armed alarm.  Need to arm the one
                  after it.  Since the one we are cancelling has not yet
                  gone off, it can't be time for the one after it to
                  go off either, so there is no need to call AlarmCheck -
                  just let it go off naturally.
               */
               GetNextAlarm (&vftCur, &vftCur, TRUE, (HWND)NULL);
               }
          }
     }
```

## Description

AlarmToggle - Here on Alarm Set command. Since the command is only enabled when the focus in on an ln, we know that all we need to do is toggle the alarm state for the ln that has the focus.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `ln`.
- Calls detected in the body (see Calls section): `falarm`, `fsearchtqr`, `finsertqr`, `adjustotqr`, `pbtqrlock`, `drunlockcur`, `deleteqr`, `ycofromln`, `pdrlockcur`, `fsearchtdd`, `tddlock`, `tddunlock`, `compareft`, `alarmcheck`, `getnextalarm`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L278) | 278 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L369) | 369 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 278

          case IDCM_SET:
               AlarmToggle ();
               break;

```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 369
/* From calalarm.c : */
BOOL PASCAL     FAlarm (int);
VOID PASCAL     AlarmToggle (VOID);
VOID PASCAL far ProcessAlarms (VOID);
BOOL FAR PASCAL FnAckAlarms (HWND, unsigned, WORD, LONG);
```

## Calls

- [AdjustOtqr](/functions/calendar/adjustotqr) — `VOID PASCAL AdjustOtqr (ln, cb) int ln; /* otqr starting with vtld [ln + 1] are adjusted. */ int cb; /* The amount to adjust the otqr by (can be negative). */`
- [AlarmCheck](/functions/calendar/alarmcheck) — `VOID FAR PASCAL AlarmCheck ()`
- [CompareFt](/functions/calendar/compareft) — `int FAR PASCAL CompareFt (pft1, pft2) FT *pft1; FT *pft2;`
- [DeleteQr](/functions/calendar/deleteqr) — `VOID PASCAL DeleteQr (otqr) WORD otqr;`
- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [FAlarm](/functions/calendar/falarm) — `BOOL PASCAL FAlarm (ln) int ln;`
- [FInsertQr](/functions/calendar/finsertqr) — `BOOL PASCAL FInsertQr (otqr, pqr) WORD otqr; QR *pqr;`
- [FSearchTdd](/functions/calendar/fsearchtdd) — `BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */`
- [FSearchTqr](/functions/calendar/fsearchtqr) — `BOOL PASCAL FSearchTqr (tm) TM tm;`
- [GetNextAlarm](/functions/calendar/getnextalarm) — `VOID PASCAL far GetNextAlarm (pftStart, pftStop, fDisk, hwnd) FT *pftStart; /* Start looking at alarms \>= this. */ FT *pftStop; /* Stop when find alarm \>= this. If an alarm \>= this is found, arm it. */ BOOL fDisk; /* Ok to read from disk if this is TRUE. If FALSE, give up if the next alarm is not in memory. */ HWND hwnd; /* If not null, use this handle to send the triggered alarms to the list box in the alarm acknowledgement dialog box. */`
- [PbTqrLock](/functions/calendar/pbtqrlock) — `BYTE * PASCAL PbTqrLock ()`
- [PdrLockCur](/functions/calendar/pdrlockcur) — `DR * PASCAL PdrLockCur ()`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`
- [YcoFromLn](/functions/calendar/ycofromln) — `int PASCAL YcoFromLn (ln) int ln;`

## Related

- [FAlarm](/functions/calendar/falarm) (`WIN31/APPS/CALENDAR/CALALARM.C:28`)
- [ProcessAlarms](/functions/calendar/processalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:181`)
- [FnAckAlarms](/functions/calendar/fnackalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:269`)
- [GetNextAlarm](/functions/calendar/getnextalarm) (`WIN31/APPS/CALENDAR/CALALARM.C:324`)
- [IdrFree](/functions/calendar/idrfree) (`WIN31/APPS/CALENDAR/CALALARM.C:464`)
- [ReadTempDr](/functions/calendar/readtempdr) (`WIN31/APPS/CALENDAR/CALALARM.C:493`)
- [StartStopFlash](/functions/calendar/startstopflash) (`WIN31/APPS/CALENDAR/CALALARM.C:520`)
