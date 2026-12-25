---
title: "FGetDateDr function reference · WIN31-docs"
description: "FGetDateDr ****/ Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 288 to 466 in the calendar module of WIN31-docs. Signature BOOL PASCAL FGetDateDr (dtTarget) DT"
keywords: ["FGetDateDr", "FGetDateDr", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fgetdatedr"
sidebar_label: "FGetDateDr"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FGetDateDr function reference \u00b7 WIN31-docs", "name": "FGetDateDr", "description": "FGetDateDr ****/ Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 288 to 466 in the calendar module of WIN31-docs. Signature BOOL PASCAL FGetDateDr (dtTarget) DT", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fgetdatedr", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FGetDateDr", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fgetdatedr"}]}, {"@type": "SoftwareSourceCode", "name": "FGetDateDr", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L288-L466"}]}`}</script>
</Head>

# `FGetDateDr`

FGetDateDr ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L288-L466) |
| Line range | 288–466 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `2e1462f9b7cb009d…` |
| Symbol ID | `FGetDateDr-a6efe9e4` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L344), lines 344–344

## Signature

```c
BOOL PASCAL FGetDateDr (dtTarget) DT dtTarget;
```

## Full definition

```c
BOOL PASCAL FGetDateDr (dtTarget)
     DT   dtTarget;
     {
     DR   *pdr;
     int  itdd;
     DD   *pdd;
     DL   dlTarget;
     int  idrTarget;
     int  idrNew;
     DT   dt;
     int  idrKickOut;
     DL   dlKickOut;
     DT   dtKickOut;
     HWND hwndFocus;

     /* If this routine succeeds in getting the requested date, the
        focus is left NULL.  If it fails, the focus is set back to its
        previous window.  Remember who has the focus now, then set it
        NULL to record the current edits into the current date. This MUST be
        done before switching dates so the data goes into the correct
        date.  It's important to leave the focus NULL in the success case
        so that the data doesn't get recorded again (into the wrong date)
        when the caller changes the focus later.
     */
     hwndFocus = GetFocus ();
     CalSetFocus ((HWND)NULL);

     /* See if this date is already in the tdd. */
     if (!FSearchTdd (dtTarget, &itdd))
          {
          /* Not found, try to insert it. */
          if (!FGrowTdd (itdd, 1))
               {
               /* Cannot grow tdd to include the new date.  FGrowTdd has
                  already put up the error message.
               */
               CalSetFocus (hwndFocus);
               return (FALSE);
               }

          /* Put the date into the new entry, say it is not marked,
             it has no alarms, it's not on disk, and it's not in memory.
          */
          pdd = TddLock () + itdd;
          pdd -> dt = dtTarget;
          pdd -> fMarked = FALSE;
          pdd -> cAlarms = 0;
          pdd -> dl = DLNIL;
          pdd -> idr = IDRNIL;
          TddUnlock ();
          }

     /* At this point itdd is the index of the target date
        within the tdd.  See if the target date is already in memory.
     */
     dlTarget = (pdd = TddLock () + itdd) -> dl;
     idrTarget = pdd -> idr;
     TddUnlock ();
     if (idrTarget != IDRNIL)
          {
          /* The target date is already in memory.  Make the DR it
             is stored in the current DR, and return TRUE.
          */
          vidrCur = idrTarget;
          return (TRUE);
          }

     /* Find a free DR to put the target date in.  */
     idrNew = IdrFree ();

     /* In order to comply with the rule that there is always one
        free DR, we have to kick out a date if the 2 DRs other
        than idrNew are both in use.  Here's how we decide which, if
        any, date must be kicked out of memory:
        - Look at each DR:
          - If it's idrNew, or it's in use for today, skip it.
        So we end up either kicking nothing out (if we find a second
        free DR), or kicking out a date that's not today.
        Since the same date can't be in two DRs
        at the same time, we know that we will either find another
        free DR or one that contains a date other than today, so this
        loop will terminate.
        Note - 9/2/85 - MLC - I originally kept today in memory at all
        times because in month mode I always displayed the notes for
        today, regardless of which day was selected.  Some time ago I
        changed month mode so it shows the notes for the selected date.
        I decided to still keep today around since I assume the user
        will be refering to it more than any other date, so it seemed
        better than just keeping the two most recently accessed dates
        around.
     */
     idrKickOut = CDR;
     do
          {
          idrKickOut--;
          dtKickOut = PdrLock (idrKickOut) -> dt;
          DrUnlock (idrKickOut);
          }
     while (idrKickOut == idrNew || dtKickOut == vftCur.dt);

     if (dtKickOut != DTNIL)
          {
          /* We must kick out a date to free up a DR. */
          pdr = PdrLock (idrKickOut);
          if (!FFreeUpDr (pdr, &dlKickOut))
               {
               /* If we just created the DD for the target date,
                  it is still empty, so we will get rid of it if so.
               */
               DrUnlock (idrKickOut);
               DeleteEmptyDd (itdd);
               CalSetFocus (hwndFocus);
               return (FALSE);
               }
          pdr -> fDirty = FALSE;
          DrUnlock (idrKickOut);
          }

     pdr = PdrLock (idrNew);
     if (dlTarget == DLNIL)
          {
          /* No previous data for this date so create an empty DR for it. */
          pdr -> cbNotes = pdr -> cbTqr = 0;
          }
     else
          {
          if (!FReadDrFromFile (TRUE, pdr, dlTarget))
               {
               /* Mark the DR as still not in use. */
               pdr -> dt = DTNIL;
               DrUnlock (idrNew);

               /* If we just created the DD for the target date,
                  it is still empty, so we will get rid of it if so.
               */
               DeleteEmptyDd (itdd);
               CalSetFocus (hwndFocus);
               return (FALSE);
               }
          }

     /* Could be here if no previous data or
        where date was successfully read from file.
        Therefore, set the dt, since in the first case it has not
        been set.
     */
     pdr -> dt = dtTarget;
     pdr -> fDirty = FALSE;
     DrUnlock (idrNew);
     (TddLock () + itdd) -> idr = idrNew;
     TddUnlock ();

     if (dtKickOut != DTNIL)
          {
          /* We kicked out a date.  Mark that DR free. */
          PdrLock (idrKickOut) -> dt = DTNIL;
          DrUnlock (idrKickOut);

          /* Search for the DD of the date we kicked out.  It's OK to
             ignore the return value of FSearchTdd since the date we
             kicked out must be in the tdd.
          */
          FSearchTdd (dtKickOut, &itdd);

          /* Say the kicked out date is no longer in memory, and change
             the DL if the date's location has changed.
          */
          (pdd = TddLock () + itdd) -> idr = IDRNIL;
          if (dlKickOut != DLNOCHANGE)
               pdd -> dl = dlKickOut;
          TddUnlock ();

          /* Get rid of the DD of the kicked out date if it's "empty". */
          DeleteEmptyDd (itdd);
          }

     vidrCur = idrNew;
     return (TRUE);
     }
```

## Description

FGetDateDr ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `dtTarget` | Declared as `dtTarget`. See the source comment above. |

### Returns

Returns a value of the declared type `BOOL`.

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
- Global(s) declared for this file referenced by name in the body: `pdr`, `pdr`, `dl`, `pdr`, `dtTarget`.
- Calls detected in the body (see Calls section): `calsetfocus`, `fsearchtdd`, `fgrowtdd`, `tddlock`, `tddunlock`, `idrfree`, `pdrlock`, `drunlock`, `ffreeupdr`, `deleteemptydd`, `freaddrfromfile`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| SwitchToDate | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L102) | 102 | call | confirmed |
| Reconnect | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L495) | 495 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1143) | 1143 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1148) | 1148 | call | confirmed |
| FFetchTargetDate | [WIN31/APPS/CALENDAR/CALMON2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMON2.C#L464) | 464 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L344) | 344 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 102
     register BOOL fNewMonth;

     if (FGetDateDr (DtFromPd3 (pd3)))
	  {
	  fNewMonth = vd3Sel.wMonth != pd3 -> wMonth
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 495
     */
     hwndFocus = GetFocus();
     FGetDateDr (DtFromPd3 (&vd3Sel));
     CalSetFocus(hwndFocus);
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1143
     /* if can't load today, goto first record in file. 27-Oct-1987. davidhab */
     fLoadToday = TRUE;
     if (!FGetDateDr (vftCur.dt))
        {
        fLoadToday = FALSE;
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1148
        pdd = TddLock();

        if (!FGetDateDr(pdd->dt))
            {
            TddUnlock();
```

```c
// File: WIN31/APPS/CALENDAR/CALMON2.C, line 464
     */
     hwndFocus = GetFocus ();
     fOk = FGetDateDr (DtFromPd3 (&vd3To));
     CalSetFocus (hwndFocus);
     return (fOk);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 344
BOOL PASCAL     FWriteDrToFile (BOOL, int, DR *);
BOOL PASCAL     FReadDrFromFile (BOOL, DR *, DL);
BOOL PASCAL     FGetDateDr (DT);


```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [DeleteEmptyDd](/functions/calendar/deleteemptydd) — `VOID PASCAL DeleteEmptyDd (itdd) int itdd;`
- [DrUnlock](/functions/calendar/drunlock) — `VOID PASCAL DrUnlock (idr) int idr;`
- [FFreeUpDr](/functions/calendar/ffreeupdr) — `BOOL PASCAL FFreeUpDr (pdr, pdl) DR *pdr; /* Pointer to the DR to be written out. */ DL *pdl; /* OUTPUT - DL indicating where the occupant was put. */`
- [FGrowTdd](/functions/calendar/fgrowtdd) — `BOOL PASCAL FGrowTdd (itdd, cdd) int itdd; /* INPUT - Where the insertion occurs. */ int cdd; /* INPUT - How many DD to insert. */`
- [FReadDrFromFile](/functions/calendar/freaddrfromfile) — `BOOL PASCAL FReadDrFromFile (fOpenClose, pdr, dl) BOOL fOpenClose; /* If TRUE, the file must be opened and then closed. If FALSE, the file is already open and should be left open. */ DL dl; /* File location of date. */ DR *pdr; /* Where to read it into. */`
- [FSearchTdd](/functions/calendar/fsearchtdd) — `BOOL PASCAL FSearchTdd (dt, pitdd) DT dt; /* Input - Date to search for. */ int *pitdd; /* Output - index of match or insertion point if no match. */`
- [IdrFree](/functions/calendar/idrfree) — `int PASCAL IdrFree ()`
- [PdrLock](/functions/calendar/pdrlock) — `DR * PASCAL PdrLock (idr) int idr;`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

## Related

- [CreateChangeFile](/functions/calendar/createchangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:26`)
- [DeleteChangeFile](/functions/calendar/deletechangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:51`)
- [FCreateTempFile](/functions/calendar/fcreatetempfile) (`WIN31/APPS/CALENDAR/CALFILE.C:66`)
- [FFreeUpDr](/functions/calendar/ffreeupdr) (`WIN31/APPS/CALENDAR/CALFILE.C:106`)
- [FWriteDrToFile](/functions/calendar/fwritedrtofile) (`WIN31/APPS/CALENDAR/CALFILE.C:167`)
- [FReadDrFromFile](/functions/calendar/freaddrfromfile) (`WIN31/APPS/CALENDAR/CALFILE.C:233`)
