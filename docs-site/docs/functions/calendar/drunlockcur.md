---
title: "DrUnlockCur function reference · WIN31-docs"
description: "DrUnlockCur - Unlock the current DR. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 294 to 300 in the calendar module of WIN31-docs."
keywords: ["DrUnlockCur", "DrUnlockCur", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/drunlockcur"
sidebar_label: "DrUnlockCur"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "DrUnlockCur function reference \u00b7 WIN31-docs", "name": "DrUnlockCur", "description": "DrUnlockCur - Unlock the current DR. Defined in WIN31/APPS/CALENDAR/CALTQR.C lines 294 to 300 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drunlockcur", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "DrUnlockCur", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/drunlockcur"}]}, {"@type": "SoftwareSourceCode", "name": "DrUnlockCur", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L294-L300"}]}`}</script>
</Head>

# `DrUnlockCur`

DrUnlockCur - Unlock the current DR.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L294-L300) |
| Line range | 294–300 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `fcc6168b1c0f5cf1…` |
| Symbol ID | `DrUnlockCur-154ad086` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L275), lines 275–275

## Signature

```c
VOID PASCAL DrUnlockCur ()
```

## Full definition

```c
VOID PASCAL DrUnlockCur ()

     {

     DrUnlock (vidrCur);

     }
```

## Description

DrUnlockCur - Unlock the current DR. */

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
- Calls detected in the body (see Calls section): `drunlock`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L41) | 41 | call | confirmed |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L111) | 111 | call | confirmed |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L136) | 136 | call | confirmed |
| DayPaint | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L229) | 229 | call | confirmed |
| FGetNextLd | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L327) | 327 | call | confirmed |
| FGetPrevLd | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L356) | 356 | call | confirmed |
| SetQdEc | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L757) | 757 | call | confirmed |
| MapTmAndItm | [WIN31/APPS/CALENDAR/CALDAY2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY2.C#L203) | 203 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L131) | 131 | call | confirmed |
| SpecialTimeFin | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L180) | 180 | call | confirmed |
| FSearchTqr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L75) | 75 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L117) | 117 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L126) | 126 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L144) | 144 | call | confirmed |
| DeleteQr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L218) | 218 | call | confirmed |
| FInsertQr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L259) | 259 | call | confirmed |
| StoreNotes | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L409) | 409 | call | confirmed |
| SetNotesEc | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L431) | 431 | call | confirmed |
| EcNotification | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L516) | 516 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L275) | 275 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 41
          {
          fAlarm = ((QR *)(PbTqrLock () + otqr)) -> fAlarm;
          DrUnlockCur ();
          }
     return (fAlarm);
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 111
          fAlarm = pqr -> fAlarm = !pqr -> fAlarm;
          fEmpty = !fAlarm && !pqr -> fSpecial && pqr -> cb == CBQRHEAD + 1;
          DrUnlockCur ();

          if (fEmpty)
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 136
     (pdr = PdrLockCur ()) -> fDirty = vfDirty = TRUE;
     dt = pdr -> dt;
     DrUnlockCur ();
     FSearchTdd (dt, &itdd);
     (TddLock () + itdd) -> cAlarms += fAlarm ? 1 : -1;
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 229
	       }
	  }
     DrUnlockCur ();
     }

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 327
     if (votqrNext != (pdr = PdrLockCur ()) -> cbTqr)
	  tmFromTqr = ((QR *)(PbTqrFromPdr (pdr) + votqrNext)) -> tm;
     DrUnlockCur ();

     if ((tm = min (tmFromTqr, TmNextRegular (tm))) == TMNILHIGH)
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 356
	  {
	  tmFromTqr = ((QR *)(PbTqrLock () + votqrPrev)) -> tm;
	  DrUnlockCur ();
	  }

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 757
     /*SendMessage (vhwnd3, WM_SETREDRAW, TRUE, 0L);
     ValidateRect (vhwnd3, (LPRECT)NULL);*/
     DrUnlockCur ();

     /* If not in the notes area, give the focus to the appointment
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY2.C, line 203
          }

     DrUnlockCur ();

     /* Pass back the mapped value to the caller. */
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 131
      -> fAlarm;
     ftTemp.dt = pdr -> dt;
     DrUnlockCur ();

     /* Delete the QR for the special time. */
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 180
     /* Mark the DR and the file as dirty. */
     PdrLockCur () -> fDirty = vfDirty = TRUE;
     DrUnlockCur ();

     /* Fill the tld, using the special time as the starting time.
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 75
          votqrPrev = pbPrev - pbFirst;

     DrUnlockCur ();
     return (fFound);
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 117
     fSame = cchqdOld == cchqdNew
      && lstrcmp ((LPSTR)szqdOld, (LPSTR)(rgbQrBuf + CBQRHEAD)) == 0;
     DrUnlockCur ();
     if (fSame)
          {
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 126
     /* The QD has changed, so mark the DR and the file dirty. */
     PdrLockCur () -> fDirty = vfDirty = TRUE;
     DrUnlockCur ();

     if (otqr == OTQRNIL)
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 144
          */
          BltByte (PbTqrLock () + otqr, rgbQrBuf, CBQRHEAD);
          DrUnlockCur ();

          /* Delete the old QR. */
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 218
     BltByte (pbSrc, pbDst, (WORD)(pbTqr + pdr -> cbTqr - pbSrc));
     pdr -> cbTqr -= cb;
     DrUnlockCur ();

     }
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 259
          }

     DrUnlockCur ();
     return (fOk);

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 409
          }

     DrUnlockCur ();

     /* Remove soft line breaks. */
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 431
          szNotes = (char *)((BYTE *)pdr + CBDRHEAD);
     SetEcText(vhwnd2C, szNotes);
     DrUnlockCur ();

     /* Length of text in edit ctl will probably be different than cbNotes
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 516
                               ((QR *)(PbTqrFromPdr (pdr) + otqr)) -> cb;
                              }
                         DrUnlockCur ();

                         /* Don't allow vcbEcTextMax to be negative (which
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 275
BYTE * PASCAL   PbTqrLock (VOID);
DR   * PASCAL   PdrLockCur (VOID);
VOID PASCAL     DrUnlockCur (VOID);
DR   * PASCAL   PdrLock (int);
VOID PASCAL     DrUnlock (int);
```

## Calls

- [DrUnlock](/functions/calendar/drunlock) — `VOID PASCAL DrUnlock (idr) int idr;`

## Related

- [FSearchTqr](/functions/calendar/fsearchtqr) (`WIN31/APPS/CALENDAR/CALTQR.C:29`)
- [StoreQd](/functions/calendar/storeqd) (`WIN31/APPS/CALENDAR/CALTQR.C:86`)
- [AdjustOtqr](/functions/calendar/adjustotqr) (`WIN31/APPS/CALENDAR/CALTQR.C:185`)
- [DeleteQr](/functions/calendar/deleteqr) (`WIN31/APPS/CALENDAR/CALTQR.C:201`)
- [FInsertQr](/functions/calendar/finsertqr) (`WIN31/APPS/CALENDAR/CALTQR.C:225`)
- [PbTqrLock](/functions/calendar/pbtqrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:269`)
- [PdrLockCur](/functions/calendar/pdrlockcur) (`WIN31/APPS/CALENDAR/CALTQR.C:283`)
- [PdrLock](/functions/calendar/pdrlock) (`WIN31/APPS/CALENDAR/CALTQR.C:305`)
- [DrUnlock](/functions/calendar/drunlock) (`WIN31/APPS/CALENDAR/CALTQR.C:316`)
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) (`WIN31/APPS/CALENDAR/CALTQR.C:329`)
- [StoreNotes](/functions/calendar/storenotes) (`WIN31/APPS/CALENDAR/CALTQR.C:343`)
- [SetNotesEc](/functions/calendar/setnotesec) (`WIN31/APPS/CALENDAR/CALTQR.C:420`)
- [EcNotification](/functions/calendar/ecnotification) (`WIN31/APPS/CALENDAR/CALTQR.C:476`)
- [PruneEcText](/functions/calendar/pruneectext) (`WIN31/APPS/CALENDAR/CALTQR.C:609`)
