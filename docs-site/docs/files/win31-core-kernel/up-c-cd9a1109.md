---
title: "UP.C (KERNEL)"
description: "C file WIN31/CORE/KERNEL/UP.C in module WIN31/CORE/KERNEL, 2390 lines. Signature, definition, callers and call sites for UP.C in the documented Windows 3.1…"
keywords:
  - "UP.C"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/up-c-cd9a1109"
sidebar_label: "UP.C"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"C file WIN31/CORE/KERNEL/UP.C in module WIN31/CORE/KERNEL, 2390 lines. Signature, definition, callers and call sites for UP.C in the documented Windows 3.1\\u2026\",\"headline\":\"UP.C (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"UP.C, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/up-c-cd9a1109\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/up-c-cd9a1109\",\"name\":\"UP.C\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/UP.C

C file WIN31/CORE/KERNEL/UP.C in module WIN31/CORE/KERNEL, 2390 lines.

| Property | Value |
| --- | --- |
| Language | C |
| Lines | 2390 |
| Bytes | 61084 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | n/a |
| Functions defined here | 36 |
| Link to source | [WIN31/CORE/KERNEL/UP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/UP.C) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [IGetProfileInt](/functions/win31-core-kernel/igetprofileint-22cccf54) | 157 | function | externally visible by default |
| [IGetPrivateProfileInt](/functions/win31-core-kernel/igetprivateprofileint-fc274bfd) | 179 | function | externally visible by default |
| [IGetProfileString](/functions/win31-core-kernel/igetprofilestring-d6986562) | 221 | function | externally visible by default |
| [IGetPrivateProfileString](/functions/win31-core-kernel/igetprivateprofilestring-23b5357b) | 245 | function | externally visible by default |
| [IWriteProfileString](/functions/win31-core-kernel/iwriteprofilestring-aeff3a59) | 288 | function | externally visible by default |
| [IWritePrivateProfileString](/functions/win31-core-kernel/iwriteprivateprofilestring-d93c1175) | 310 | function | externally visible by default |
| [FlushDirtyFile](/functions/win31-core-kernel/flushdirtyfile-3aafabc2) | 343 | function | externally visible by default |
| [SetPrivateProInfo](/functions/win31-core-kernel/setprivateproinfo-5c39e97c) | 430 | function | externally visible by default |
| [GetInt](/functions/win31-core-kernel/getint-8d74b287) | 598 | function | externally visible by default |
| [GetString](/functions/win31-core-kernel/getstring-3886809a) | 672 | function | externally visible by default |
| [GetSection](/functions/win31-core-kernel/getsection-0a3e4aa3) | 773 | function | externally visible by default |
| [buffer](/functions/win31-core-kernel/buffer-e59f4b0b) | 821 | function | externally visible by default |
| [FindString](/functions/win31-core-kernel/findstring-f12ada68) | 928 | function | externally visible by default |
| [FindSection](/functions/win31-core-kernel/findsection-e8a0bd87) | 954 | function | externally visible by default |
| [FindKey](/functions/win31-core-kernel/findkey-a89567ce) | 1094 | function | externally visible by default |
| [MyStrlen](/functions/win31-core-kernel/mystrlen-a64d733e) | 1223 | function | externally visible by default |
| [Cstrlen](/functions/win31-core-kernel/cstrlen-33e4d5aa) | 1266 | function | externally visible by default |
| [strcmpi](/functions/win31-core-kernel/strcmpi-db9baa93) | 1292 | function | externally visible by default |
| [BufferInit](/functions/win31-core-kernel/bufferinit-e0c21375) | 1372 | function | externally visible by default |
| [LockBuffer](/functions/win31-core-kernel/lockbuffer-1bd238a7) | 1497 | function | externally visible by default |
| [UnlockBuffer](/functions/win31-core-kernel/unlockbuffer-c6e4f2e0) | 1533 | function | externally visible by default |
| [FreeBuffer](/functions/win31-core-kernel/freebuffer-90de2631) | 1557 | function | externally visible by default |
| [PackBuffer](/functions/win31-core-kernel/packbuffer-126150e8) | 1588 | function | externally visible by default |
| [BASED_ON_LP](/functions/win31-core-kernel/based-on-lp-41229700) | 1595 | function | externally visible by default |
| [CIsDBCSLeadByte](/functions/win31-core-kernel/cisdbcsleadbyte-ecaafde2) | 1709 | function | externally visible by default |
| [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15) | 1739 | function | externally visible by default |
| [WriteOutProfiles](/functions/win31-core-kernel/writeoutprofiles-188e3445) | 2024 | function | externally visible by default |
| [IsItTheSame](/functions/win31-core-kernel/isitthesame-b67316d0) | 2075 | function | externally visible by default |
| [MakeRoom](/functions/win31-core-kernel/makeroom-e28de230) | 2121 | function | externally visible by default |
| [DeleteSection](/functions/win31-core-kernel/deletesection-5ea3a905) | 2172 | function | externally visible by default |
| [BASED_ON_LP](/functions/win31-core-kernel/based-on-lp-f30b5cc6) | 2177 | function | externally visible by default |
| [DeleteKey](/functions/win31-core-kernel/deletekey-607dbe41) | 2241 | function | externally visible by default |
| [BASED_ON_LP](/functions/win31-core-kernel/based-on-lp-de82cc6c) | 2246 | function | externally visible by default |
| [InsertSection](/functions/win31-core-kernel/insertsection-f91c49b1) | 2281 | function | externally visible by default |
| [InsertKey](/functions/win31-core-kernel/insertkey-8e81ae78) | 2323 | function | externally visible by default |
| [InsertResult](/functions/win31-core-kernel/insertresult-d7ec8a79) | 2355 | function | externally visible by default |

## Types declared here

| Name | Kind | Line | Members detected |
| --- | --- | --- | --- |
| [tagFILEINFO](/types/win31-core-kernel/tagfileinfo-1589e875) | struct | 132 | 6 |

## Globals declared here

| Name | Line | Declaration |
| --- | --- | --- |
| `WinIniInfo` | 79 | extern PROINFO	WinIniInfo; |
| `PrivateProInfo` | 80 | extern PROINFO	PrivateProInfo; |
| `lpWindowsDir` | 81 | extern LPSTR	lpWindowsDir; |
| `cBytesWinDir` | 82 | extern int	cBytesWinDir; |
| `WinFlags` | 83 | extern int	WinFlags; |
| `fBooting` | 84 | extern char	fBooting; |
| `fProfileDirty` | 85 | extern char	fProfileDirty; |
| `fProfileMaybeStale` | 86 | extern char fProfileMaybeStale; |
| `fAnnoyEarle` | 87 | extern char	fAnnoyEarle; |
| `fBooting` | 88 | extern char     fBooting; |
| `curDTA` | 89 | extern LPSTR    curDTA; |
| `fWriteOutProfilesReenter` | 90 | extern BYTE fWriteOutProfilesReenter; |
| `WinIniStr` | 131 | char CODESEG WinIniStr[] = "       "; |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `BASED_ON_LP` | (x) | 74 |
| `BASED_ON_SEG` | (x) | 75 |

## Declarations without a definition in this file

These are prototypes (or extern declarations). Where the definition lives in the same tree, the name links to its page; otherwise the entry is marked **external**.

| Name | Status | Line |
| --- | --- | --- |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) | defined in tree | 1 |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) | defined in tree | 33 |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-9ba27c9f) | defined in tree | 34 |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) | defined in tree | 35 |
| [IGlobalUnlock](/functions/win31-core-kernel/iglobalunlock-06dac6e1) | defined in tree | 36 |
| [BufferInit](/functions/win31-core-kernel/bufferinit-e0c21375) | defined in tree | 94 |
| [LockBuffer](/functions/win31-core-kernel/lockbuffer-1bd238a7) | defined in tree | 95 |
| [UnlockBuffer](/functions/win31-core-kernel/unlockbuffer-c6e4f2e0) | defined in tree | 96 |
| [FreeBuffer](/functions/win31-core-kernel/freebuffer-90de2631) | defined in tree | 97 |
| [PackBuffer](/functions/win31-core-kernel/packbuffer-126150e8) | defined in tree | 98 |
| [FlushDirtyFile](/functions/win31-core-kernel/flushdirtyfile-3aafabc2) | defined in tree | 99 |
| [GetInt](/functions/win31-core-kernel/getint-8d74b287) | defined in tree | 100 |
| [GetString](/functions/win31-core-kernel/getstring-3886809a) | defined in tree | 101 |
| [FindString](/functions/win31-core-kernel/findstring-f12ada68) | defined in tree | 102 |
| [FindSection](/functions/win31-core-kernel/findsection-e8a0bd87) | defined in tree | 103 |
| [FindKey](/functions/win31-core-kernel/findkey-a89567ce) | defined in tree | 104 |
| [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15) | defined in tree | 105 |
| [strcmpi](/functions/win31-core-kernel/strcmpi-db9baa93) | defined in tree | 106 |
| [MyStrlen](/functions/win31-core-kernel/mystrlen-a64d733e) | defined in tree | 107 |
| [WriteOutProfiles](/functions/win31-core-kernel/writeoutprofiles-188e3445) | defined in tree | 108 |
| [SetPrivateProInfo](/functions/win31-core-kernel/setprivateproinfo-5c39e97c) | defined in tree | 109 |
| [GetSection](/functions/win31-core-kernel/getsection-0a3e4aa3) | defined in tree | 110 |
| [IsItTheSame](/functions/win31-core-kernel/isitthesame-b67316d0) | defined in tree | 111 |
| [Cstrlen](/functions/win31-core-kernel/cstrlen-33e4d5aa) | defined in tree | 112 |
| [MakeRoom](/functions/win31-core-kernel/makeroom-e28de230) | defined in tree | 113 |
| [InsertSection](/functions/win31-core-kernel/insertsection-f91c49b1) | defined in tree | 114 |
| [InsertKey](/functions/win31-core-kernel/insertkey-8e81ae78) | defined in tree | 115 |
| [InsertResult](/functions/win31-core-kernel/insertresult-d7ec8a79) | defined in tree | 116 |
| [DeleteSection](/functions/win31-core-kernel/deletesection-5ea3a905) | defined in tree | 117 |
| [DeleteKey](/functions/win31-core-kernel/deletekey-607dbe41) | defined in tree | 118 |
| [FarMyLower](/functions/win31-core-kernel/farmylower-0874c0e0) | defined in tree | 121 |
| `lstrOriginal` | external | 123 |
| [FarMyIsDBCSLeadByte](/functions/win31-core-kernel/farmyisdbcsleadbyte-f303f0a2) | defined in tree | 128 |
| [IGetProfileInt](/functions/win31-core-kernel/igetprofileint-22cccf54) | defined in tree | 142 |
| [IGetPrivateProfileInt](/functions/win31-core-kernel/igetprivateprofileint-fc274bfd) | defined in tree | 180 |
| [IGetProfileString](/functions/win31-core-kernel/igetprofilestring-d6986562) | defined in tree | 202 |
| [IGetPrivateProfileString](/functions/win31-core-kernel/igetprivateprofilestring-23b5357b) | defined in tree | 246 |
| [IWriteProfileString](/functions/win31-core-kernel/iwriteprofilestring-aeff3a59) | defined in tree | 272 |
| [IWritePrivateProfileString](/functions/win31-core-kernel/iwriteprivateprofilestring-d93c1175) | defined in tree | 311 |
| [SetPrivateProInfo](/functions/win31-core-kernel/setprivateproinfo-5c39e97c) | defined in tree | 416 |
| [GetInt](/functions/win31-core-kernel/getint-8d74b287) | defined in tree | 587 |
| [GetString](/functions/win31-core-kernel/getstring-3886809a) | defined in tree | 659 |
| [GetSection](/functions/win31-core-kernel/getsection-0a3e4aa3) | defined in tree | 762 |
| [FindString](/functions/win31-core-kernel/findstring-f12ada68) | defined in tree | 916 |
| [FindSection](/functions/win31-core-kernel/findsection-e8a0bd87) | defined in tree | 944 |
| [FindKey](/functions/win31-core-kernel/findkey-a89567ce) | defined in tree | 1084 |
| [Cstrlen](/functions/win31-core-kernel/cstrlen-33e4d5aa) | defined in tree | 1256 |
| [BufferInit](/functions/win31-core-kernel/bufferinit-e0c21375) | defined in tree | 1357 |
| [LockBuffer](/functions/win31-core-kernel/lockbuffer-1bd238a7) | defined in tree | 1485 |
| [UnlockBuffer](/functions/win31-core-kernel/unlockbuffer-c6e4f2e0) | defined in tree | 1523 |
| [FreeBuffer](/functions/win31-core-kernel/freebuffer-90de2631) | defined in tree | 1549 |
| [PackBuffer](/functions/win31-core-kernel/packbuffer-126150e8) | defined in tree | 1575 |
| [CIsDBCSLeadByte](/functions/win31-core-kernel/cisdbcsleadbyte-ecaafde2) | defined in tree | 1695 |
| [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15) | defined in tree | 1724 |
| [IsItTheSame](/functions/win31-core-kernel/isitthesame-b67316d0) | defined in tree | 2067 |
| [MakeRoom](/functions/win31-core-kernel/makeroom-e28de230) | defined in tree | 2100 |
| [DeleteSection](/functions/win31-core-kernel/deletesection-5ea3a905) | defined in tree | 2157 |
| [DeleteKey](/functions/win31-core-kernel/deletekey-607dbe41) | defined in tree | 2228 |
| [InsertSection](/functions/win31-core-kernel/insertsection-f91c49b1) | defined in tree | 2265 |
| [InsertKey](/functions/win31-core-kernel/insertkey-8e81ae78) | defined in tree | 2307 |
| [InsertResult](/functions/win31-core-kernel/insertresult-d7ec8a79) | defined in tree | 2340 |
