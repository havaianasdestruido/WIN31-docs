---
title: "BltByte function reference · WIN31-docs"
description: "BltByte - Block transfer a range of bytes either up or down. Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 207 to 245 in the calendar module of WIN31-docs."
keywords: ["BltByte", "BltByte", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/bltbyte"
sidebar_label: "BltByte"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "BltByte function reference \u00b7 WIN31-docs", "name": "BltByte", "description": "BltByte - Block transfer a range of bytes either up or down. Defined in WIN31/APPS/CALENDAR/CALTDD.C lines 207 to 245 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/bltbyte", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "BltByte", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/bltbyte"}]}, {"@type": "SoftwareSourceCode", "name": "BltByte", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L207-L245"}]}`}</script>
</Head>

# `BltByte`

BltByte - Block transfer a range of bytes either up or down.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L207-L245) |
| Line range | 207–245 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `d951a07d0b38fb2c…` |
| Symbol ID | `BltByte-4e1455b8` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L331), lines 331–331

## Signature

```c
BYTE * PASCAL BltByte (pbSrc, pbDst, cb) BYTE *pbSrc; BYTE *pbDst; WORD cb;
```

## Full definition

```c
BYTE * PASCAL BltByte (pbSrc, pbDst, cb)

BYTE *pbSrc;
BYTE *pbDst;
WORD cb;

     {

     register BYTE *pbMax;

     pbMax = pbDst + cb;

     if (pbSrc >= pbDst)
          {
          /* Transferring down (from high to low addresses).
             Start at the beginning of the block and work
             towards higher addresses to avoid overwrite.
          */
          while (cb-- != 0)
               *pbDst++ = *pbSrc++;
          }
     else
	  {
          /* Transferring up (from low to high addresses).
             Start at the end of the block and work towards lower
             addresses to avoid overwrite.
          */
          pbSrc += cb;
          pbDst = pbMax;
          while (cb-- != 0)
               *--pbDst = *--pbSrc;
          }

     /* Return a pointer to the first byte following those moved to the
        destination.
     */
     return (pbMax);

     }
```

## Description

BltByte - Block transfer a range of bytes either up or down. */

### Parameters

| Parameter | Notes |
| --- | --- |
| `pbSrc` | Declared as `pbSrc`. See the source comment above. |
| `pbDst` | Declared as `pbDst`. See the source comment above. |
| `cb` | Declared as `cb`. See the source comment above. |

### Returns

Returns a value of the declared type `BYTE * PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `pbDst`, `cb`, `pbSrc`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| ScrollDownTld | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L289) | 289 | call | confirmed |
| ScrollUpTld | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L304) | 304 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L683) | 683 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L684) | 684 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L685) | 685 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L686) | 686 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L687) | 687 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L688) | 688 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L689) | 689 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L690) | 690 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1107) | 1107 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1117) | 1117 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1118) | 1118 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1119) | 1119 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1120) | 1120 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1121) | 1121 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1122) | 1122 | call | confirmed |
| FGrowTdd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L161) | 161 | call | confirmed |
| ShrinkTdd | [WIN31/APPS/CALENDAR/CALTDD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTDD.C#L186) | 186 | call | confirmed |
| StoreQd | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L143) | 143 | call | confirmed |
| DeleteQr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L216) | 216 | call | confirmed |
| FInsertQr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L248) | 248 | call | confirmed |
| FInsertQr | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L249) | 249 | call | confirmed |
| StoreNotes | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L394) | 394 | call | confirmed |
| StoreNotes | [WIN31/APPS/CALENDAR/CALTQR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALTQR.C#L400) | 400 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L331) | 331 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 289

     {
     BltByte ((BYTE *)vtld, (BYTE *)(vtld + cld),
      (WORD)((vcln - cld) * sizeof (LD)));
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 304

     {
     BltByte ((BYTE *)(vtld + cld), (BYTE *)vtld,
      (WORD)((vcln - cld) * sizeof (LD)));
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 683
          */
          FillBuf (bkBuf, CBBK, 0);
          pb = BltByte ((BYTE *)vrgbMagic,       (BYTE *)bkBuf, CBMAGIC);
          pb = BltByte ((BYTE *)&vcddUsed,       (BYTE *)pb, CBCDD);
          pb = BltByte ((BYTE *)&vcMinEarlyRing, (BYTE *)pb, CBMINEARLYRING);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 684
          FillBuf (bkBuf, CBBK, 0);
          pb = BltByte ((BYTE *)vrgbMagic,       (BYTE *)bkBuf, CBMAGIC);
          pb = BltByte ((BYTE *)&vcddUsed,       (BYTE *)pb, CBCDD);
          pb = BltByte ((BYTE *)&vcMinEarlyRing, (BYTE *)pb, CBMINEARLYRING);
          pb = BltByte ((BYTE *)&vfSound,        (BYTE *)pb, CBFSOUND);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 685
          pb = BltByte ((BYTE *)vrgbMagic,       (BYTE *)bkBuf, CBMAGIC);
          pb = BltByte ((BYTE *)&vcddUsed,       (BYTE *)pb, CBCDD);
          pb = BltByte ((BYTE *)&vcMinEarlyRing, (BYTE *)pb, CBMINEARLYRING);
          pb = BltByte ((BYTE *)&vfSound,        (BYTE *)pb, CBFSOUND);
          pb = BltByte ((BYTE *)&vmdInterval,    (BYTE *)pb, CBMDINTERVAL);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 686
          pb = BltByte ((BYTE *)&vcddUsed,       (BYTE *)pb, CBCDD);
          pb = BltByte ((BYTE *)&vcMinEarlyRing, (BYTE *)pb, CBMINEARLYRING);
          pb = BltByte ((BYTE *)&vfSound,        (BYTE *)pb, CBFSOUND);
          pb = BltByte ((BYTE *)&vmdInterval,    (BYTE *)pb, CBMDINTERVAL);
          pb = BltByte ((BYTE *)&vcMinInterval,  (BYTE *)pb, CBMININTERVAL);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 687
          pb = BltByte ((BYTE *)&vcMinEarlyRing, (BYTE *)pb, CBMINEARLYRING);
          pb = BltByte ((BYTE *)&vfSound,        (BYTE *)pb, CBFSOUND);
          pb = BltByte ((BYTE *)&vmdInterval,    (BYTE *)pb, CBMDINTERVAL);
          pb = BltByte ((BYTE *)&vcMinInterval,  (BYTE *)pb, CBMININTERVAL);
          pb = BltByte ((BYTE *)&vfHour24,       (BYTE *)pb, CBFHOUR24);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 688
          pb = BltByte ((BYTE *)&vfSound,        (BYTE *)pb, CBFSOUND);
          pb = BltByte ((BYTE *)&vmdInterval,    (BYTE *)pb, CBMDINTERVAL);
          pb = BltByte ((BYTE *)&vcMinInterval,  (BYTE *)pb, CBMININTERVAL);
          pb = BltByte ((BYTE *)&vfHour24,       (BYTE *)pb, CBFHOUR24);
          pb = BltByte ((BYTE *)&vtmStart,       (BYTE *)pb, CBTMSTART);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 689
          pb = BltByte ((BYTE *)&vmdInterval,    (BYTE *)pb, CBMDINTERVAL);
          pb = BltByte ((BYTE *)&vcMinInterval,  (BYTE *)pb, CBMININTERVAL);
          pb = BltByte ((BYTE *)&vfHour24,       (BYTE *)pb, CBFHOUR24);
          pb = BltByte ((BYTE *)&vtmStart,       (BYTE *)pb, CBTMSTART);

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 690
          pb = BltByte ((BYTE *)&vcMinInterval,  (BYTE *)pb, CBMININTERVAL);
          pb = BltByte ((BYTE *)&vfHour24,       (BYTE *)pb, CBFHOUR24);
          pb = BltByte ((BYTE *)&vtmStart,       (BYTE *)pb, CBTMSTART);

          /* Write the header into the first BK of the file. */
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1107
        CleanSlate had set it to 0 by calling InitTdd.
     */
     BltByte ((BYTE *)(bkBuf + OBCDD), (BYTE *)&cdd, CBCDD);
     if (!FGrowTdd (0, cdd))
          {
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1117

     /* Set up the rest of the items from the header. */
     BltByte ((BYTE *)(bkBuf + OBMINEARLYRING),(BYTE *)&vcMinEarlyRing,  CBMINEARLYRING);
     BltByte ((BYTE *)(bkBuf + OBFSOUND),      (BYTE *)&vfSound, CBFSOUND);
     BltByte ((BYTE *)(bkBuf + OBMDINTERVAL),  (BYTE *)&vmdInterval, CBMDINTERVAL);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1118
     /* Set up the rest of the items from the header. */
     BltByte ((BYTE *)(bkBuf + OBMINEARLYRING),(BYTE *)&vcMinEarlyRing,  CBMINEARLYRING);
     BltByte ((BYTE *)(bkBuf + OBFSOUND),      (BYTE *)&vfSound, CBFSOUND);
     BltByte ((BYTE *)(bkBuf + OBMDINTERVAL),  (BYTE *)&vmdInterval, CBMDINTERVAL);
     BltByte ((BYTE *)(bkBuf + OBMININTERVAL), (BYTE *)&vcMinInterval, CBMININTERVAL);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1119
     BltByte ((BYTE *)(bkBuf + OBMINEARLYRING),(BYTE *)&vcMinEarlyRing,  CBMINEARLYRING);
     BltByte ((BYTE *)(bkBuf + OBFSOUND),      (BYTE *)&vfSound, CBFSOUND);
     BltByte ((BYTE *)(bkBuf + OBMDINTERVAL),  (BYTE *)&vmdInterval, CBMDINTERVAL);
     BltByte ((BYTE *)(bkBuf + OBMININTERVAL), (BYTE *)&vcMinInterval, CBMININTERVAL);
     BltByte ((BYTE *)(bkBuf + OBFHOUR24),     (BYTE *)&vfHour24, CBFHOUR24);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1120
     BltByte ((BYTE *)(bkBuf + OBFSOUND),      (BYTE *)&vfSound, CBFSOUND);
     BltByte ((BYTE *)(bkBuf + OBMDINTERVAL),  (BYTE *)&vmdInterval, CBMDINTERVAL);
     BltByte ((BYTE *)(bkBuf + OBMININTERVAL), (BYTE *)&vcMinInterval, CBMININTERVAL);
     BltByte ((BYTE *)(bkBuf + OBFHOUR24),     (BYTE *)&vfHour24, CBFHOUR24);
     BltByte ((BYTE *)(bkBuf + OBTMSTART),     (BYTE *)&vtmStart, CBTMSTART);
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1121
     BltByte ((BYTE *)(bkBuf + OBMDINTERVAL),  (BYTE *)&vmdInterval, CBMDINTERVAL);
     BltByte ((BYTE *)(bkBuf + OBMININTERVAL), (BYTE *)&vcMinInterval, CBMININTERVAL);
     BltByte ((BYTE *)(bkBuf + OBFHOUR24),     (BYTE *)&vfHour24, CBFHOUR24);
     BltByte ((BYTE *)(bkBuf + OBTMSTART),     (BYTE *)&vtmStart, CBTMSTART);

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1122
     BltByte ((BYTE *)(bkBuf + OBMININTERVAL), (BYTE *)&vcMinInterval, CBMININTERVAL);
     BltByte ((BYTE *)(bkBuf + OBFHOUR24),     (BYTE *)&vfHour24, CBFHOUR24);
     BltByte ((BYTE *)(bkBuf + OBTMSTART),     (BYTE *)&vtmStart, CBTMSTART);

     /* Set format of time display according to vfHour24 */
```

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 161
     /* Block transfer up all DD at or beyond the insertion point. */
     pdd = TddLock () + itdd;
     BltByte ((BYTE *)pdd, (BYTE *)(pdd + cdd),
      (WORD)(sizeof (DD) * (vcddUsed - itdd)));
     TddUnlock ();
```

```c
// File: WIN31/APPS/CALENDAR/CALTDD.C, line 186

     /* Block transfer down all dd beyond the deletion point. */
     BltByte ((BYTE *)(pdd + cdd), (BYTE *)pdd,
      (WORD)(sizeof (DD) * (vcddUsed - (itdd + cdd))));

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 143
             new QR we're building.
          */
          BltByte (PbTqrLock () + otqr, rgbQrBuf, CBQRHEAD);
          DrUnlockCur ();

```

<details>
<summary>Additional use sites</summary>

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 216
     pbDst = (pbTqr = PbTqrFromPdr (pdr)) + otqr;
     pbSrc = pbDst + (cb = ((QR *)pbDst) -> cb);
     BltByte (pbSrc, pbDst, (WORD)(pbTqr + pdr -> cbTqr - pbSrc));
     pdr -> cbTqr -= cb;
     DrUnlockCur ();
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 248
          pbSrc = (pbTqr = PbTqrFromPdr (pdr)) + otqr;
          pbDst = pbSrc + cb;
          BltByte (pbSrc, pbDst, (WORD)(pbTqr + pdr -> cbTqr - pbSrc));
          BltByte ((BYTE *)(pqr), pbSrc, cb);
          pdr -> cbTqr += cb;
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 249
          pbDst = pbSrc + cb;
          BltByte (pbSrc, pbDst, (WORD)(pbTqr + pdr -> cbTqr - pbSrc));
          BltByte ((BYTE *)(pqr), pbSrc, cb);
          pdr -> cbTqr += cb;
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 394
             up or down.  Note that the same length case works OK too.
          */
          BltByte (PbTqrFromPdr (pdr), PbTqrFromPdr (pdr) + cbMore,
           pdr -> cbTqr);

```

```c
// File: WIN31/APPS/CALENDAR/CALTQR.C, line 400
             it is not in the DR if the old string was null.
          */
          BltByte ((BYTE *)szNew, (BYTE *)pdr + CBDRHEAD, cbNew);

          /* Set the new length. */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 331
BOOL PASCAL     FGrowTdd (int, int);
VOID PASCAL     ShrinkTdd (int, int);
BYTE * PASCAL   BltByte (BYTE *, BYTE *, WORD);
VOID PASCAL     DeleteEmptyDd (int);
DD   * PASCAL   TddLock (VOID);
```

</details>

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [InitTdd](/functions/calendar/inittdd) (`WIN31/APPS/CALENDAR/CALTDD.C:34`)
- [FSearchTdd](/functions/calendar/fsearchtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:48`)
- [FGrowTdd](/functions/calendar/fgrowtdd) (`WIN31/APPS/CALENDAR/CALTDD.C:122`)
- [ShrinkTdd](/functions/calendar/shrinktdd) (`WIN31/APPS/CALENDAR/CALTDD.C:172`)
- [DeleteEmptyDd](/functions/calendar/deleteemptydd) (`WIN31/APPS/CALENDAR/CALTDD.C:255`)
- [TddLock](/functions/calendar/tddlock) (`WIN31/APPS/CALENDAR/CALTDD.C:274`)
- [TddUnlock](/functions/calendar/tddunlock) (`WIN31/APPS/CALENDAR/CALTDD.C:283`)
