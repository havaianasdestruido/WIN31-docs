---
title: "CalTimer function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 187–316. Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 187 to 316 in the calendar module of"
keywords: ["CalTimer", "CalTimer", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/caltimer"
sidebar_label: "CalTimer"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CalTimer function reference \u00b7 WIN31-docs", "name": "CalTimer", "description": "Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 187\u2013316. Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 187 to 316 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/caltimer", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CalTimer", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/caltimer"}]}, {"@type": "SoftwareSourceCode", "name": "CalTimer", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L187-L316"}]}`}</script>
</Head>

# `CalTimer`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 187–316.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L187-L316) |
| Line range | 187–316 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `123eea2c30060e3a…` |
| Symbol ID | `CalTimer-781cccfc` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L414), lines 414–414

## Signature

```c
VOID FAR PASCAL CalTimer (fAdjust) BOOL fAdjust;
```

## Full definition

```c
VOID FAR PASCAL CalTimer (fAdjust)
    BOOL fAdjust;
    {
    HDC  hDC;
    D3   d3New;
    DT   dtNew;
    TM   tmNew;
    FT   ftPrev;
    BOOL fTemp;

    if (vfFlashing)
         FlashWindow (vhwnd0, TRUE);

    if (vcAlarmBeeps != 0)
         {
         MessageBeep (ALARMBEEP);
         vcAlarmBeeps--;
         }

    /* Fetch the date and time. */
    ReadClock (&d3New, &tmNew);

    /* See if the time or date has changed.  Note that it's necessary
     * to check all parts in order to immediartely detect all changes.
     * (I used to just check the time, but that meant a date change was
     * not detected until the minute changed.)
     */

    if (tmNew != vftCur.tm || d3New.wMonth != vd3Cur.wMonth
         || d3New.wDay != vd3Cur.wDay || d3New.wYear != vd3Cur.wYear)
         {
         /* Remember the old date and time */
         ftPrev = vftCur;
         vftCur.tm = tmNew;

         /* Show new date/time only if not iconic */
         if (!IsIconic(vhwnd0))
           {
           hDC = CalGetDC (vhwnd2A);
           DispTime (hDC);

           if ((dtNew = DtFromPd3 (&d3New)) != vftCur.dt)
                {
                vftCur.dt = dtNew;
                vd3Cur = d3New;
                if (!vfDayMode)
                     {
                     /* Display the new date. */
                     DispDate (hDC, &vd3Cur);

                     /* If the old or new date is in the
                        month currently being displayed, redisplay to get rid of
                        the >< on the old date.
                        Also, if the new date is in the month being displayed,
                        it will get marked with the >< as a result.
                     */
                     if ((vd3Cur.wMonth == vd3Sel.wMonth && vd3Cur.wYear ==
                      vd3Sel.wYear) || (d3New.wMonth == vd3Sel.wMonth
                      && d3New.wYear == vd3Sel.wYear))
                           {
                           /* Note - neither vcDaysMonth nor vwDaySticky
                              has changed, so UpdateMonth will end up selecting
                              the same day that's currently selected (which
                              is what we want).
                           */
                           vd3To = vd3Sel;
                           UpdateMonth ();
                           }
                     }
                }

           ReleaseDC (vhwnd2A, hDC);
           }

         /* If the new date/time is less than the previous one, or the
            new one is a day (1440 minutes) or more greater than the
            previous one, we want to resynchronize the next alarm.
            Obviously, if the date/time is less than the previouse one,
            the system clock has been adjusted (except in the case
            where it wraps on December 31, 2099, which I am not worried
            about).  However, it is not obvious when the clock has been
            set forward.  For example, if the user is running Calendar
            and then switches to an old application that grabs the
            whole machine (.g., Lotus 123), Calendar will not get
            timer messages while the olf app is running.  It is completely
            reasonable to expect that the user may not return to Windows
            for a long time (on the order of hours), so we only assume
            the clock has been set forward if it changes by a day or
            more (1440 minutes).  We don't want to make this period
            too great either since if we don't think the clock has been
            set ahead, we will put all the alarms that have passed into
            the alarm acknowledgement listbox.  In fact, avoiding this
            was the main reason for detecting clock adjustments.  Without
            setting the date/time on a machine without a hardware clock,
            the date/time would start out back in January, 1980.  If he
            then noticed the date was wrong and set it, all the alarms
            since January 1980 would be put into the listbox, which is
            not only rediculous, but could take a long time to read
            the disk for a bunch of old dates.  With the one day adjustment
            period, this is no longer a problem, because we ignore alarms
            that go off due to a forward clock adjustment.
            Note - do not set vfMustSyncAlarm FALSE in any case since
            it may already be TRUE and hasn't been serviced yet
            (because ProcessAlarms is locked).
         */

	 /* If there is no NextAlarm present, then we dont have to resync
	  * any alaram at all;
	  * Fix for Bug #6196 --SANKAR-- 11-14-89
	  */
         if (fAdjust && CompareFt (&vftCur, &ftPrev) != 0 
	      && vftAlarmNext.dt != DTNIL)
             {
             /* The clock has been adjusted - set flag to tell
                ProcessAlarms we want to resync, and force the
                call to AlarmCheck (below) to trigger an alarm
                immediately by setting the alarm time to the current
                time.
              */

             vfMustSyncAlarm=TRUE;
             vftAlarmNext=vftCur;
             }

         /* See if it's time to trigger the alarm (also handle
            resynchronization).
         */
         AlarmCheck ();
         }
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `fAdjust` | Declared in the signature as `fAdjust`. No further role is stated in the source comments. |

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
- Global(s) declared for this file referenced by name in the body: `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `fAdjust`.
- Calls detected in the body (see Calls section): `readclock`, `calgetdc`, `disptime`, `dtfrompd3`, `dispdate`, `updatemonth`, `compareft`, `alarmcheck`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L311) | 311 | call | confirmed |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L315) | 315 | call | confirmed |
| FKeyFiltered | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L85) | 85 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L414) | 414 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 311

	  case WM_TIMER:
	       CalTimer (FALSE);
	       break;

```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 315

	  case WM_TIMECHANGE:
	       CalTimer(TRUE);
	       break;

```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 85
    if (pmsg -> message == WM_TIMER)
       {
       CalTimer(FALSE);
       return TRUE;
       }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 414
int  PASCAL     WinMain (HANDLE, HANDLE, LPSTR, int);
BOOL FAR PASCAL FKeyFiltered (MSG *);
VOID FAR PASCAL CalTimer (BOOL);
VOID FAR PASCAL AlarmCheck (VOID);
VOID FAR PASCAL AddMinsToFt (FT *, WORD);
```

## Calls

- [AlarmCheck](/functions/calendar/alarmcheck) — `VOID FAR PASCAL AlarmCheck ()`
- [CalGetDC](/functions/calendar/calgetdc) — `HDC PASCAL far CalGetDC (hwnd) HWND hwnd;`
- [CompareFt](/functions/calendar/compareft) — `int FAR PASCAL CompareFt (pft1, pft2) FT *pft1; FT *pft2;`
- [DispDate](/functions/calendar/dispdate) — `VOID PASCAL far DispDate (hDC, pd3) HDC hDC; D3 *pd3;`
- [DispTime](/functions/calendar/disptime) — `VOID PASCAL far DispTime (hDC) HDC hDC;`
- [DtFromPd3](/functions/calendar/dtfrompd3) — `DT PASCAL far DtFromPd3 (pd3) D3 *pd3;`
- [ReadClock](/functions/calendar/readclock) — `ReadClock cProc \<PUBLIC, FAR\> \<si, di\>`
- [UpdateMonth](/functions/calendar/updatemonth) — `VOID PASCAL far UpdateMonth ()`

## Related

- [WinMain](/functions/calendar/winmain) (`WIN31/APPS/CALENDAR/CALMAIN.C:20`)
- [FKeyFiltered](/functions/calendar/fkeyfiltered) (`WIN31/APPS/CALENDAR/CALMAIN.C:74`)
- [AlarmCheck](/functions/calendar/alarmcheck) (`WIN31/APPS/CALENDAR/CALMAIN.C:321`)
- [AddMinsToFt](/functions/calendar/addminstoft) (`WIN31/APPS/CALENDAR/CALMAIN.C:383`)
- [CompareFt](/functions/calendar/compareft) (`WIN31/APPS/CALENDAR/CALMAIN.C:413`)
