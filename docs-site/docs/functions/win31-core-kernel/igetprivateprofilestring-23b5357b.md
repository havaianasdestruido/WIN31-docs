---
title: "IGetPrivateProfileString (KERNEL)"
description: "IGetPrivateProfileString (function in WIN31/CORE/KERNEL/UP.C, line 245) retrieves a value. It calls SetPrivateProInfo(), FlushDirtyFile() and GetString()."
keywords:
  - "IGetPrivateProfileString"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/igetprivateprofilestring-23b5357b"
sidebar_label: "IGetPrivateProfileString"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGetPrivateProfileString (function in WIN31/CORE/KERNEL/UP.C, line 245) retrieves a value. It calls SetPrivateProInfo(), FlushDirtyFile() and GetString().\",\"headline\":\"IGetPrivateProfileString (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGetPrivateProfileString, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetprivateprofilestring-23b5357b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetprivateprofilestring-23b5357b\",\"name\":\"IGetPrivateProfileString\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGetPrivateProfileString\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGetPrivateProfileString

IGetPrivateProfileString (function in WIN31/CORE/KERNEL/UP.C, line 245) retrieves a value. It calls SetPrivateProInfo(), FlushDirtyFile() and GetString().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/UP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/UP.C#L245) |
| Lines | 245-272 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
int API IGetPrivateProfileString(lpSection, lpKeyName, lpDefault, lpResult, nSize, lpFile)
```
## Full definition

```c
int API
IGetPrivateProfileString(lpSection, lpKeyName, lpDefault, lpResult, nSize, lpFile)
LPSTR lpSection;
LPSTR lpKeyName;
LPSTR lpDefault;
LPSTR lpResult;
int	nSize;
LPSTR lpFile;
{
	PROINFO	*pProInfo;
	char	Buffer[128];
        int nReturn;

        /* Make sure we don't try to flush INI files on DOS calls */
        ++fWriteOutProfilesReenter;

	pProInfo = SetPrivateProInfo(lpFile, (LPSTR)Buffer);

        /* Reread INI file first if necessary */
        FlushDirtyFile(pProInfo);

	nReturn = GetString(pProInfo, lpSection, lpKeyName, lpDefault,
                lpResult, nSize);

        --fWriteOutProfilesReenter;

        return nReturn;
}
```
## Description

- **Inferred from the code:** the definition spans lines 245-272 (28 lines) and contains 0 branch keywords and 0 loop constructs.
- Calls, with the line numbers where the call appears: SetPrivateProInfo (line 261), FlushDirtyFile (line 264), GetString (line 266).
- Reads global state: fWriteOutProfilesReenter.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpSection` | `LPSTR` | **Inferred:** used 2 times in the body; forwarded to GetString(). |
| `lpKeyName` | `LPSTR` | **Inferred:** used 2 times in the body; forwarded to GetString(). |
| `lpDefault` | `LPSTR` | **Inferred:** used 2 times in the body; forwarded to GetString(). |
| `lpResult` | `LPSTR` | **Inferred:** used 2 times in the body; forwarded to GetString(). |
| `nSize` | `int` | **Inferred:** used 2 times in the body; forwarded to GetString(). |
| `lpFile` | `LPSTR` | **Inferred:** used 2 times in the body; forwarded to SetPrivateProInfo(). |

### Returns

Return statements observed (**Inferred**): `nReturn`.

### Side effects

- Performs 2 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

Straight-line code: no branch or loop keywords in the body (O(1)).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SetPrivateProInfo](/functions/win31-core-kernel/setprivateproinfo-5c39e97c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 261 | call | confirmed |
| [FlushDirtyFile](/functions/win31-core-kernel/flushdirtyfile-3aafabc2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 264 | call | confirmed |
| [GetString](/functions/win31-core-kernel/getstring-3886809a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 266 | call | confirmed |

## Related functions

- [IGetProfileInt](/functions/win31-core-kernel/igetprofileint-22cccf54) — WIN31/CORE/KERNEL/UP.C
- [IGetPrivateProfileInt](/functions/win31-core-kernel/igetprivateprofileint-fc274bfd) — WIN31/CORE/KERNEL/UP.C
- [IGetProfileString](/functions/win31-core-kernel/igetprofilestring-d6986562) — WIN31/CORE/KERNEL/UP.C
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
- [Cstrlen](/functions/win31-core-kernel/cstrlen-33e4d5aa) — WIN31/CORE/KERNEL/UP.C

There are 19 more functions in [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
