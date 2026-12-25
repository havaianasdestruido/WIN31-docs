---
title: "FCheckSave function reference · WIN31-docs"
description: "FCheckSave - if the calendar is dirty see if the user wants to Save the the changes. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 833 to 875 in the calendar"
keywords: ["FCheckSave", "FCheckSave", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fchecksave"
sidebar_label: "FCheckSave"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FCheckSave function reference \u00b7 WIN31-docs", "name": "FCheckSave", "description": "FCheckSave - if the calendar is dirty see if the user wants to Save the the changes. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 833 to 875 in the calendar", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fchecksave", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FCheckSave", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fchecksave"}]}, {"@type": "SoftwareSourceCode", "name": "FCheckSave", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L833-L875"}]}`}</script>
</Head>

# `FCheckSave`

FCheckSave - if the calendar is dirty see if the user wants to Save the the changes.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L833-L875) |
| Line range | 833–875 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `bbfdc4b0bf56a074…` |
| Symbol ID | `FCheckSave-d34babe9` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L314), lines 314–314

## Signature

```c
BOOL PASCAL FCheckSave (fSysModal) BOOL fSysModal;
```

## Full definition

```c
BOOL PASCAL FCheckSave (fSysModal)
     BOOL fSysModal;
     {
     /* Force current edits to be recorded right away since this may cause
	the file to be dirty.
      */

     RecordEdits ();

     if (vfDirty)
	  {
	  /* if file has been opened as read only, warn user and return */

          if (vfOpenFileReadOnly)
              {
              AlertBox (vszFileReadOnly, (char *)NULL, MB_APPLMODAL|MB_OK|
                        MB_ICONEXCLAMATION);

              /* Force the Save As dialog letting user save under a
               * different name, thus not losing changes. */

	      CallSaveAsDialog();
	      return (TRUE);
              }

	  switch (AlertBox (vszSaveChanges, vszFileSpec,
                 (fSysModal ? MB_SYSTEMMODAL : MB_APPLMODAL) | MB_YESNOCANCEL
                 | MB_ICONEXCLAMATION))
	       {
	       case IDYES:
		    if (vfOriginalFile)
			 return (FSaveFile (vszFileSpec, TRUE));
		    else
			 return CallSaveAsDialog();

	       case IDCANCEL:
		    return (FALSE);

	       /* The IDNO case falls through to return TRUE. */
	       }
	  }
    return (TRUE);
    }
```

## Description

FCheckSave - if the calendar is dirty see if the user wants to Save the the changes.

### Parameters

| Parameter | Notes |
| --- | --- |
| `fSysModal` | Declared as `fSysModal`. See the source comment above. |

### Returns

Returns a value of the declared type `BOOL`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `fSysModal`.
- Calls detected in the body (see Calls section): `recordedits`, `alertbox`, `callsaveasdialog`, `fsavefile`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| FileDragOpen | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L149) | 149 | call | confirmed |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L201) | 201 | call | confirmed |
| CalWndProc | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L206) | 206 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L62) | 62 | call | confirmed |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L70) | 70 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L314) | 314 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 149
void FileDragOpen(LPSTR lpstrFile)
{
  if (FCheckSave(FALSE))
    {
      SendMessage(vhwnd0, WM_SYSCOMMAND, SC_RESTORE, 0);
```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 201
	  {
	  case WM_CLOSE:
	       if (FCheckSave (FALSE))
		    DestroyWindow (vhwnd0);
	       break;
```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 206

	  case WM_QUERYENDSESSION:
	       return (FCheckSave (TRUE));

	  case WM_DESTROY:
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 62

	  case IDCM_NEW:
               if (FCheckSave (FALSE))
                   {
                   vfOpenFileReadOnly = FALSE;  /* in case earlier file was readonly */
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 70

          case IDCM_OPEN:
               if (FCheckSave (FALSE))
                   {
                   vfOpenFileReadOnly = FALSE;  /* in case earlier file was readonly */
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 314
VOID PASCAL     AddDefExt (LPSTR);
VOID PASCAL     CheckButtonEnable (HWND, int, unsigned);
BOOL PASCAL     FCheckSave (BOOL);
VOID PASCAL     RecordEdits (VOID);
VOID PASCAL     DateTimeAlert(BOOL, int);
```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) — `BOOL PASCAL CallSaveAsDialog ()`
- [FSaveFile](/functions/calendar/fsavefile) — `BOOL PASCAL FSaveFile (szFileSpec, fOverwrite) char *szFileSpec; /* Name of the file to save to. ANSI STRING. */ BOOL fOverwrite; /* TRUE means the old copy of the file with same name in the same directory as the new file should be overwritten by the new one if the Save is successful. */`
- [RecordEdits](/functions/calendar/recordedits) — `VOID PASCAL RecordEdits ()`

## Related

- [CallSaveAsDialog](/functions/calendar/callsaveasdialog) (`WIN31/APPS/CALENDAR/CALCMD2.C:28`)
- [FnPageSetup](/functions/calendar/fnpagesetup) (`WIN31/APPS/CALENDAR/CALCMD2.C:91`)
- [CheckMarginNums](/functions/calendar/checkmarginnums) (`WIN31/APPS/CALENDAR/CALCMD2.C:162`)
- [FnDate](/functions/calendar/fndate) (`WIN31/APPS/CALENDAR/CALCMD2.C:225`)
- [FnControls](/functions/calendar/fncontrols) (`WIN31/APPS/CALENDAR/CALCMD2.C:280`)
- [FnSpecialTime](/functions/calendar/fnspecialtime) (`WIN31/APPS/CALENDAR/CALCMD2.C:356`)
- [FnDaySettings](/functions/calendar/fndaysettings) (`WIN31/APPS/CALENDAR/CALCMD2.C:517`)
- [FnMarkDay](/functions/calendar/fnmarkday) (`WIN31/APPS/CALENDAR/CALCMD2.C:641`)
- [AlertBox](/functions/calendar/alertbox) (`WIN31/APPS/CALENDAR/CALCMD2.C:715`)
- [MergeStrings](/functions/calendar/mergestrings) (`WIN31/APPS/CALENDAR/CALCMD2.C:743`)
- [AddDefExt](/functions/calendar/adddefext) (`WIN31/APPS/CALENDAR/CALCMD2.C:795`)
- [CheckButtonEnable](/functions/calendar/checkbuttonenable) (`WIN31/APPS/CALENDAR/CALCMD2.C:815`)
- [RecordEdits](/functions/calendar/recordedits) (`WIN31/APPS/CALENDAR/CALCMD2.C:885`)
- [DateTimeAlert](/functions/calendar/datetimealert) (`WIN31/APPS/CALENDAR/CALCMD2.C:898`)
