---
title: "PROINFO (KERNEL)"
description: "struct PROINFO declared in WIN31/CORE/KERNEL/KERNEL.H, line 607. Signature, definition, callers and call sites for PROINFO in the documented Windows 3.1…"
keywords:
  - "PROINFO"
  - "struct"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
slug: "/types/win31-core-kernel/proinfo-fb2da3c8"
sidebar_label: "PROINFO"
kind: "struct"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"struct PROINFO declared in WIN31/CORE/KERNEL/KERNEL.H, line 607. Signature, definition, callers and call sites for PROINFO in the documented Windows 3.1\\u2026\",\"headline\":\"PROINFO (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"PROINFO, struct, WIN31/CORE/KERNEL, Windows 3.1 Source\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/proinfo-fb2da3c8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/types\",\"name\":\"Types\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/types/win31-core-kernel/proinfo-fb2da3c8\",\"name\":\"PROINFO\",\"position\":4}]}]"}} />
</Head>

# PROINFO

struct PROINFO declared in WIN31/CORE/KERNEL/KERNEL.H, line 607.

| Property | Value |
| --- | --- |
| Kind | struct |
| File | [WIN31/CORE/KERNEL/KERNEL.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/KERNEL.H#L607) |
| Lines | 607-631 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Members detected | 8 |

## Declaration

```c

#define GA_SIGNATURE    0x4D
#define GA_ENDSIG       0x5A

#define GA_FIXED 1
#define GA_ALIGN GA_FIXED
#define GA_MASK  (~ GA_ALIGN)

#define lpGlobalArena( w ) (LPGLOBALARENA)((DWORD)(w) << 16)
#define lpHandleEntry( w ) (LPHANDLEENTRY)(pMaster | (WORD)(w))
#define lpHandleTable( w ) (LPHANDLETABLE)(pMaster | (WORD)(w))

/*
 * Structure passed between user profile routines
 */
typedef	struct {
	LPSTR	lpProFile;	/* Pointer to INI filename */
	LPSTR	lpBuffer;	/* Pointer to buffer containing file */
	int	hBuffer;	/* Handle of buffer */
	unsigned BufferLen;	/* Length of buffer */
	int	FileHandle;	/* File handle - -1 if not open */
	int	ProFlags;	/* Open, writing etc */
    WORD wClusterSize;  /* Cluster size on this drive */
	OFSTRUCT ProBuf;	/* OpenFile info */
} PROINFO;
```
## Where it is used

- [IGetPrivateProfileInt](/functions/win31-core-kernel/igetprivateprofileint-fc274bfd)
- [IGetPrivateProfileString](/functions/win31-core-kernel/igetprivateprofilestring-23b5357b)
- [IWritePrivateProfileString](/functions/win31-core-kernel/iwriteprivateprofilestring-d93c1175)
- [FlushDirtyFile](/functions/win31-core-kernel/flushdirtyfile-3aafabc2)
- [SetPrivateProInfo](/functions/win31-core-kernel/setprivateproinfo-5c39e97c)
- [GetInt](/functions/win31-core-kernel/getint-8d74b287)
- [GetString](/functions/win31-core-kernel/getstring-3886809a)
- [GetSection](/functions/win31-core-kernel/getsection-0a3e4aa3)
- [buffer](/functions/win31-core-kernel/buffer-e59f4b0b)
- [FindString](/functions/win31-core-kernel/findstring-f12ada68)
- [BufferInit](/functions/win31-core-kernel/bufferinit-e0c21375)
- [LockBuffer](/functions/win31-core-kernel/lockbuffer-1bd238a7)
- [UnlockBuffer](/functions/win31-core-kernel/unlockbuffer-c6e4f2e0)
- [FreeBuffer](/functions/win31-core-kernel/freebuffer-90de2631)
- [PackBuffer](/functions/win31-core-kernel/packbuffer-126150e8)
- [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15)
- [WriteOutProfiles](/functions/win31-core-kernel/writeoutprofiles-188e3445)
- [DeleteSection](/functions/win31-core-kernel/deletesection-5ea3a905)
- [DeleteKey](/functions/win31-core-kernel/deletekey-607dbe41)
