---
title: "LZDecode (KERNEL)"
description: "LZDecode (function in WIN31/CORE/KERNEL/LZEXP.C, line 67) performs a specific step of the subsystem it belongs to. Signature, definition, callers and call…"
keywords:
  - "LZDecode"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/lzdecode-32fa09a7"
sidebar_label: "LZDecode"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LZDecode (function in WIN31/CORE/KERNEL/LZEXP.C, line 67) performs a specific step of the subsystem it belongs to. Signature, definition, callers and call\\u2026\",\"headline\":\"LZDecode (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LZDecode, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lzdecode-32fa09a7\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lzdecode-32fa09a7\",\"name\":\"LZDecode\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LZDecode\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LZDecode

LZDecode (function in WIN31/CORE/KERNEL/LZEXP.C, line 67) performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/LZEXP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LZEXP.C#L67) |
| Lines | 67-172 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
DWORD FAR API LZDecode(WORD selDst, WORD selSrc, LPSTR lpBuf) {
```
## Full definition

```c
DWORD FAR API
LZDecode(WORD selDst, WORD selSrc, LPSTR lpBuf) {

   int i,
       cb,                          // number of bytes to unpack
       f;                           // holds ReadByte() return values
   int oStart;                      // buffer offset for unpacking
   BYTE byte1, byte2;               // input byte holders
   unsigned uFlags;		    // LZ decoding description byte
   int iCurRingBufPos;		    // ring buffer offset
   int cbMaxMatchLen;
   LPSTR rgbyteRingBuf;
   HANDLE hRingBuf;
   LPCOMPHEAD lpHead;
   DWORD cblOutSize, cbSrc;
   char _based((_segment)selDst) *pDst = NULL;
   char _based((_segment)selSrc) *pSrc = NULL;
   struct COMPHEAD _based((_segment)selSrc) *pHead = NULL;

   pSrc += sizeof(struct COMPHEAD);

   cblOutSize = 0;
   cbSrc = pHead->cbSize;
   cbMaxMatchLen = LZ_MAX_MATCH_LEN;

   // Make sure we know how to expand this object

   if (pHead->Sig != CMP_SIG || pHead->Method != CMP_LZ)
       return(0);

   // Set up a fresh buffer state.
   if (lpBuf) {
	hRingBuf = NULL;
	rgbyteRingBuf = lpBuf;
   } else {
	if (!(hRingBuf = GlobalAlloc(GMEM_MOVEABLE,MAX_RING_BUF_LEN)))
	    return(0);
	rgbyteRingBuf = GlobalLock(hRingBuf);
   }

   // Initialize ring buffer.
   for (i = 0; i < RING_BUF_LEN - cbMaxMatchLen; i++)
       rgbyteRingBuf[i] = BUF_CLEAR_BYTE;

   // Initialize decoding globals.
   uFlags = 0U;
   iCurRingBufPos = RING_BUF_LEN - cbMaxMatchLen;

   f = ReadByte(byte1);

   // Decode one encoded unit at a time.
   FOREVER
   {
      if (f == END_OF_INPUT)  // EOF reached
         break;

      // High order byte counts the number of bits used in the low order
      // byte.
      if (((uFlags >>= 1) & 0x100) == 0)
      {
         // Set bit mask describing the next 8 bytes.
         uFlags = ((unsigned)byte1) | 0xff00;

         if ((f = ReadByte(byte1)) != TRUE)
	    break;
      }

      if (uFlags & 1)
      {
         // Just store the literal byte in the buffer.
	 WriteByte(byte1);

         rgbyteRingBuf[iCurRingBufPos++] = byte1;
         iCurRingBufPos &= RING_BUF_LEN - 1;
      }
      else
      {
         // Extract the offset and count to copy from the ring buffer.
         if ((f = ReadByte(byte2)) != TRUE)
	    break;

         cb = (int)byte2;
         oStart = (cb & 0xf0) << 4 | (int)byte1;
         cb = (cb & 0x0f) + MAX_LITERAL_LEN;

         for (i = 0; i <= cb; i++)
         {
            byte1 = rgbyteRingBuf[(oStart + i) & (RING_BUF_LEN - 1)];

	    WriteByte(byte1);

            rgbyteRingBuf[iCurRingBufPos++] = byte1;
            iCurRingBufPos &= RING_BUF_LEN - 1;
         }
      }

      f = ReadByte(byte1);
   }

   if (hRingBuf) {
      GlobalUnlock(hRingBuf);
      GlobalFree(hRingBuf);
   }

   return(cblOutSize);
}
```
## Description

- **Inferred from the code:** the definition spans lines 67-172 (106 lines) and contains 11 branch keywords and 2 loop constructs.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `(0)`, `(cblOutSize)`.

### Side effects

- Performs 27 assignment expressions, some of which may write through pointers or into structures.
- Requests memory through GlobalAlloc.
- Releases memory through GlobalFree, GlobalUnlock.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

Allocates with GlobalAlloc and frees with GlobalFree, GlobalUnlock; ownership of the handle passes to the caller.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 11 branch keywords and 2 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 42 | import | confirmed |
| [SegLoad](/functions/win31-core-kernel/segload-918fd39e) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 947 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 34 | import | confirmed |
| [ResAlloc](/functions/win31-core-kernel/resalloc-32fda479) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 250 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/ROM.ASM](/files/win31-core-kernel/rom-asm-f4cfbaa2) | 31 | import | confirmed |
| [ROMInit](/functions/win31-core-kernel/rominit-7bb9cabb) | [WIN31/CORE/KERNEL/ROM.ASM](/files/win31-core-kernel/rom-asm-f4cfbaa2) | 166 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 42
externFP IFreeSelector
externNP CloneROMSelector
externFP LZDecode
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 947
	call	get_rover_2

	cCall	LZDecode,<es,bx,si,si>
	mov	di,ax
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 34

if ROM
externFP LZDecode
externFP FindROMModule
externNP SetROMOwner
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 250
	jz	not_rom_comp
	xor	si,si
	cCall	LZDecode,<ax,fh,si,si>		; ax=dest, fh=src
	or	ax,ax
	jz	rafail2
```

```nasm
; File: WIN31/CORE/KERNEL/ROM.ASM, line 31
;------------------------------------------------------------------------

externFP LZDecode

;------------------------------------------------------------------------
```

```nasm
; File: WIN31/CORE/KERNEL/ROM.ASM, line 166
					;  buffer < 2000 bytes
	push	es
	cCall	LZDecode,<bx,si,bx,dx>	; uncompress our DS
	pop	es
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |

## Related functions

No other function shares this file.

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
