---
title: "_llseek function reference · WIN31-docs"
description: "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/CALFILE.C, lines Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 21 to 21 in the"
keywords: ["_llseek", "_llseek", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/llseek"
sidebar_label: "_llseek"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "_llseek function reference \u00b7 WIN31-docs", "name": "_llseek", "description": "Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/CALFILE.C, lines Defined in WIN31/APPS/CALENDAR/CALFILE.C lines 21 to 21 in the", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/llseek", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "_llseek", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/llseek"}]}, {"@type": "SoftwareSourceCode", "name": "_llseek", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L21"}]}`}</script>
</Head>

# `_llseek`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function prototype (no definition in this file) defined in WIN31/APPS/CALENDAR/CALFILE.C, lines 21–21.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L21) |
| Line range | 21–21 |
| Module | [calendar](/modules/calendar) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | None detected |
| Source hash (SHA-256) | `82dc8cf5f6d9a881…` |
| Symbol ID | `_llseek-aeebc33e` |

## Signature

```c
PASCAL _llseek( int, long, int )
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
PASCAL _llseek( int, long, int );
```

## Description

No descriptive comment precedes this function prototype (no definition in this file) in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `int` | Unnamed parameter declared as `int`. |
| `long` | Unnamed parameter declared as `long`. |

### Returns

Prototype only: the return type comes from the declaration; see the linked definition page if one exists in this documentation set.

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

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L21) | 21 | call | confirmed |
| FWriteDrToFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L211) | 211 | call | confirmed |
| FReadDrFromFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L268) | 268 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L673) | 673 | call | confirmed |
| FWriteHeader | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L693) | 693 | call | confirmed |
| LoadCal | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1085) | 1085 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 21

#include "cal.h"
LONG  far PASCAL _llseek( int, long, int );


```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 211
          */
          cbTransfer = CBBK * cbkTransfer;
          fOk = _llseek (FileHandle, (LONG)mylmul(CBBK, *pobkEOD), 0) != -1
                       && FWriteFile (FileHandle, (BYTE *)pdr, cbTransfer);

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 268
      */

     if (_llseek (FileHandle = hFile [idFile], (LONG)mylmul(CBBK, obk), 0) == -1
          || _lread (FileHandle, (LPSTR)pdr, CBDRHEAD) != CBDRHEAD)
          {
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 673
     */
     fOk=FReopenFile(IDFILENEW, OF_REOPEN | OF_PROMPT | OF_CANCEL | OF_READWRITE)
          && _llseek (FileHandle = hFile [IDFILENEW], (LONG)CBBK, 0) != -1
          && FWriteFile (FileHandle, (BYTE *)pddFirst, (WORD)(vcddUsed * sizeof (DD)));

```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 693

          /* Write the header into the first BK of the file. */
          fOk = _llseek (FileHandle, (LONG)0, 0) != -1
           && FWriteFile (FileHandle, bkBuf, CBBK);
          }
```

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1085
     hFile[IDFILEORIGINAL] = FileHandle;

     if (!(fOk = _llseek (FileHandle, (LONG)0, 0) != -1
            && _lread (FileHandle, bkBuf, CBBK) == CBBK))
        goto error1;
```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [CreateChangeFile](/functions/calendar/createchangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:26`)
- [DeleteChangeFile](/functions/calendar/deletechangefile) (`WIN31/APPS/CALENDAR/CALFILE.C:51`)
- [FCreateTempFile](/functions/calendar/fcreatetempfile) (`WIN31/APPS/CALENDAR/CALFILE.C:66`)
- [FFreeUpDr](/functions/calendar/ffreeupdr) (`WIN31/APPS/CALENDAR/CALFILE.C:106`)
- [FWriteDrToFile](/functions/calendar/fwritedrtofile) (`WIN31/APPS/CALENDAR/CALFILE.C:167`)
- [FReadDrFromFile](/functions/calendar/freaddrfromfile) (`WIN31/APPS/CALENDAR/CALFILE.C:233`)
- [FGetDateDr](/functions/calendar/fgetdatedr) (`WIN31/APPS/CALENDAR/CALFILE.C:288`)
