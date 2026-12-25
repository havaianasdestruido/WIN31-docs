---
title: "DeleteKey (KERNEL)"
description: "Delete a keyname from the buffer Parameters: lp pointer to keyname returned by FindKey pProInfo pointer to INI file info Returns: nothing"
keywords:
  - "DeleteKey"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/deletekey-607dbe41"
sidebar_label: "DeleteKey"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Delete a keyname from the buffer Parameters: lp pointer to keyname returned by FindKey pProInfo pointer to INI file info Returns: nothing\",\"headline\":\"DeleteKey (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DeleteKey, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/deletekey-607dbe41\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/deletekey-607dbe41\",\"name\":\"DeleteKey\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DeleteKey\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DeleteKey

Delete a keyname from the buffer Parameters: lp pointer to keyname returned by FindKey pProInfo pointer to INI file info Returns: nothing

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/UP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/UP.C#L2241) |
| Lines | 2241-2265 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | heuristic |

## Signature

```c
DeleteKey(lp, pProInfo)
```
## Full definition

```c
DeleteKey(lp, pProInfo)
LPSTR	lp;
PROINFO *pProInfo;
{
	int	nRemoved;
	char BASED_ON_LP(lp) *KeyEnd;

	_asm {
		cld
		les	di, lp
	BackToStart:
		dec	di		; Skip backwards to start of the line
		cmp	es:[di], LINEFEED
		jne	BackToStart
		inc	di
		mov	word ptr lp, di	; Save start of the line

		mov	cx, -1
		mov	al, LINEFEED
		repne	scasb		; Scan to end of the line
		sub	di, word ptr lp
		mov	nRemoved, di	; Length of line
	}
	MakeRoom(lp, -nRemoved, &pProInfo->BufferLen);
}
```
## Description

- Source comment: Delete a keyname from the buffer Parameters: lp			pointer to keyname returned by FindKey pProInfo		pointer to INI file info Returns: nothing
- **Inferred from the code:** the definition spans lines 2241-2265 (25 lines) and contains 0 branch keywords and 0 loop constructs.
- Calls, with the line numbers where the call appears: BASED_ON_LP (line 2246), MakeRoom (line 2264).
- Contains inline assembly, which is listed with the definition.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lp` | `LPSTR` | **Inferred:** used 6 times in the body; forwarded to BASED_ON_LP(). |
| `pProInfo` | `PROINFO *` | **Inferred:** used 2 times in the body; forwarded to MakeRoom(). |

### Returns

No `return` statement carrying a value was found in the definition (**Inferred:** the function falls through, or the exit paths use assembly that this pass does not evaluate).

### Side effects

- No writes to indexed globals and no allocation calls were detected in the body (**Inferred**).

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

Straight-line code: no branch or loop keywords in the body (O(1)).

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1997 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1997

	case REMOVEKEY:
		DeleteKey((LPSTR)bp, pProInfo);
		break;
	}
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [BASED_ON_LP](/functions/win31-core-kernel/based-on-lp-de82cc6c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2246 | call | confirmed |
| [MakeRoom](/functions/win31-core-kernel/makeroom-e28de230) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2264 | call | confirmed |

## Related functions

- [IGetProfileInt](/functions/win31-core-kernel/igetprofileint-22cccf54) — WIN31/CORE/KERNEL/UP.C
- [IGetPrivateProfileInt](/functions/win31-core-kernel/igetprivateprofileint-fc274bfd) — WIN31/CORE/KERNEL/UP.C
- [IGetProfileString](/functions/win31-core-kernel/igetprofilestring-d6986562) — WIN31/CORE/KERNEL/UP.C
- [IGetPrivateProfileString](/functions/win31-core-kernel/igetprivateprofilestring-23b5357b) — WIN31/CORE/KERNEL/UP.C
- [IWriteProfileString](/functions/win31-core-kernel/iwriteprofilestring-aeff3a59) — WIN31/CORE/KERNEL/UP.C
- [IWritePrivateProfileString](/functions/win31-core-kernel/iwriteprivateprofilestring-d93c1175) — WIN31/CORE/KERNEL/UP.C
- [FlushDirtyFile](/functions/win31-core-kernel/flushdirtyfile-3aafabc2) — WIN31/CORE/KERNEL/UP.C
- [SetPrivateProInfo](/functions/win31-core-kernel/setprivateproinfo-5c39e97c) — WIN31/CORE/KERNEL/UP.C
- [GetInt](/functions/win31-core-kernel/getint-8d74b287) — WIN31/CORE/KERNEL/UP.C
- [GetString](/functions/win31-core-kernel/getstring-3886809a) — WIN31/CORE/KERNEL/UP.C
- [GetSection](/functions/win31-core-kernel/getsection-0a3e4aa3) — WIN31/CORE/KERNEL/UP.C
- [buffer](/functions/win31-core-kernel/buffer-e59f4b0b) — WIN31/CORE/KERNEL/UP.C
- [FindString](/functions/win31-core-kernel/findstring-f12ada68) — WIN31/CORE/KERNEL/UP.C
- [FindSection](/functions/win31-core-kernel/findsection-e8a0bd87) — WIN31/CORE/KERNEL/UP.C
- [FindKey](/functions/win31-core-kernel/findkey-a89567ce) — WIN31/CORE/KERNEL/UP.C
- [MyStrlen](/functions/win31-core-kernel/mystrlen-a64d733e) — WIN31/CORE/KERNEL/UP.C

There are 19 more functions in [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
