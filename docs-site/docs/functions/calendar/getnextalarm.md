---
title: "GetNextAlarm function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 324–459. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 324 to 459 in the calendar module of"
keywords: ["GetNextAlarm", "GetNextAlarm", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/getnextalarm"
sidebar_label: "GetNextAlarm"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "GetNextAlarm function reference \u00b7 WIN31-docs", "name": "GetNextAlarm", "description": "Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 324\u2013459. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 324 to 459 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getnextalarm", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "GetNextAlarm", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/getnextalarm"}]}, {"@type": "SoftwareSourceCode", "name": "GetNextAlarm", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L324-L459"}]}`}</script>
</Head>

# `GetNextAlarm`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALALARM.C, lines 324–459.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L324-L459) |
| Line range | 324–459 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `bc89ca6579427648…` |
| Symbol ID | `GetNextAlarm-6ee05aeb` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L372), lines 372–372

## Signature

```c
VOID PASCAL far GetNextAlarm (pftStart, pftStop, fDisk, hwnd) FT *pftStart; /* Start looking at alarms >= this. */ FT *pftStop; /* Stop when find alarm >= this. If an alarm >= this is found, arm it. */ BOOL fDisk; /* Ok to read from disk if this is TRUE. If FALSE, give up if the next alarm is not in memory. */ HWND hwnd; /* If not null, use this handle to send the triggered alarms to the list box in the alarm acknowledgement dialog box. */
```

## Full definition

```c
VOID PASCAL far GetNextAlarm (pftStart, pftStop, fDisk, hwnd)

FT   *pftStart;     /* Start looking at alarms >= this. */
FT   *pftStop;      /* Stop when find alarm >= this.  If an alarm >=
                       this is found, arm it.
                    */
BOOL fDisk;         /* Ok to read from disk if this is TRUE.  If FALSE,
                       give up if the next alarm is not in memory.
                    */
HWND hwnd;          /* If not null, use this handle to send the triggered
                       alarms to the list box in the alarm acknowledgement
                       dialog box.
                    */
     {

     /* Need enough space for a time sz (we overwrite the terminating 0
        with a space), a maximum length appointment description, and a
        terminating 0.
     */

#ifdef DBCS
     char rgchAlarm [CCHTIMESZ + CCHQDMAX + 6 + 1]; /* room for DBCS suffix */
#else
     char rgchAlarm [CCHTIMESZ + CCHQDMAX + 1];
#endif

     int  itdd;
     int  cch;
     DD   *pdd;
     FT   ftTemp;
     FT   ftStart;
     FT   ftStop;
     int  cAlarms;
     DL   dl;
     register int  idr;
     register QR   *pqr;
     int  idrFree;

     /* This could take some time if we hit the disk. */
     HourGlassOn();

     /* Make local copies of the FTs we were passed pointers to so we
        don't overwrite them (suppose we are passed a pointer to vftAlarmNext
        for example).
     */
     ftStart = *pftStart;
     ftStop = *pftStop;

     /* Say there is no next alarm. */
     vftAlarmNext.dt = DTNIL;

     /* Find a free DR in case we need to read in from disk. */
     idrFree = IdrFree ();

     for (FSearchTdd (ftStart.dt, &itdd); itdd < vcddUsed; itdd++)
          {
          pdd = TddLock () + itdd;
          ftTemp.dt = pdd -> dt;
          cAlarms = pdd -> cAlarms;
          dl = pdd -> dl;
          idr = pdd -> idr;
          TddUnlock ();

          if (cAlarms == 0)
               continue;

          if (idr == IDRNIL)
               {
               /* The next alarm is not in memory.  If we're not supposed
                  to hit the disk, we've done all we can do.
               */
               if (!fDisk)
                    goto Exit0;

               /* Note - since cAlarms was not zero, there must be some
                  data for this date somewhere.  It isn't in memory, so
                  it must be on disk.  Therefore, dl cannot be DLNIL, so
                  we don't need check to see if it is.
               */
               ReadTempDr (idr = idrFree, dl);
               }

          pqr = (QR *)PbTqrFromPdr (PdrLock (idr));

          for ( ; cAlarms; pqr = (QR *)((BYTE *)pqr + pqr -> cb))
               {
               if (pqr -> fAlarm)
                    {
                    cAlarms--;

                    /* Remember the time of the alarm. */
                    ftTemp.tm = pqr -> tm;

                    if (CompareFt (&ftTemp, &ftStart) != -1)
                         {
                         /* This ft is greater than or equal to ftStart. */
                         if (CompareFt (&ftTemp, &ftStop) != -1)
                              {
                              /* This ft is greater than or equal
                                 to ftStop, so this is the next alarm.
                              */
                              vftAlarmNext = ftTemp;
                              DrUnlock (idr);
                              goto Exit0;
                              }

                         /* This is a triggered alarm, so put it into the
                            list box of the alarm acknowledgement dialog box.
                         */
                         if (hwnd != (HWND)NULL)
                              {
                              cch = GetTimeSz(pqr -> tm, rgchAlarm);
                              rgchAlarm[cch] = ' ';
                              CopySz(&rgchAlarm[cch + 1], pqr -> qd);
                              if (SendDlgItemMessage (hwnd, IDCN_LISTBOX,
                               LB_ADDSTRING, (WORD)0, (LONG)(LPSTR)rgchAlarm)
                               == LB_ERRSPACE)
                                   {
                                   /* ??? Not enough memory.  Be sure to unlock
                                      if bail out due to this error.
                                   */
                                   }
                              }
                         }
                    }
               }

          DrUnlock (idr);

          }

     /* End of tdd reached - there is no next alarm. */
Exit0:
     HourGlassOff ();

     }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `pftStart` | Declared in the signature as `pftStart`. No further role is stated in the source comments. |
| `pftStop` | Declared in the signature as `pftStop`. No further role is stated in the source comments. |
| `fDisk` | Declared in the signature as `fDisk`. No further role is stated in the source comments. |
| `hwnd` | Declared in the signature as `hwnd`. No further role is stated in the source comments. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `hwnd`, `pftStart`, `pftStop`, `fDisk`, `hwnd`, `idr`, `dl`.
- Calls detected in the body (see Calls section): `hourglasson`, `idrfree`, `fsearchtdd`, `tddlock`, `tddunlock`, `readtempdr`, `pbtqrfrompdr`, `pdrlock`, `compareft`, `drunlock`, `gettimesz`, `copysz`, `hourglassoff`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L171) | 171 | call | confirmed |
| ProcessAlarms | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L239) | 239 | call | confirmed |
| FnAckAlarms | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L296) | 296 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1161) | 1161 | call | confirmed |
| AlarmCheck | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L376) | 376 | call | confirmed |
| Remove | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L159) | 159 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L157) | 157 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L372) | 372 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 171
                  just let it go off naturally.
               */
               GetNextAlarm (&vftCur, &vftCur, TRUE, (HWND)NULL);
               }
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 239

                  /* Arm the first alarm >= the current time. */
                  GetNextAlarm (&vftCur, &vftCur, TRUE, (HWND)NULL);

                  /* Say there are no unacknowledged alarms. */
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 296
               ftTemp = vftCur;
               AddMinsToFt (&ftTemp, vcMinEarlyRing + 1);
               GetNextAlarm (&vftAlarmFirst, &ftTemp, TRUE, hwnd);

               /* Say there are no unacknowledged alarms.  Note that
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1161
        Also see if the first alarm must go off immediately.
      */
     GetNextAlarm (&vftCur, &vftCur, TRUE, (HWND)NULL);
     AlarmCheck ();

```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 376
          ftTemp = vftAlarmNext;
          AddMinsToFt (&ftTemp, 1);
          GetNextAlarm (&vftAlarmNext, &ftTemp, FALSE, (HWND)NULL);
          }
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 159
        one had not gone off yet.
     */
     GetNextAlarm (&vftAlarmNext, &vftAlarmNext, TRUE, (HWND)NULL);

     /* The date being displayed may have been removed, so update the
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 157
                  GetNextAlarm doesn't find the same alarm again.
               */
               GetNextAlarm (&vftCur, &vftCur, TRUE, (HWND)NULL);
               }
          }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 372
VOID PASCAL far ProcessAlarms (VOID);
BOOL FAR PASCAL FnAckAlarms (HWND, unsigned, WORD, LONG);
VOID PASCAL far GetNextAlarm (FT *, FT *, BOOL, HWND);
int  PASCAL     IdrFree (VOID);
VOID PASCAL     ReadTempDr (int, DL);
```

## Calls

- [CompareFt](/functions/calendar/compareft) — `int FAR PASCAL CompareFt (pft1, pft2) FT *pft1; FT *pft2;`
- [CopySz](/functions/calendar/copysz) — `char * PASCAL CopySz (szDst, szSrc) char *szDst; char *szSrc;`
- [DrUnlock](/functions/calendar/drunlock) — `VOID PASCAL DrUnlock (idr) int idr;`
- [FSearchTdd](/functions/calendar/fsearchtdd) — `BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */`
- [GetTimeSz](/functions/calendar/gettimesz) — `int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */`
- [HourGlassOff](/functions/calendar/hourglassoff) — `VOID PASCAL HourGlassOff ()`
- [HourGlassOn](/functions/calendar/hourglasson) — `VOID PASCAL HourGlassOn ()`
- [IdrFree](/functions/calendar/idrfree) — `int PASCAL IdrFree ()`
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) — `BYTE * PASCAL PbTqrFromPdr (pdr) DR *pdr;`
- [PdrLock](/functions/calendar/pdrlock) — `DR * PASCAL PdrLock (idr) int idr;`
- [ReadTempDr](/functions/calendar/readtempdr) — `VOID PASCAL ReadTempDr (idr, dl) int idr; DL dl;`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

## Related

- [FAlarm](/functions/calendar/falarm) (`WIN31/APPS/CALENDAR/CALALARM.C:28`)
- [AlarmToggle](/functions/calendar/alarmtoggle) (`WIN31/APPS/CALENDAR/CALALARM.C:53`)
- [ProcessAlarms](/functions/calendar/processalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:181`)
- [FnAckAlarms](/functions/calendar/fnackalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:269`)
- [IdrFree](/functions/calendar/idrfree) (`WIN31/APPS/CALENDAR/CALALARM.C:464`)
- [ReadTempDr](/functions/calendar/readtempdr) (`WIN31/APPS/CALENDAR/CALALARM.C:493`)
- [StartStopFlash](/functions/calendar/startstopflash) (`WIN31/APPS/CALENDAR/CALALARM.C:520`)
