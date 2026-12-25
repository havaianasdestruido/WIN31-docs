---
title: "LoadCal function reference · WIN31-docs"
description: "LoadCal ****/ Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 1021 to 1214 in the calendar module of WIN31-docs. Signature VOID PASCAL LoadCal ()."
keywords: ["LoadCal", "LoadCal", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/loadcal"
sidebar_label: "LoadCal"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "LoadCal function reference \u00b7 WIN31-docs", "name": "LoadCal", "description": "LoadCal ****/ Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 1021 to 1214 in the calendar module of WIN31-docs. Signature VOID PASCAL LoadCal ().", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/loadcal", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "LoadCal", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/loadcal"}]}, {"@type": "SoftwareSourceCode", "name": "LoadCal", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1021-L1214"}]}`}</script>
</Head>

# `LoadCal`

LoadCal ****/

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1021-L1214) |
| Line range | 1021–1214 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `a00d491e1cb3b4cb…` |
| Symbol ID | `LoadCal-cf16ff09` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L363), lines 363–363

## Signature

```c
VOID PASCAL LoadCal ()
```

## Full definition

```c
VOID PASCAL LoadCal ()
     {
     int i;
     int FileHandle;
     BYTE bkBuf [CBBK];
     BOOL fOk;
     WORD cb;
     int  cdd;
     DD * pdd;
     D3   d3First;
     BOOL fLoadToday = TRUE;  /* Intilaise it; Fix for a Bug by SANKAR */
     char szNewFileSpec [CCHFILESPECMAX];

     unsigned * cbytes;

     /* Show the hour glass cursor. */
     HourGlassOn ();

     /* Start with a clean slate.  Note that if the load fails, we will
        end up in untitled mode, and this is OK since even if there is
        another file open, it has either been saved or the user said not
        to save the changes.  In other words, the user has said it is
        Ok to switch to another file, so there is no reason to be concerned
        about what happens to the current file if the new file can't be
        loaded.
     */
     CleanSlate(FALSE);

     if ((FileHandle = hFile[IDFILEORIGINAL]) == -1)
		goto loadfin;

     /* try opening file in READWRITE mode. If it fails, try opening it
	in READ mode. If it works the file must have been marked read only
	Set vfOpenFileReadOnly so that Calendar knows about this and does
	not attempt to save in the end */

     /* the file must be closed before a BLOCKWRITE call can successfully
        be executed.  The call to FCloseFile() was moved from inside the
        following if conditional to in front of it.  1 Sept 1989 clarkc */

     FCloseFile (IDFILEORIGINAL);

     OemToAnsi((LPSTR)OFStruct[IDFILEORIGINAL].szPathName, (LPSTR)szNewFileSpec);
     /* fgd 9/21/89   szPathName is OEM.  OpenFile expects an ANSI string.  */


     if((FileHandle = OpenFile (szNewFileSpec,
		       (OFSTRUCT FAR *)&OFStruct[IDFILEORIGINAL],
                        OF_READWRITE|BLOCKWRITE))== -1)
         {
         FileHandle = OpenFile (szNewFileSpec,
		       (OFSTRUCT FAR *)&OFStruct[IDFILEORIGINAL],
		       OF_READ);
	 vfOpenFileReadOnly = TRUE;
         }
     /*
      *  The opened file's handle must be stored sothat the file will get
      *  closed when FCloseFile() is called latter in this function;
      * Otherwise the file handle in hFile[] will be -1 and the file will
      * remain open cause "sharing violations" when run under SHARE.EXE.
      * Fix for Bugs #5135, #5305 and #1848  --SANKAR-- 10-13-89
      */
     hFile[IDFILEORIGINAL] = FileHandle;

     if (!(fOk = _llseek (FileHandle, (LONG)0, 0) != -1
            && _lread (FileHandle, bkBuf, CBBK) == CBBK))
        goto error1;


     /* Check the magic number. */

       for (i = 6; i < CBMAGIC; i++)
	  {
	  if (bkBuf [i] != vrgbMagic [i])
	       {
               /* File is open so this must be system modal. */
		AlertBox (vszNotCalFile, (char *)NULL,
                MB_SYSTEMMODAL | MB_OK | MB_ICONEXCLAMATION);
               goto error0;
               }
	  }

     /* Try to make the tdd large enough to hold the DDs from the file.
        Note that if successful, FGrowTdd will set vcddUsed to cdd since
        CleanSlate had set it to 0 by calling InitTdd.
     */
     BltByte ((BYTE *)(bkBuf + OBCDD), (BYTE *)&cdd, CBCDD);
     if (!FGrowTdd (0, cdd))
          {
          /* Couldn't grow the tdd.  The error message has already been
             displayed by FGrowTdd.
          */
          goto error0;
          }

     /* Set up the rest of the items from the header. */
     BltByte ((BYTE *)(bkBuf + OBMINEARLYRING),(BYTE *)&vcMinEarlyRing,  CBMINEARLYRING);
     BltByte ((BYTE *)(bkBuf + OBFSOUND),      (BYTE *)&vfSound, CBFSOUND);
     BltByte ((BYTE *)(bkBuf + OBMDINTERVAL),  (BYTE *)&vmdInterval, CBMDINTERVAL);
     BltByte ((BYTE *)(bkBuf + OBMININTERVAL), (BYTE *)&vcMinInterval, CBMININTERVAL);
     BltByte ((BYTE *)(bkBuf + OBFHOUR24),     (BYTE *)&vfHour24, CBFHOUR24);
     BltByte ((BYTE *)(bkBuf + OBTMSTART),     (BYTE *)&vtmStart, CBTMSTART);

     /* Set format of time display according to vfHour24 */
     InitTimeDate(vhInstance, vfHour24 ? GTS_24HOUR : GTS_12HOUR);

     /* Read in the tdd, and close the file.  Ignore errors on close
        (very unlikely) because if the data has been successfully read
        there is no reason to give up now.  If there's a real problem
        we should find out about it when we try to read dates from the
        file later on.
     */
     cb = cdd * sizeof (DD);
     fOk = _lread (FileHandle, (LPSTR)TddLock (), cb) == cb;
     TddUnlock ();
     FCloseFile (IDFILEORIGINAL);

     if (!fOk)
          goto error2;

     /* if can't load today, goto first record in file. 27-Oct-1987. davidhab */
     fLoadToday = TRUE;
     if (!FGetDateDr (vftCur.dt))
        {
        fLoadToday = FALSE;
        pdd = TddLock();

        if (!FGetDateDr(pdd->dt))
            {
            TddUnlock();
            goto error2;
            }

        GetD3FromDt(pdd->dt, &d3First);
        TddUnlock();
        }

     /* Arm the first alarm >= the current time.
        Also see if the first alarm must go off immediately.
      */
     GetNextAlarm (&vftCur, &vftCur, TRUE, (HWND)NULL);
     AlarmCheck ();

     /* The load went Ok - make this the open calendar file. */
     SetTitle ((char *)OFStruct [IDFILEORIGINAL].szPathName);

loadfin:
     /* Go into day mode for today.  Set the selected month to an
        impossible one - this will cause SwitchToDate (called by
        DayMode) to call SetUpMonth.  Note that the SwitchToDate call
        cannot fail since we have already read in the data for today
        if there is any.
      */
     vd3Sel.wMonth = MONTHDEC + 1;
     if (fLoadToday)
         DayMode (&vd3Cur);
     else
         DayMode (&d3First);

     /* The waiting is over. */
     HourGlassOff ();
     return;



error2:   /* Error occurred while attempting to read the tdd or the data
             for today.
          */
     /* Get rid of the partially loaded garbage. */
     CleanSlate (FALSE);


error1:   /* Error occurred attempting to read the header - nothing
             has been changed, so no need to call CleanSlate again.
          */
     /* Error attempting to read file.  File is still open, so this
        alert must be system modal.
     */
     MessageBeep(0);

     AlertBox (vszCannotReadFile, (char *)NULL,
      MB_SYSTEMMODAL | MB_OK | MB_ICONEXCLAMATION);

error0:   /* Not a calendar file, or couldn't make tdd big enough.  The
             error message has already been displayed so the only thing
             we must do is close the file.  It's OK for other cases
             (where the file has already been closed) to come through
             here since FCloseFile properly handles an already closed file.
          */
     /* Make sure the file is closed. */
     FCloseFile (IDFILEORIGINAL);

     goto loadfin;
     }
```

## Description

LoadCal ****/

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
- Global(s) declared for this file referenced by name in the body: `FileHandle`, `cb`.
- Calls detected in the body (see Calls section): `hourglasson`, `cleanslate`, `fclosefile`, `_llseek`, `alertbox`, `bltbyte`, `fgrowtdd`, `tddlock`, `tddunlock`, `fgetdatedr`, `getd3fromdt`, `getnextalarm`, `alarmcheck`, `settitle`, `daymode`, `hourglassoff`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FileDragOpen | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L157) | 157 | call | confirmed |
| OpenCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L959) | 959 | call | confirmed |
| OpenCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1008) | 1008 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L625) | 625 | call | confirmed |
| ProcessShellOptions | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L690) | 690 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L363) | 363 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 157
                                    (LPOFSTRUCT) &OFStruct[IDFILEORIGINAL], 0);
      if (hFile[IDFILEORIGINAL] != -1)
          LoadCal();
    }
}
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 959
        {
	case 1: /* hit ok, legal name */
            LoadCal ();
            break;

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1008
					     (LPOFSTRUCT)&OFStruct [IDFILEORIGINAL],
					     0);
	 LoadCal ();
     }
     if(CommDlgExtendedError())
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 625
		hFile [IDFILEORIGINAL] = OpenFile (lpszCmdLine,
			(OFSTRUCT FAR *)&OFStruct [IDFILEORIGINAL], OF_READ);
		LoadCal ();
    }

```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 690
			OF_READ);

	LoadCal();

	if (hTempFile == -1)
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 363
VOID PASCAL     CleanSlate (BOOL);
VOID PASCAL     OpenCal (VOID);
VOID PASCAL     LoadCal (VOID);


```

## Calls

- [_llseek](/functions/calendar/llseek) — `PASCAL _llseek( int, long, int )`
- [AlarmCheck](/functions/calendar/alarmcheck) — `VOID FAR PASCAL AlarmCheck ()`
- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [BltByte](/functions/calendar/bltbyte) — `BYTE * PASCAL BltByte (pbSrc, pbDst, cb) BYTE *pbSrc; BYTE *pbDst; WORD cb;`
- [CleanSlate](/functions/calendar/cleanslate) — `VOID PASCAL CleanSlate (fShowDate) BOOL fShowDate;`
- [DayMode](/functions/calendar/daymode) — `VOID PASCAL DayMode (pd3) D3 *pd3;`
- [FCloseFile](/functions/calendar/fclosefile) — `BOOL PASCAL FCloseFile (idFile) int idFile; /* The id of the file to be closed. */`
- [FGetDateDr](/functions/calendar/fgetdatedr) — `BOOL PASCAL FGetDateDr (dtTarget) DT dtTarget;`
- [FGrowTdd](/functions/calendar/fgrowtdd) — `BOOL PASCAL FGrowTdd (itdd, cdd) int itdd; /* INPUT - Where the insertion occurs. */ int cdd; /* INPUT - How many DD to insert. */`
- [GetD3FromDt](/functions/calendar/getd3fromdt) — `VOID PASCAL GetD3FromDt (dt, pd3) DT dt; D3 *pd3;`
- [GetNextAlarm](/functions/calendar/getnextalarm) — `VOID PASCAL far GetNextAlarm (pftStart, pftStop, fDisk, hwnd) FT *pftStart; /* Start looking at alarms \>= this. */ FT *pftStop; /* Stop when find alarm \>= this. If an alarm \>= this is found, arm it. */ BOOL fDisk; /* Ok to read from disk if this is TRUE. If FALSE, give up if the next alarm is not in memory. */ HWND hwnd; /* If not null, use this handle to send the triggered alarms to the list box in the alarm acknowledgement dialog box. */`
- [HourGlassOff](/functions/calendar/hourglassoff) — `VOID PASCAL HourGlassOff ()`
- [HourGlassOn](/functions/calendar/hourglasson) — `VOID PASCAL HourGlassOn ()`
- [SetTitle](/functions/calendar/settitle) — `VOID PASCAL SetTitle (sz) char *sz;`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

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
- [CleanSlate](/functions/calendar/cleanslate) (`WIN31/APPS/CALENDAR/CALFILE2.C:861`)
- [OpenCal](/functions/calendar/opencal) (`WIN31/APPS/CALENDAR/CALFILE2.C:942`)
- [OpenCal](/functions/calendar/opencal-2) (`WIN31/APPS/CALENDAR/CALFILE2.C:974`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
