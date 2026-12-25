---
title: "CompareFt function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 413–434. Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 413 to 434 in the calendar module of"
keywords: ["CompareFt", "CompareFt", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/compareft"
sidebar_label: "CompareFt"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CompareFt function reference \u00b7 WIN31-docs", "name": "CompareFt", "description": "Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 413\u2013434. Defined in WIN31/APPS/CALENDAR/CALMAIN.C lines 413 to 434 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/compareft", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CompareFt", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/compareft"}]}, {"@type": "SoftwareSourceCode", "name": "CompareFt", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L413-L434"}]}`}</script>
</Head>

# `CompareFt`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALMAIN.C, lines 413–434.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L413-L434) |
| Line range | 413–434 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `fe76032a75482c67…` |
| Symbol ID | `CompareFt-4274dc0f` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L417), lines 417–417

## Signature

```c
int FAR PASCAL CompareFt (pft1, pft2) FT *pft1; FT *pft2;
```

## Full definition

```c
int  FAR PASCAL CompareFt (pft1, pft2)
    FT   *pft1;
    FT   *pft2;
    {
    register FT *pft1Temp;
    register FT *pft2Temp;

    if ((pft1Temp = pft1) -> dt < (pft2Temp = pft2) -> dt)
         return (-1);

    if (pft1Temp -> dt > pft2Temp -> dt)
         return (1);

    /* DTs are equal, compare the TMs. */
    if (pft1Temp -> tm < pft2Temp -> tm)
         return (-1);

    if (pft1Temp -> tm > pft2Temp -> tm)
         return (1);

    return (0);
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `pft1` | Declared in the signature as `pft1`. No further role is stated in the source comments. |
| `pft2` | Declared in the signature as `pft2`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `int FAR PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `FAR`, `FAR`, `FAR`, `FAR`, `FAR`, `pft1`, `pft2`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L146) | 146 | call | confirmed |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L147) | 147 | call | confirmed |
| AlarmToggle | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L163) | 163 | call | confirmed |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L417) | 417 | call | confirmed |
| GetNextAlarm | [WIN31/APPS/CALENDAR/CALALARM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALALARM.C#L420) | 420 | call | confirmed |
| CalTimer | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L297) | 297 | call | confirmed |
| AlarmCheck | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L332) | 332 | call | confirmed |
| DeleteSpecial | [WIN31/APPS/CALENDAR/CALSPECL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALSPECL.C#L146) | 146 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L417) | 417 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 146
          {
          /* Setting an alarm. */
          if (CompareFt (&ftTemp, &vftAlarmNext) == -1
           && CompareFt (&ftTemp, &vftCur) > -1)
               {
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 147
          /* Setting an alarm. */
          if (CompareFt (&ftTemp, &vftAlarmNext) == -1
           && CompareFt (&ftTemp, &vftCur) > -1)
               {
               /* The alarm being set is less than the next armed alarm
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 163
          {
          /* Cancelling an alarm. */
          if (CompareFt (&ftTemp, &vftAlarmNext) == 0)
               {
               /* Cancelling the next armed alarm.  Need to arm the one
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 417
                    ftTemp.tm = pqr -> tm;

                    if (CompareFt (&ftTemp, &ftStart) != -1)
                         {
                         /* This ft is greater than or equal to ftStart. */
```

```c
// File: WIN31/APPS/CALENDAR/CALALARM.C, line 420
                         {
                         /* This ft is greater than or equal to ftStart. */
                         if (CompareFt (&ftTemp, &ftStop) != -1)
                              {
                              /* This ft is greater than or equal
```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 297
	  * Fix for Bug #6196 --SANKAR-- 11-14-89
	  */
         if (fAdjust && CompareFt (&vftCur, &ftPrev) != 0 
	      && vftAlarmNext.dt != DTNIL)
             {
```

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 332
     ftTemp = vftCur;
     AddMinsToFt (&ftTemp, vcMinEarlyRing);
     if (CompareFt (&ftTemp, &vftAlarmNext) > -1)
          {
          /* Sound the alarm if sound is enabled.  Give the first beep
```

```c
// File: WIN31/APPS/CALENDAR/CALSPECL.C, line 146

          ftTemp.tm = vtmSpecial;
          if (CompareFt (&ftTemp, &vftAlarmNext) == 0)
               {
               /* Cancelling the next armed alarm.  Need to arm the one
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 417
VOID FAR PASCAL AlarmCheck (VOID);
VOID FAR PASCAL AddMinsToFt (FT *, WORD);
int  FAR PASCAL CompareFt (FT *, FT *);


```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [WinMain](/functions/calendar/winmain) (`WIN31/APPS/CALENDAR/CALMAIN.C:20`)
- [FKeyFiltered](/functions/calendar/fkeyfiltered) (`WIN31/APPS/CALENDAR/CALMAIN.C:74`)
- [CalTimer](/functions/calendar/caltimer) (`WIN31/APPS/CALENDAR/CALMAIN.C:187`)
- [AlarmCheck](/functions/calendar/alarmcheck) (`WIN31/APPS/CALENDAR/CALMAIN.C:321`)
- [AddMinsToFt](/functions/calendar/addminstoft) (`WIN31/APPS/CALENDAR/CALMAIN.C:383`)
