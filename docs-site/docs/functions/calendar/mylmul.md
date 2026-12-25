---
title: "mylmul function reference · WIN31-docs"
description: "little routine to allow to unsigned ints to be multiplied into a long. Defined in WIN31/APPS/CALENDAR/CALDT.ASM lines 74 to 81 in the calendar module of"
keywords: ["mylmul", "mylmul", "calendar", "Assembly (MASM)", "WIN31-docs", "API reference"]
slug: "/functions/calendar/mylmul"
sidebar_label: "mylmul"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "mylmul function reference \u00b7 WIN31-docs", "name": "mylmul", "description": "little routine to allow to unsigned ints to be multiplied into a long. Defined in WIN31/APPS/CALENDAR/CALDT.ASM lines 74 to 81 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/mylmul", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "mylmul", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/mylmul"}]}, {"@type": "SoftwareSourceCode", "name": "mylmul", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "Assembly (MASM)", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDT.ASM#L74-L81"}]}`}</script>
</Head>

# `mylmul`

little routine to allow to unsigned ints to be multiplied into a long.

## Metadata

| Field | Value |
| --- | --- |
| Language | Assembly (MASM) |
| File | [WIN31/APPS/CALENDAR/CALDT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDT.ASM#L74-L81) |
| Line range | 74–81 |
| Module | [calendar](/modules/calendar) |
| Linkage | public |
| Kind | asm-proc |
| Build conditions | None detected |
| Source hash (SHA-256) | `4a9776178c979cfd…` |
| Symbol ID | `mylmul-4c5c496b` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L425), lines 425–425

## Signature

```nasm
mylmul cProc <PUBLIC,FAR>
```

## Full definition

```nasm
cProc mylmul,<PUBLIC,FAR>
    parmW   int1
    parmW   int2
cBegin
    mov     ax,int1
    mov     dx,int2
    mul     dx
cEnd
```

_Dialect note: this is MASM syntax; highlighted with the closest available Prism grammar (NASM)._

## Description

little routine to allow to unsigned ints to be multiplied into a long. 26-Oct-1987. davidhab.

### Parameters

| Parameter | Notes |
| --- | --- |
| `int1` | Declared as `parmW int1`. See the source comment above. |
| `int2` | Declared as `parmW int2`. See the source comment above. |

### Returns

No value is returned (the declaration has no non-void return type).

### Side effects

See registers/interrupts noted above; no other side effects are stated in the source comments.

### Memory ownership

Not stated in the source comments.

### Thread safety

Not stated in the source comments.

### Interrupt safety

Not stated in the source comments.

### Complexity

Not stated in the source comments.

### Assembly particulars

- Registers referenced in the body: `ax`, `dx`.
- Declared signature line: `mylmul cProc \<PUBLIC,FAR\>` (calling-convention flags, if any, are those written there).
- Stack effect beyond any `ret N` visible in the full definition above is not stated in the source.

- Behaviour summary is taken from the comment block preceding the definition in the source.
- Assembly particulars are read from the body below (registers referenced, public linkage, stack effect).
- Registers referenced in the body: `ax`, `dx`.
- No immediate stack adjustment (`ret N`) is visible in the body.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FWriteDrToFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L211) | 211 | call | confirmed |
| FReadDrFromFile | [WIN31/APPS/CALENDAR/CALFILE.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE.C#L268) | 268 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L425) | 425 | call | confirmed |

## Usage examples

```nasm
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 211
          */
          cbTransfer = CBBK * cbkTransfer;
          fOk = _llseek (FileHandle, (LONG)mylmul(CBBK, *pobkEOD), 0) != -1
                       && FWriteFile (FileHandle, (BYTE *)pdr, cbTransfer);

```

```nasm
// File: WIN31/APPS/CALENDAR/CALFILE.C, line 268
      */

     if (_llseek (FileHandle = hFile [idFile], (LONG)mylmul(CBBK, obk), 0) == -1
          || _lread (FileHandle, (LPSTR)pdr, CBDRHEAD) != CBDRHEAD)
          {
```

```nasm
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 425
BOOL PASCAL     FDosRename (char *, char *);
int  PASCAL     GetCurDrive (VOID);
LONG PASCAL far mylmul(int, int);


```

## Calls

No calls to documented-scope functions were detected in this body.

## Related

- [ReadClock](/functions/calendar/readclock) (`WIN31/APPS/CALENDAR/CALDT.ASM:33`)
