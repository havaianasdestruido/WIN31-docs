---
title: "FSaveFile function reference · WIN31-docs"
description: "FSaveFile - the guts of Save and Save As. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 155 to 434 in the calendar module of WIN31-docs."
keywords: ["FSaveFile", "FSaveFile", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/fsavefile"
sidebar_label: "FSaveFile"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "FSaveFile function reference \u00b7 WIN31-docs", "name": "FSaveFile", "description": "FSaveFile - the guts of Save and Save As. Defined in WIN31/APPS/CALENDAR/CALFILE2.C lines 155 to 434 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fsavefile", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "FSaveFile", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/fsavefile"}]}, {"@type": "SoftwareSourceCode", "name": "FSaveFile", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L155-L434"}]}`}</script>
</Head>

# `FSaveFile`

FSaveFile - the guts of Save and Save As.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L155-L434) |
| Line range | 155–434 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `bbadf45ddd2f3e7f…` |
| Symbol ID | `FSaveFile-d871840b` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L349), lines 349–349

## Signature

```c
BOOL PASCAL FSaveFile (szFileSpec, fOverwrite) char *szFileSpec; /* Name of the file to save to. ANSI STRING. */ BOOL fOverwrite; /* TRUE means the old copy of the file with same name in the same directory as the new file should be overwritten by the new one if the Save is successful. */
```

## Full definition

```c
BOOL PASCAL FSaveFile (szFileSpec, fOverwrite)
    char *szFileSpec;             /* Name of the file to save to. ANSI STRING. */
    BOOL fOverwrite;              /* TRUE means the old copy of the file with
                                     same name in the same directory as the new
                                     file should be overwritten by the new one
                                     if the Save is successful.
                                   */
     {
     DD   *pddFirst, *pddMax, *pddCur;
     int  idr, FileHandle, fp;
     DR   *pdr;
     BOOL fOk;
     DL   dl;
     char szOemFileSpec [CCHFILESPECMAX];


     /* Show the hour glass cursor. */
     HourGlassOn ();

     /* Make sure we can open specified filename */
     AnsiToOem((LPSTR)szFileSpec, (LPSTR)szOemFileSpec);

     if ((fp = _lopen((LPSTR)szFileSpec, READ_WRITE)) < 0)   /* fgd 9/20/89  */
         fp = _lcreat((LPSTR)szFileSpec, 0);                 /* _lopen & _lcreat */
                                                             /* use ANSI chrs */
     if (fp >= 0)
        _lclose(fp);
     else
        {
        AlertBox (vrgsz[IDS_NOCREATE], szFileSpec,
                  MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
        HourGlassOff();
        return FALSE;
        }

     /* Force edits to be recorded prior to flushing the DRs.  Note that
        leaving the focus as is will work OK since the DR corresponding
        to vidrCur remains in memory during the Save.  This means that
        if the focus is changed later, the correct date will still be
        around for use by StoreQd or StoreNotes.  Since Save does not
        change the mode (day or month) we want the focus to stay where
        it was, so we don't do a CalSetFocus ((HWND)NULL) here.
      */
     RecordEdits ();


     /* Create the new file as a temporary - we will rename it when the
        save is finished.  Note that we must force the temp file to
        be on the drive we want the new file on, since, of course, we can't
        rename across drives.  Surprizingly though, we can rename across
        directories.
      */
     if (!FCreateTempFile (IDFILENEW, GetDrive (szFileSpec) | TF_FORCEDRIVE))
          goto error1;


     /* Calculate the number of BK required to hold the header and the
        index.  Set the end of data of the new file in
        order to reserve the required space.  Note that we don't actually
        write the header or the index until after the dates have been
        successfully written to the new file.  This is done for two reasons:

        1) By not writing the magic number until the end, we reduce the
           risk of ever trying to use a file that has the correct magic
           number but which is corrupt.  (In other words, if an error
           causes the Save to be aborted, and for some reason the new
           file cannot be deleted, it probably won't look like a valid
           calendar file (although I suppose the disk space allocated
           to the file could contain the correct magic number - but I
           am not going to to bother to write something into the first byte
           of the file just to handle this unbelievably pathological case.

        2) More importantly - we cannot write the index now because
           it does not yet contain the new DLs.  These will be set as
           the dates are moved into the new file.

        Note that adding CBBK - 1 prior to dividing by CBBK has the
        effect of rounding up to the next bk.
      */
     vobkEODNew = 1 + (vcddUsed * sizeof (DD) + CBBK - 1) / CBBK;



     /* Mark each DD to indicate that its data has not yet been copied to
        the new file.
      */
     for (pddMax = (pddCur = TddLock ()) + vcddUsed; pddCur < pddMax; pddCur++)
          pddCur -> dlSave = DLNOCHANGE;

     TddUnlock ();


     /* Now we flush any dates that are in memory to the new file. */
     fOk = FFlushDr ();


     /* The tdd may have become smaller during FFlushDr since we may
        have deleted some empty DDs.  Lock it, and set up First and Max
        pointers.  These pointers are needed for error recovery, so we
        must do this prior to bailing out if FFlushDr failed.
      */
     pddMax = (pddFirst = TddLock ()) + vcddUsed;


     /* Bail out if FFlushDr encountered an error trying to write out
        one of the DRs.
      */
     if (!fOk)
         goto error2;


     /* Find a free DR to use as a buffer, and lock it.  */
     idr = IdrFree ();
     pdr = PdrLock (idr);


     /* Copy the dates from the change file to the new file, then
        copy the dates from the original file to the new file.
      */
     fOk = FCopyToNewFile (IDFILECHANGE, pdr, pddFirst, pddMax)
      && FCopyToNewFile (IDFILEORIGINAL, pdr, pddFirst, pddMax);

     /* Make sure the DR we used as a buffer looks free, then
        unlock it.
     */
     pdr -> dt = DTNIL;
     DrUnlock (idr);

     /* If dates were copied OK, then try to write the header.  If either
        operation failed, abort the Save.
     */
     if (!fOk || !FWriteHeader (pddFirst))
          goto error2;

     /* Finished with the tdd - unlock it. */
     TddUnlock ();

     /* Reconnect the DRs with their DDs. */
     Reconnect (TRUE);


      /* Delete the file being overwritten.  Note that this is the
         file on the same device and directory with the same name
         as what our new file is to be named - it is not necessarily
         the original file.  However, we use the reo of the original
         file since it is available at this point.  So we call
         OpenFile to get the user to swap diskettes if necessary,
         and then we delete the file.
         If an error occurs during the delete, ignore it.
         The new file is in good shape, the only problem is that
         we won't be able to rename it to it's correct name since
         we couldn't delete the old copy.  This will get detected
         when we attempt the rename (below), and the user will be
         told about the problem then.  Bear in mind that if we can't
         delete the old file, we probably can't access it at all,
         and since it could be the original file, it would be a bad
         idea to abort the Save now.
       */
      if ((FileHandle = OpenFile ((LPSTR)szFileSpec,
                            (OFSTRUCT FAR *)&OFStruct [IDFILEORIGINAL],
                            OF_PROMPT | OF_CANCEL | OF_READWRITE))
           != -1)
           {
           _lclose (FileHandle);
           FDosDelete (OFStruct [IDFILEORIGINAL].szPathName);
           }

     /* Rename the new file. */
     fOk = FReopenFile (IDFILENEW, OF_REOPEN | OF_PROMPT | OF_CANCEL | OF_READWRITE);
     FCloseFile (IDFILENEW);

     if (!fOk || !FDosRename (OFStruct [IDFILENEW].szPathName, szOemFileSpec))
          {
          /* Could not rename the file.  Tell the user that his data is
             in the temp file with the funny name.  Also change szFileSpec
             to point to the temporary file name since this is what we will
             be using now.
             This should rarely, if ever, occur.  What could
             have gone wrong?  An I/O error perhaps while trying to
             rewrite the directory entry?  Anyway, we do our best
             to recover from the situation.
           */

          /* delete the file we created which the user wanted to save as.
           * bug fix. we were leaving it in existence with 0 length.
           * don't delete if we were just doing a save.
           * 21-Jun-1987. davidhab
           */

          if (!fOverwrite)
              FDosDelete(szOemFileSpec);

          szFileSpec = OFStruct [IDFILENEW].szPathName;

          OemToAnsi((LPSTR)szFileSpec, (LPSTR)szFileSpec);  /* fgd 9/21/89. szPathName is OEM */
                                                            /* Then szFileSpec has to be ANSI */
          AlertBox (vszRenameFailed, szFileSpec,
                    MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
          }

     /* The new file is now the original file.  We need to set up
        OFStruct [IDFILEORIGINAL] accordingly.  The simplest way to do this
        is to call OpenFile using szFileSpec - this will set up the reo.
        Call with OF_EXIST since this means the file will not be left open.
        Don't bother to check for errors since all we care about at this
        point is getting the reo set up, and this will presumably happen
        no matter what.
      */
     OpenFile ((LPSTR)szFileSpec, (OFSTRUCT FAR *)&OFStruct [IDFILEORIGINAL], OF_EXIST);

     /* Delete and recreate the change file.  If the delete fails, ignore
        it.  If the new one can't be created CreateChangeFile will tell
        the user about the problem.  (Note that it may be possible to
        create the new change file even if the old one can't be deleted
        since a different temporary file name will be used.)
        The point is, the Save has successfully completed, and not being
        able to delete the old change file or create the new change file
        should not abort the Save at this point.
        The only problem is, the user may think the Save was not successful
        if he sees the error message generated by CreateChangeFile.  I am
        assuming that the chances of this failure occuring are extremely
        remote, and in any case the result is not catastrophic.
      */
     CreateChangeFile ();

     /* Everything is clean now. */
     vfDirty = FALSE;

     /* Set the new title. */
     SetTitle (szOemFileSpec);

     /* The waiting is over. */
     HourGlassOff ();

     return (TRUE);


error2:   /* Error while trying to flush the DRs, copy the dates,
             or write the header.
           */
     /* Set the DLs back to their old values. */
     for (pddCur = pddFirst; pddCur < pddMax; pddCur++)
          {
          if ((dl = pddCur -> dlSave) != DLNOCHANGE)
               pddCur -> dl = dl;
          }

     /* Unlock the tdd. */
     TddUnlock ();

     /* Try to delete the new file.  If an error occurs, ignore it.
        We are already going to tell the user that a problem has occurred,
        and there is nothing we can do about it if the new file (which
        has a funny name) can't be deleted.
      */
     FDeleteFile (IDFILENEW);

     /* delete the file we created which the user wanted to save as.
      * bug fix. we were leaving it in existence with 0 length.
      * don't delete if we were doing just a save.
      * 21-Jun-1987. davidhab
      */
     if (!fOverwrite)
         FDosDelete(szOemFileSpec);


     /* Reconnect the DRs with their DDs. */
     Reconnect (FALSE);

error1:   /* Error attempting to create the new file. */
     /* Tell the user that the Save failed. */
     AlertBox (vszSaveFailed, (char *)NULL,
               MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);

     /* The waiting is over. */
     HourGlassOff ();

     return (FALSE);

     }
```

## Description

FSaveFile - the guts of Save and Save As. ****/

### Parameters

| Parameter | Notes |
| --- | --- |
| `szFileSpec` | Declared as `szFileSpec`. See the source comment above. |
| `fOverwrite` | Declared as `fOverwrite`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `FileHandle`, `pdr`, `pddFirst`, `pddMax`, `szFileSpec`, `fOverwrite`, `szFileSpec`, `pddFirst`.
- Calls detected in the body (see Calls section): `hourglasson`, `alertbox`, `hourglassoff`, `recordedits`, `fcreatetempfile`, `getdrive`, `tddlock`, `tddunlock`, `fflushdr`, `idrfree`, `pdrlock`, `fcopytonewfile`, `drunlock`, `fwriteheader`, `reconnect`, `fdosdelete`, `freopenfile`, `fclosefile`, `fdosrename`, `createchangefile`, `settitle`, `fdeletefile`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L88) | 88 | call | confirmed |
| CallSaveAsDialog | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L70) | 70 | call | confirmed |
| FCheckSave | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L864) | 864 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L349) | 349 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 88
                       {
                       hwndFocus = GetFocus();
                       FSaveFile (vszFileSpec, TRUE);
                       SetFocus(hwndFocus);
                       break;
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 70
	 lstrcpy((LPSTR)szAnsiFileSpec, vOFN.lpstrFile);
#endif
	 return FSaveFile (szAnsiFileSpec, FALSE);
     }

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 864
	       case IDYES:
		    if (vfOriginalFile)
			 return (FSaveFile (vszFileSpec, TRUE));
		    else
			 return CallSaveAsDialog();
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 349
/* From calfile2.c : */
BOOL PASCAL     FCopyToNewFile (int, DR *, DD *, DD *);
BOOL PASCAL     FSaveFile (char *, BOOL);
VOID PASCAL     Reconnect (BOOL);
int  PASCAL     GetDrive (char *);
```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [CreateChangeFile](/functions/calendar/createchangefile) — `VOID PASCAL CreateChangeFile ()`
- [DrUnlock](/functions/calendar/drunlock) — `VOID PASCAL DrUnlock (idr) int idr;`
- [FCloseFile](/functions/calendar/fclosefile) — `BOOL PASCAL FCloseFile (idFile) int idFile; /* The id of the file to be closed. */`
- [FCopyToNewFile](/functions/calendar/fcopytonewfile) — `BOOL PASCAL FCopyToNewFile (idFileSource, pdr, pddFirst, pddMax) int idFileSource; /* The id of the source file. */ DR *pdr; /* Pointer to DR to use as a buffer. */ DD *pddFirst; /* Pointer to locked tdd. */ DD *pddMax; /* Pointer beyond locked tdd. */`
- [FCreateTempFile](/functions/calendar/fcreatetempfile) — `BOOL PASCAL FCreateTempFile (idFile, iDrive) int idFile; int iDrive; /* 0 means let GetTempFileName decide where to put the temp file. Otherwise, this is the drive letter, and it should also have the TF_FORCEDRIVE bit set to make sure that the temp file is created on the specified drive. */`
- [FDeleteFile](/functions/calendar/fdeletefile) — `BOOL PASCAL FDeleteFile (idFile) int idFile;`
- [FDosDelete](/functions/calendar/fdosdelete) — `FDosDelete cProc \<PUBLIC, FAR\> \<si, di\>`
- [FDosRename](/functions/calendar/fdosrename) — `FDosRename cProc \<PUBLIC, FAR\> \<si, di\>`
- [FFlushDr](/functions/calendar/fflushdr) — `BOOL PASCAL FFlushDr ()`
- [FReopenFile](/functions/calendar/freopenfile) — `BOOL PASCAL FReopenFile (idFile, wFlags) int idFile; WORD wFlags;`
- [FWriteHeader](/functions/calendar/fwriteheader) — `BOOL PASCAL FWriteHeader (pddFirst) DD *pddFirst;`
- [GetDrive](/functions/calendar/getdrive) — `int PASCAL GetDrive (szFileSpec) char *szFileSpec;`
- [HourGlassOff](/functions/calendar/hourglassoff) — `VOID PASCAL HourGlassOff ()`
- [HourGlassOn](/functions/calendar/hourglasson) — `VOID PASCAL HourGlassOn ()`
- [IdrFree](/functions/calendar/idrfree) — `int PASCAL IdrFree ()`
- [PdrLock](/functions/calendar/pdrlock) — `DR * PASCAL PdrLock (idr) int idr;`
- [Reconnect](/functions/calendar/reconnect) — `VOID PASCAL Reconnect (fSaveOk) BOOL fSaveOk; /* FALSE if Save failed, TRUE if Save succeeded. */`
- [RecordEdits](/functions/calendar/recordedits) — `VOID PASCAL RecordEdits ()`
- [SetTitle](/functions/calendar/settitle) — `VOID PASCAL SetTitle (sz) char *sz;`
- [TddLock](/functions/calendar/tddlock) — `DD * PASCAL TddLock ()`
- [TddUnlock](/functions/calendar/tddunlock) — `VOID PASCAL TddUnlock ()`

## Related

- [FCopyToNewFile](/functions/calendar/fcopytonewfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:34`)
- [Reconnect](/functions/calendar/reconnect) (`WIN31/APPS/CALENDAR/CALFILE2.C:443`)
- [GetDrive](/functions/calendar/getdrive) (`WIN31/APPS/CALENDAR/CALFILE2.C:506`)
- [FFlushDr](/functions/calendar/fflushdr) (`WIN31/APPS/CALENDAR/CALFILE2.C:540`)
- [FCloseFile](/functions/calendar/fclosefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:639`)
- [FWriteHeader](/functions/calendar/fwriteheader) (`WIN31/APPS/CALENDAR/CALFILE2.C:661`)
- [FWriteFile](/functions/calendar/fwritefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:717`)
- [FDeleteFile](/functions/calendar/fdeletefile) (`WIN31/APPS/CALENDAR/CALFILE2.C:760`)
- [FReopenFile](/functions/calendar/freopenfile) (`WIN31/APPS/CALENDAR/CALFILE2.C:786`)
- [SetTitle](/functions/calendar/settitle) (`WIN31/APPS/CALENDAR/CALFILE2.C:800`)
- [FCondClose](/functions/calendar/fcondclose) (`WIN31/APPS/CALENDAR/CALFILE2.C:846`)
- [CleanSlate](/functions/calendar/cleanslate) (`WIN31/APPS/CALENDAR/CALFILE2.C:861`)
- [OpenCal](/functions/calendar/opencal) (`WIN31/APPS/CALENDAR/CALFILE2.C:942`)
- [OpenCal](/functions/calendar/opencal-2) (`WIN31/APPS/CALENDAR/CALFILE2.C:974`)
- [LoadCal](/functions/calendar/loadcal) (`WIN31/APPS/CALENDAR/CALFILE2.C:1021`)
- [PFileInPath](/functions/calendar/pfileinpath) (`WIN31/APPS/CALENDAR/CALFILE2.C:1218`)
