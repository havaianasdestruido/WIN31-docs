---
title: "BASED_ON_LP (KERNEL)"
description: "BASED_ON_LP (function in WIN31/CORE/KERNEL/UP.C, line 1595) performs a specific step of the subsystem it belongs to. It calls BASED_ON_LP() and…"
keywords:
  - "BASED_ON_LP"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/based-on-lp-41229700"
sidebar_label: "BASED_ON_LP"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"BASED_ON_LP (function in WIN31/CORE/KERNEL/UP.C, line 1595) performs a specific step of the subsystem it belongs to. It calls BASED_ON_LP() and\\u2026\",\"headline\":\"BASED_ON_LP (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"BASED_ON_LP, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/based-on-lp-41229700\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/based-on-lp-41229700\",\"name\":\"BASED_ON_LP\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"BASED_ON_LP\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# BASED_ON_LP

BASED_ON_LP (function in WIN31/CORE/KERNEL/UP.C, line 1595) performs a specific step of the subsystem it belongs to. It calls BASED_ON_LP() and CIsDBCSLeadByte().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/UP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/UP.C#L1595) |
| Lines | 1595-1675 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter |

## Signature

```c
char BASED_ON_LP(Buffer) *psrc;
```
## Full definition

```c
	char	BASED_ON_LP(Buffer) *psrc;
	char	BASED_ON_LP(Buffer) *pdst;
	char	BASED_ON_LP(Buffer) *LastValid;
	char	nextc;

        Buffer = pProInfo->lpBuffer;
	psrc = pdst = (char BASED_ON_LP(Buffer)*)(WORD)(DWORD)Buffer;

	if ( WinFlags & WF_PMODE )
		fKeepComments = 1;

	if ( fKeepComments )
		pProInfo->ProFlags |= PROCOMMENTS;

	while ( Count ) {
			/* Strip leading spaces and tabs */
		nextc = *psrc;
		if ( nextc == SPACE || nextc == TAB ) {
/* TAB or SPACE never in lead byte of DBCS, so loop is safe */
			Count--;
			psrc++;
			continue;
		}

			/* Process non-blanks */
		LastValid = pdst;
		do {
			nextc = *psrc++;
			Count--;
				/* Strip comments if real mode and not writing */
			if ( nextc == ';' && !fKeepComments ) {
				while ( Count && nextc != LINEFEED ) {
/* LINEFEED never in lead byte of DBCS, so loop is safe */
					nextc = *psrc++;
					Count--;
				}
				break;
			}
				/* Copy this character */
			*pdst++ = nextc;
#ifdef	DBCS
			if ( Count && CIsDBCSLeadByte(nextc) ) {
				*pdst++ = *psrc++;
				Count--;
			}
#endif
			if ( nextc ==  '=' ) {
					/* Skip preceeding spaces and tabs */
				pdst = LastValid;
					/* New home for the '=' */
				*pdst++ = nextc;
					/* Skip spaces and tabs again */
				while ( Count ) {
					nextc = *psrc;
					if ( nextc != SPACE && nextc != TAB )
						break;
					Count--;
					psrc++;
				}
					/* Copy remainder of line */
				while ( Count ) {
					Count--;
/* LINEFEED never in lead byte of DBCS, so loop is safe */
					if ( (*pdst++ = *psrc++) == LINEFEED )
						break;
				}
				break;
			}

				/* End of file or line? */
			if ( Count == 0 || nextc == LINEFEED )
				break;

				/* Strip trailing spaces */
			if ( nextc == SPACE || nextc == TAB )
				continue;

			LastValid = pdst;
		} while ( Count );
			/* Here if end of line or file */
	}
```
## Description

- **Inferred from the code:** the definition spans lines 1595-1675 (81 lines) and contains 16 branch keywords and 6 loop constructs.
- Calls, with the line numbers where the call appears: BASED_ON_LP (line 1595), BASED_ON_LP (line 1596), BASED_ON_LP (line 1597), BASED_ON_LP (line 1601), CIsDBCSLeadByte (line 1636).
- Reads global state: WinFlags.

### Parameters

This definition takes no parameters.

### Returns

No `return` statement carrying a value was found in the definition (**Inferred:** the function falls through, or the exit paths use assembly that this pass does not evaluate).

### Side effects

- Performs 12 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 16 branch keywords and 6 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [BASED_ON_LP](/functions/win31-core-kernel/based-on-lp-de82cc6c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1595 | call | confirmed |
| [BASED_ON_LP](/functions/win31-core-kernel/based-on-lp-de82cc6c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1596 | call | confirmed |
| [BASED_ON_LP](/functions/win31-core-kernel/based-on-lp-de82cc6c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1597 | call | confirmed |
| [BASED_ON_LP](/functions/win31-core-kernel/based-on-lp-de82cc6c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1601 | call | confirmed |
| [CIsDBCSLeadByte](/functions/win31-core-kernel/cisdbcsleadbyte-ecaafde2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1636 | call | confirmed |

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
