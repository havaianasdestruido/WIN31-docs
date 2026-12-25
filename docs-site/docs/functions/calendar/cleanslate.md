---
title: "CleanSlate function reference · WIN31-docs"
description: "CleanSlate ****/ Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 861 to 934 in the calendar module of WIN31-docs. Signature VOID PASCAL CleanSlate (fShowDate)"
keywords: ["CleanSlate", "CleanSlate", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/cleanslate"
sidebar_label: "CleanSlate"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CleanSlate function reference \u00b7 WIN31-docs", "name": "CleanSlate", "description": "CleanSlate ****/ Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 861 to 934 in the calendar module of WIN31-docs. Signature VOID PASCAL CleanSlate (fShowDate)", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cleanslate", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CleanSlate", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cleanslate"}]}, {"@type": "SoftwareSourceCode", "name": "CleanSlate", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L861-L934"}]}`}</script>
</Head>

# `CleanSlate`

CleanSlate ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L861-L934) |
| Line range | 861–934 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `3f4f3d0dd5257bbc…` |
| Symbol ID | `CleanSlate-71ff4804` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L361), lines 361–361

## Signature

```c
VOID PASCAL CleanSlate (fShowDate) BOOL fShowDate;
```

## Full definition

```c
VOID PASCAL CleanSlate (fShowDate)
     BOOL fShowDate;
     {
     register int i;

     /* Show the hour glass cursor. */
     HourGlassOn ();

     /* Take the focus away so that the current edits get recorded now
        and not later when the slate is suppose to be clean.  (We don't
        care about the current edits since we are about to throw away
        everything, but if we were to leave the focus on an edit control,
        its contents would get stored when the focus gets set later.  This
        would make the file dirty with data that's supposed to
        be gone.)
      */
     CalSetFocus ((HWND)NULL);


     /* Say everything is clean. */
     vfDirty = FALSE;

     /* Say there is no next alarm, and forget about any unacknowledged
        ones.
      */
     vftAlarmNext.dt = vftAlarmFirst.dt = DTNIL;

     /* Mark all DR as available. */
     for (i = 0; i < CDR; i++)
          {
          PdrLock (i) -> dt = DTNIL;
          DrUnlock (i);
          }

     /* Get rid of all entries in the tdd. */
     InitTdd ();

     /* Set all options to their default values. */
     vcMinEarlyRing = 0;
     vfSound = TRUE;
     vmdInterval = MDINTERVAL60;
     vcMinInterval = 60;
     InitTimeDate(vhInstance, 0);
     vfHour24 = f24Time;
     vtmStart = 7 * 60;       /* changed from 8 to 7 11/27/88 */

     /* Say there is no current file. */
     SetTitle (vszUntitled);

     /* Delete old change file (if there is one), and create the new
        one.  If a Save has just been done, the change file has
        already been recreated, but I guess this is OK.  We must
        recreate the change file now because we don't know whether
        the the user said to ignore old edits (in which case the
        Save didn't get done and the old change file is still around).
        This CreateChangeFile is also needed here for the call from
        CalInit, in which case it creates the change file for the
        first time.
     */
     CreateChangeFile ();

     /* Go into day mode for today.  Set the selected month to an
        impossible one - this will cause SwitchToDate (called by
        DayMode) to call SetUpMonth.  Note that the SwitchToDate call
        cannot fail since it will not attempt to read from a file.
     */
     if (fShowDate)
          {
          vd3Sel.wMonth = MONTHDEC + 1;
	  DayMode (&vd3Cur);
          }
     /* The waiting is over. */
     HourGlassOff ();
     }
```

## Description

CleanSlate ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `fShowDate` | Declared as `fShowDate`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `f24Time`, `fShowDate`.
- Calls detected in the body (see Calls section): `hourglasson`, `calsetfocus`, `pdrlock`, `drunlock`, `inittdd`, `settitle`, `createchangefile`, `daymode`, `hourglassoff`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L65) | 65 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1047) | 1047 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1190) | 1190 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L618) | 618 | call | confirmed |
| ProcessShellOptions | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L683) | 683 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L361) | 361 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 65
                   {
                   vfOpenFileReadOnly = FALSE;  /* in case earlier file was readonly */
                   CleanSlate (TRUE);
                   }
               break;
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1047
        loaded.
     */
     CleanSlate(FALSE);

     if ((FileHandle = hFile[IDFILEORIGINAL]) == -1)
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1190
          */
     /* Get rid of the partially loaded garbage. */
     CleanSlate (FALSE);


```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 618
	}		
	else if (*lpszCmdLine == '\0')	/* Not invoked with a file. */
		CleanSlate (TRUE);
    else
	{
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 683
#else
/* Show normal size, as per 3.1 style guidelines.  29 July 1991  Clark Cyr */
	CleanSlate (TRUE);
	ShowWindow(hwnd, SW_NORMAL);
#endif
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 361
VOID PASCAL     SetTitle (char *);
BOOL PASCAL     FCondClose (BOOL, BOOL);
VOID PASCAL     CleanSlate (BOOL);
VOID PASCAL     OpenCal (VOID);
VOID PASCAL     LoadCal (VOID);
```

## Calls

- [CalSetFocus](/functions/calendar/calsetfocus) — `VOID PASCAL far CalSetFocus (hwnd) HWND hwnd;`
- [CreateChangeFile](/functions/calendar/createchangefile) — `VOID PASCAL CreateChangeFile ()`
- [DayMode](/functions/calendar/daymode) — `VOID PASCAL DayMode (pd3) D3 *pd3;`
- [DrUnlock](/functions/calendar/drunlock) — `VOID PASCAL DrUnlock (idr) int idr;`
- [HourGlassOff](/functions/calendar/hourglassoff) — `VOID PASCAL HourGlassOff ()`
- [HourGlassOn](/functions/calendar/hourglasson) — `VOID PASCAL HourGlassOn ()`
- [InitTdd](/functions/calendar/inittdd) — `VOID PASCAL InitTdd ()`
- [PdrLock](/functions/calendar/pdrlock) — `DR * PASCAL PdrLock (idr) int idr;`
- [SetTitle](/functions/calendar/settitle) — `VOID PASCAL SetTitle (sz) char *sz;`

## Related

- [FCopyToNewFile](/functions/calendar/fcopytonewfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:34`)
- [FSaveFile](/functions/calendar/fsavefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:155`)
- [Reconnect](/functions/calendar/reconnect) (`WIN31/APPS/CALENDAR/CALFILE2.C:443`)
- [GetDrive](/functions/calendar/getdrive) (`WIN31/APPS/CALENDAR/CALFILE2.C:506`)
- [FFlushDr](/functions/calendar/fflushdr) (`WIN31/APPS/CALENDAR/CALFILE2.C:540`)
- [FCloseFile](/functions/calendar/fclosefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:639`)
- [FWriteHeader](/functions/calendar/fwriteheader) (`WIN31/APPS/CALENDAR/CALFILE2.C:661`)
- [FWriteFile](/functions/calendar/fwritefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:717`)
- [FDeleteFile](/functions/calendar/fdeletefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:760`)
- [FReopenFile](/functions/calendar/freopenfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:786`)
- [SetTitle](/functions/calendar/settitle) (`WIN31/APPS/CALENDAR/CALFILE2.C:800`)
- [FCondClose](/functions/calendar/fcondclose) (`WIN31/APPS/CALENDAR/CALFILE2.C:846`)
- [OpenCal](/functions/calendar/opencal) (`WIN31/APPS/CALENDAR/CALFILE2.C:942`)
- [OpenCal](/functions/calendar/opencal-2) (`WIN31/APPS/CALENDAR/CALFILE2.C:974`)
- [LoadCal](/functions/calendar/loadcal) (`WIN31/APPS/CALENDAR/CALFILE2.C:1021`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
