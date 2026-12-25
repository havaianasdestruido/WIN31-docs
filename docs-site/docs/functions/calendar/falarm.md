---
title: "FAlarm function reference · WIN31-docs"
description: "FAlarm - return TRUE if the ln has an alarm set. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 28 to 44 in the calendar module of WIN31-docs."
keywords: ["FAlarm", "FAlarm", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/falarm"
sidebar_label: "FAlarm"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FAlarm function reference \u00b7 WIN31-docs", "name": "FAlarm", "description": "FAlarm - return TRUE if the ln has an alarm set. Defined in WIN31/APPS/CALENDAR/CALALARM.C lines 28 to 44 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/falarm", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FAlarm", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/falarm"}]}, {"@type": "SoftwareSourceCode", "name": "FAlarm", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L28-L44"}]}`}</script>
</Head>

# `FAlarm`

FAlarm - return TRUE if the ln has an alarm set.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L28-L44) |
| Line range | 28–44 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `c231088d426aca7d…` |
| Symbol ID | `FAlarm-f03da086` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L368), lines 368–368

## Signature

```c
BOOL PASCAL FAlarm (ln) int ln;
```

## Full definition

```c
BOOL PASCAL FAlarm (ln)

int  ln;

     {

     BOOL fAlarm;
     WORD otqr;

     fAlarm = FALSE;
     if ((otqr = vtld [ln].otqr) != OTQRNIL)
          {
          fAlarm = ((QR *)(PbTqrLock () + otqr)) -> fAlarm;
          DrUnlockCur ();
          }
     return (fAlarm);
     }
```

## Description

FAlarm - return TRUE if the ln has an alarm set. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `ln` | Declared as `ln`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `PASCAL`, `PASCAL`, `ln`.
- Calls detected in the body (see Calls section): `pbtqrlock`, `drunlockcur`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| InitMenuItems | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L757) | 757 | call | confirmed |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L77) | 77 | address | possible |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L109) | 109 | address | possible |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L110) | 110 | address | possible |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L138) | 138 | address | possible |
| DayPaint | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L175) | 175 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L159) | 159 | address | possible |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L368) | 368 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 757
	  {
	  mf1 = MF_ENABLED;
	  if (FAlarm (vlnCur))
	       mf2 = MF_CHECKED;
	  }
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 77
          */
          qrNew.cb = CBQRHEAD + 1;
          fAlarm = qrNew.fAlarm = TRUE;
          qrNew.fSpecial = FALSE;
          qrNew.tm = tm = vtld [ln].tm;
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 109
          /* There is a QR for this ln.  Toggle its alarm flag. */
          pqr = (QR *)(PbTqrLock () + otqr);
          fAlarm = pqr -> fAlarm = !pqr -> fAlarm;
          fEmpty = !fAlarm && !pqr -> fSpecial && pqr -> cb == CBQRHEAD + 1;
          DrUnlockCur ();
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 110
          pqr = (QR *)(PbTqrLock () + otqr);
          fAlarm = pqr -> fAlarm = !pqr -> fAlarm;
          fEmpty = !fAlarm && !pqr -> fSpecial && pqr -> cb == CBQRHEAD + 1;
          DrUnlockCur ();

```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 138
     DrUnlockCur ();
     FSearchTdd (dt, &itdd);
     (TddLock () + itdd) -> cAlarms += fAlarm ? 1 : -1;
     TddUnlock ();

```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 175
	  ycoText = YcoFromLn (ln);

	  if (FAlarm (ln))
	       DrawAlarmBell (hDC, ycoText);

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 159
     ((QR *)rgbQrBuf) -> cb = CBQRHEAD + cchqdNew + 1;

     if (cchqdNew != 0 || ((QR *)rgbQrBuf) -> fAlarm
      || ((QR *)rgbQrBuf) -> fSpecial)
          {
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 368

/* From calalarm.c : */
BOOL PASCAL     FAlarm (int);
VOID PASCAL     AlarmToggle (VOID);
VOID PASCAL far ProcessAlarms (VOID);
```

## Calls

- [DrUnlockCur](/functions/calendar/drunlockcur) — `VOID PASCAL DrUnlockCur ()`
- [PbTqrLock](/functions/calendar/pbtqrlock) — `BYTE * PASCAL PbTqrLock ()`

## Related

- [AlarmToggle](/functions/calendar/alarmtoggle) (`WIN31/APPS/CALENDAR/CALALARM.C:53`)
- [ProcessAlarms](/functions/calendar/processalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:181`)
- [FnAckAlarms](/functions/calendar/fnackalarms) (`WIN31/APPS/CALENDAR/CALALARM.C:269`)
- [GetNextAlarm](/functions/calendar/getnextalarm) (`WIN31/APPS/CALENDAR/CALALARM.C:324`)
- [IdrFree](/functions/calendar/idrfree) (`WIN31/APPS/CALENDAR/CALALARM.C:464`)
- [ReadTempDr](/functions/calendar/readtempdr) (`WIN31/APPS/CALENDAR/CALALARM.C:493`)
- [StartStopFlash](/functions/calendar/startstopflash) (`WIN31/APPS/CALENDAR/CALALARM.C:520`)
