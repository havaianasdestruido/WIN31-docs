---
title: "AlertBox function reference · WIN31-docs"
description: "FnMark */ AlertBox */ Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 715 to 736 in the calendar module of WIN31-docs. Signature int PASCAL AlertBox (szText1"
keywords: ["AlertBox", "AlertBox", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/alertbox"
sidebar_label: "AlertBox"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "AlertBox function reference \u00b7 WIN31-docs", "name": "AlertBox", "description": "FnMark */ AlertBox */ Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 715 to 736 in the calendar module of WIN31-docs. Signature int PASCAL AlertBox (szText1", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/alertbox", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "AlertBox", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/alertbox"}]}, {"@type": "SoftwareSourceCode", "name": "AlertBox", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L715-L736"}]}`}</script>
</Head>

# `AlertBox`

FnMark */ AlertBox */

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L715-L736) |
| Line range | 715–736 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `9734e17b880829a3…` |
| Symbol ID | `AlertBox-0c8e8d6b` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L310), lines 310–310

## Signature

```c
int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;
```

## Full definition

```c
int  PASCAL AlertBox (szText1, szText2, wStyle)
     char *szText1;
     char *szText2;
     WORD wStyle;
     {
     char szMessage [160+128];
     register char *pch;
     register HWND hwnd;

     MergeStrings(szText1, szText2, szMessage);

#ifdef ALERTBEEP
     MessageBeep (wStyle);
#endif

     /* The parent window is the active dialog if there is one.  If no
	active dialog, the parent window is Calendar's tiled window.
     */
     if ((hwnd = vhwndDialog) == (HWND)NULL)
	  hwnd = vhwnd0;
     return (MessageBox (hwnd, (LPSTR)szMessage, (LPSTR)vszCalendar, wStyle));
     }
```

## Description

FnMark */ AlertBox */

### Parameters

| Parameter | Notes |
| --- | --- |
| `szText1` | Declared as `szText1`. See the source comment above. |
| `szText2` | Declared as `szText2`. See the source comment above. |
| `wStyle` | Declared as `wStyle`. See the source comment above. |

### Returns

Returns a value of the declared type `int`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `hwnd`, `hwnd`, `hwnd`, `hwnd`, `hwnd`, `hwnd`, `szText1`, `szText2`, `wStyle`, `hwnd`.
- Calls detected in the body (see Calls section): `mergestrings`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| ProcessAlarms | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L227) | 227 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L80) | 80 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L143) | 143 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L337) | 337 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L342) | 342 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L347) | 347 | call | confirmed |
| CallSaveAsDialog | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L74) | 74 | call | confirmed |
| FnControls | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L314) | 314 | call | confirmed |
| FnSpecialTime | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L484) | 484 | call | confirmed |
| FnSpecialTime | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L497) | 497 | call | confirmed |
| FCheckSave | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L848) | 848 | call | confirmed |
| FCheckSave | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L858) | 858 | call | confirmed |
| DateTimeAlert | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L936) | 936 | call | confirmed |
| CreateChangeFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L42) | 42 | call | confirmed |
| FFreeUpDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L136) | 136 | call | confirmed |
| FFreeUpDr | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L157) | 157 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L184) | 184 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L351) | 351 | call | confirmed |
| FSaveFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L426) | 426 | call | confirmed |
| FWriteFile | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L744) | 744 | call | confirmed |
| OpenCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L963) | 963 | call | confirmed |
| OpenCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L967) | 967 | call | confirmed |
| OpenCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1011) | 1011 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1097) | 1097 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1201) | 1201 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L573) | 573 | call | confirmed |
| CalPrintAlert | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L1060) | 1060 | call | confirmed |
| GetRangeOfDates | [WIN31/APPS/CALENDAR/CALREM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALREM.C#L109) | 109 | call | confirmed |
| FGrowTdd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L136) | 136 | call | confirmed |
| FGrowTdd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L152) | 152 | call | confirmed |
| FInsertQr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L255) | 255 | call | confirmed |
| EcNotification | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L564) | 564 | call | confirmed |
| EcNotification | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L574) | 574 | call | confirmed |
| PruneEcText | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L655) | 655 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L310) | 310 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 227
                     resynchronize the alarms.  Tell the user about it.
                  */
                  AlertBox (vszAlarmSync, (char *)NULL,
                   MB_SYSTEMMODAL | MB_OK | MB_ICONEXCLAMATION);

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 80
	       if (vfOpenFileReadOnly)
		  {
		  AlertBox (vszFileReadOnly, (char *)NULL,MB_APPLMODAL|MB_OK|
							  MB_ICONEXCLAMATION);
		  break;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 143
                       else
                         {
	       	           AlertBox (vszLoadDrvFailed, (char *) NULL,
                                                       MB_OK | MB_ICONHAND);
                         }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 337
          case IDCM_HELP:
               if(!WinHelp(hwnd, vszHelpFile, HELP_INDEX, 0L))
	       		AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);
               break;

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 342
          case IDCM_USINGHELP:
               if(!WinHelp(hwnd, (LPSTR)NULL, HELP_HELPONHELP, 0L))
		       	AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);
               break;

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 347
          case IDCM_SEARCH:
               if(!WinHelp(hwnd, vszHelpFile, HELP_PARTIALKEY, (DWORD)(LPSTR)""))
	       		AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);
               break;

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 74

     if(CommDlgExtendedError())
     	 AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);

     return FALSE;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 314
				 range.  Put up an error message.
			      */
			      AlertBox (vszBadEarlyRing,
			       (char *)NULL,
			       MB_APPLMODAL | MB_OK | MB_ICONASTERISK);
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 484
			      {
			      /* Not a special time. */
			      AlertBox (vszNotSpecialTime,
			       (char *)NULL, MB_APPLMODAL | MB_OK
			       | MB_ICONASTERISK);
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 497
			 if (!(FSearchTqr (vtmSpecial) ^ vfInsert))
			      {
			      AlertBox (szError, (char *)NULL,
			       MB_APPLMODAL | MB_OK| MB_ICONASTERISK);
			      break;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 848
          if (vfOpenFileReadOnly)
              {
              AlertBox (vszFileReadOnly, (char *)NULL, MB_APPLMODAL|MB_OK|
                        MB_ICONEXCLAMATION);

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 858
              }

	  switch (AlertBox (vszSaveChanges, vszFileSpec,
                 (fSysModal ? MB_SYSTEMMODAL : MB_APPLMODAL) | MB_YESNOCANCEL
                 | MB_ICONEXCLAMATION))
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 936
	    break;
        }
    AlertBox (pch1, pch2, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
    }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 42
          {
          /* Post error saying edits will not be recorded. */
          AlertBox (vszNoCreateChangeFile, (char *)NULL,
           MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 136
             throw away his edits.
          */
          AlertBox (vszNoChangeFile,
           (char *)NULL, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
          *pdl = DLNOCHANGE;
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 157
          {
          /* An error occured while attempting to write the date. */
          AlertBox (vszErrorWritingChanges, (char *)NULL,
           MB_APPLMODAL | MB_OK | MB_ICONHAND);
          return (FALSE);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 184
     else
        {
        AlertBox (vrgsz[IDS_NOCREATE], szFileSpec,
                  MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
        HourGlassOff();
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 351
          OemToAnsi((LPSTR)szFileSpec, (LPSTR)szFileSpec);  /* fgd 9/21/89. szPathName is OEM */
                                                            /* Then szFileSpec has to be ANSI */
          AlertBox (vszRenameFailed, szFileSpec,
                    MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 426
error1:   /* Error attempting to create the new file. */
     /* Tell the user that the Save failed. */
     AlertBox (vszSaveFailed, (char *)NULL,
               MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 744
             files open.
          */
          AlertBox (vszDiskFull, (char *)NULL,
               MB_SYSTEMMODAL | MB_OK | MB_ICONEXCLAMATION);
#ifdef DISABLE
```

<details>
<summary>Additional use sites</summary>

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 963

	case 2:  /*hit ok, illegal name */
            AlertBox (vszBadFileName, szNewFileSpec, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
            break;

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 967

	case -1:  /*out of memory   */
            AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);
	    break;
         }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1011
     }
     if(CommDlgExtendedError())
     	 AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);


```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1097
	       {
               /* File is open so this must be system modal. */
		AlertBox (vszNotCalFile, (char *)NULL,
                MB_SYSTEMMODAL | MB_OK | MB_ICONEXCLAMATION);
               goto error0;
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1201
     MessageBeep(0);

     AlertBox (vszCannotReadFile, (char *)NULL,
      MB_SYSTEMMODAL | MB_OK | MB_ICONEXCLAMATION);

```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 573
     if (!SetTimer (vhwnd0, 1, 1000, (FARPROC)NULL))
        {
        AlertBox (vrgsz[IDS_NOTIMER], (char *)NULL,
                  MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);
        DestroyWindow(vhwnd0);
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 1060
    else iszErr = IDS_CANNOTPRINT;

    AlertBox (vrgsz[iszErr], PFileInPath (vszFileSpec),
	      MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
    }
```

```c
// File: WIN31/APPS/CALENDAR/CALREM.C, line 109
          {
          /* Error in date - put up message box. */
          AlertBox (vszBadDateRange,
           (char *)NULL, MB_APPLMODAL | MB_OK | MB_ICONASTERISK);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 136
          {
          /* Can't make it that big. */
          AlertBox (vszTooManyDates, (char *)NULL,
           MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
          return (FALSE);
```

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 152
               {
               /* Could not get the requested memory. */
               AlertBox (vszOutOfMemory, (char *)NULL,
                MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
               return (FALSE);
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 255
          {
          /* Tell the user the date is full. */
          AlertBox (vszDateIsFull, (char *)NULL,
           MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 564

               case EN_ERRSPACE:
                    AlertBox (vszOutOfMemory, (char *) NULL,
                     MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
                    break;
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 574
		    bRecurse = TRUE;
#endif
                    AlertBox (vszTextTruncated, (char *) NULL,
                     MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
                    InvalidateRect(vhwnd2C, (LPRECT)NULL, TRUE);
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 655

     /* Tell the user the bad news. */
     AlertBox (vszDateIsFull, vszTextTruncated,
      MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
     InvalidateRect(vhwnd2C, (LPRECT)NULL, TRUE);
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 310
BOOL PASCAL     cIsChLegal (int);
BOOL PASCAL     cFSearchSpec (char *);
int  PASCAL     AlertBox (char *, char *, WORD);
VOID PASCAL     ConvertUpperSz (char *);
VOID PASCAL     AddDefExt (LPSTR);
```

</details>

## Calls

- [MergeStrings](/functions/calendar/mergestrings) — `BOOL PASCAL far MergeStrings(szSrc, szMerge, szDst) char *szSrc; char *szMerge; char *szDst;`

## Related

- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) (`WIN31/APPS/CALENDAR/CALCMD2.C:28`)
- [FnPageSetup](/functions/calendar/fnpagesetup) (`WIN31/APPS/CALENDAR/CALCMD2.C:91`)
- [CheckMarginNums](/functions/calendar/checkmarginnums) (`WIN31/APPS/CALENDAR/CALCMD2.C:162`)
- [FnDate](/functions/calendar/fndate) (`WIN31/APPS/CALENDAR/CALCMD2.C:225`)
- [FnControls](/functions/calendar/fncontrols) (`WIN31/APPS/CALENDAR/CALCMD2.C:280`)
- [FnSpecialTime](/functions/calendar/fnspecialtime) (`WIN31/APPS/CALENDAR/CALCMD2.C:356`)
- [FnDaySettings](/functions/calendar/fndaysettings) (`WIN31/APPS/CALENDAR/CALCMD2.C:517`)
- [FnMarkDay](/functions/calendar/fnmarkday) (`WIN31/APPS/CALENDAR/CALCMD2.C:641`)
- [MergeStrings](/functions/calendar/mergestrings) (`WIN31/APPS/CALENDAR/CALCMD2.C:743`)
- [AddDefExt](/functions/calendar/adddefext) (`WIN31/APPS/CALENDAR/CALCMD2.C:795`)
- [CheckButtonEnable](/functions/calendar/checkbuttonenable) (`WIN31/APPS/CALENDAR/CALCMD2.C:815`)
- [FCheckSave](/functions/calendar/fchecksave) (`WIN31/APPS/CALENDAR/CALCMD2.C:833`)
- [RecordEdits](/functions/calendar/recordedits) (`WIN31/APPS/CALENDAR/CALCMD2.C:885`)
- [DateTimeAlert](/functions/calendar/datetimealert) (`WIN31/APPS/CALENDAR/CALCMD2.C:898`)
