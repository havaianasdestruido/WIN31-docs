---
title: "PrintDate function reference · WIN31-docs"
description: "PrintDate - Print the specified date. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 370 to 550 in the calendar module of WIN31-docs."
keywords: ["PrintDate", "PrintDate", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/printdate"
sidebar_label: "PrintDate"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "PrintDate function reference \u00b7 WIN31-docs", "name": "PrintDate", "description": "PrintDate - Print the specified date. Defined in WIN31/APPS/CALENDAR/CALPRINT.C lines 370 to 550 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/printdate", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "PrintDate", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/printdate"}]}, {"@type": "SoftwareSourceCode", "name": "PrintDate", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L370-L550"}]}`}</script>
</Head>

# `PrintDate`

PrintDate - Print the specified date.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L370-L550) |
| Line range | 370–550 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `1a6dea145994af15…` |
| Symbol ID | `PrintDate-282a7b2c` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L388), lines 388–388

## Signature

```c
BOOL PASCAL PrintDate (idr, dt, fPrint) int idr; DT dt; BOOL fPrint;
```

## Full definition

```c
BOOL PASCAL PrintDate (idr, dt, fPrint)
     int      idr;
     DT       dt;
     BOOL     fPrint;
     {
     char     rgchPrintBuf [CCHPRINTBUF];
     char     szTemp[CCHPRINTBUF];
     DR       *pdr;
     register QR *pqr;
     QR       *pqrMax;
     char     *pchTemp;
     register char *pchSrc;
     char     *pchDest;
     char     c;
     BOOL     fSameLine;
     int      cchTime, i, nx;
     BOOL     fFirstLine;
     BOOL     fFirstPM;

     /* Set up global print flag for routines to be called. */
     vfPrint = fPrint;

     /* Set up a global pointer to the print buffer. */
     vpchPrintBuf = rgchPrintBuf;

     /* Initialize the count of lines required to print this date. */
     vclnDate = 0;

     pdr = PdrLock (idr);
     fFirstLine = TRUE;
     fFirstPM = TRUE;
     for (pqrMax = (QR *)((BYTE *)(pqr = (QR *)PbTqrFromPdr (pdr))
      + pdr -> cbTqr); pqr < pqrMax; pqr = (QR *)((BYTE *)pqr + pqr -> cb))
	  {
	  /* Don't print special times that don't have an alarm
	     or an appointment description.
	  */
	  if (pqr -> fAlarm || pqr -> cb != CBQRHEAD)
	       {
	       if (!PrintHeading (dt))
		  goto error0;

	       FillBuf (vpchPrintBuf, CCHPRINTBUF, ' ');
	       if (pqr -> fAlarm)
		    *(vpchPrintBuf+viLeftMarginLen) = '*';

	       cchTime = GetTimeSz (pqr -> tm, vpchPrintBuf + viLeftMarginLen + 2);

	       /* Print am/pm strings only for first line printed and noon */
	       if (!(fFirstLine || ((fFirstPM && pqr->tm >= TMNOON))))
		   FillBuf (vpchPrintBuf+viLeftMarginLen+5+2, cchTime-5, ' ');

	       FillBuf (vpchPrintBuf, viLeftMarginLen, ' '); /* pad margin space
							      with blanks */
	       pchTemp = vpchPrintBuf + viLeftMarginLen + cchTime+2;
	       *pchTemp++ = ' ';
	       *pchTemp = '\0';
	       if (pqr -> cb > CBQRHEAD)
		    CopySz (pchTemp, (char *)((BYTE *)pqr + CBQRHEAD));


CheckMarg:
               if (lstrlen(vpchPrintBuf) > (hChars-viRightMarginLen))
                   {
                   lstrcpy(szTemp, vpchPrintBuf+hChars-viRightMarginLen);
                   vpchPrintBuf[hChars-viRightMarginLen]=0;

                   if (!PrintLine ())
                       goto error0;

                   /* CHeck for one space at the beginning and strip if needed */
                   nx=0;
                   if (szTemp[0]==' ' && szTemp[1]!=' ')
                       nx=1;

                   /* Note that 11 = strlen[* + Time + AM/PM + Space] */

                   FillBuf (vpchPrintBuf, viLeftMarginLen+11-nx, ' ');
                   vpchPrintBuf[viLeftMarginLen+11-nx]=0;
                   lstrcat(vpchPrintBuf, szTemp);
                   goto CheckMarg;
                   }

	       if (!PrintLine ())
		    goto error0;
	       fFirstLine = FALSE;
	       if (pqr->tm >= TMNOON)
		   fFirstPM = FALSE;
	       }
	  }

     if (pdr -> cbNotes != 0)
	  {
          if (vclnDate != 0)
              {
              if (!PrintBlankLn (CLNAFTERAPPOINTMENTS))
                   goto error0;
              }
          else
              if (!PrintHeading (dt))
                 goto error0;

	  /* The notes are split into lines as follows:
	     '\0' terminates a line and terminates the notes.
	     <CR,LF> is a hard line break (user typed Enter key).
	     <CR,CR,LF> is a soft line break (caused by word wrap).
	     In order to do something reasonable no matter what is seen,
	     this code skips an abitrary number of CRs followed by an
	     arbitrary number of LFs.
	  */
	  pchSrc = (char *)((BYTE *)pdr + CBDRHEAD);
	  while (*pchSrc != '\0')
               {
	       pchDest = rgchPrintBuf;
	       fSameLine = TRUE;

	       i=0;		  /* fill margin space with blanks */
               while (i<viLeftMarginLen)
                  {
		  *pchDest++ = ' ';
		  i++;
                  }

	       while (fSameLine)
                    {
                    c=*pchSrc;
#ifdef DBCS
                    if( IsDBCSLeadByte(*pchSrc) )
                        *pchDest++ = *pchSrc++;
                    *pchDest++ = *pchSrc++;
#else
                    *pchDest++ = *pchSrc++;
#endif

                    if (c=='\r')
                        {
                        /* Eat multiple CRs if present. */
                        while (*pchSrc == '\r')
                             pchSrc++;

                        /* Eat line feeds following carriage return if
                           there are any.
                        */
                        while (*pchSrc == '\n')
                             *pchSrc++;
                        /* Terminate the line. */
                        *(pchDest - 1) = 0;

                        fSameLine = FALSE;
                        }
                    else
                        {
                        if (c=='\0')
                            {
                            /* Backup to point to the 0 so the outer
                               loop terminates. */
                            pchSrc--;
                            fSameLine = FALSE;
                            }
                        }

                    i++;
                    if ( i >= (hChars - viRightMarginLen))
                        fSameLine = FALSE;
		    }

               while (*(vpchPrintBuf+viLeftMarginLen)==' ')
                    vpchPrintBuf++;

	       if (!PrintLine ())
                    goto error0;

               vpchPrintBuf=rgchPrintBuf;
	       }
	  }
     DrUnlock (idr);
     return TRUE;
error0:
     DrUnlock(idr);
     return FALSE;
     }
```

## Description

PrintDate - Print the specified date. If fPrint == FALSE then don't actually print - just set up vclnDate with the number of lines required to print the date.

### Parameters

| Parameter | Notes |
| --- | --- |
| `idr` | Declared as `idr`. See the source comment above. |
| `dt` | Declared as `dt`. See the source comment above. |
| `fPrint` | Declared as `fPrint`. See the source comment above. |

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
- Global(s) declared for this file referenced by name in the body: `hChars`, `vclnDate`, `vfPrint`, `vpchPrintBuf`, `PASCAL`, `idr`, `dt`, `fPrint`, `dt`.
- Calls detected in the body (see Calls section): `pdrlock`, `pbtqrfrompdr`, `printheading`, `fillbuf`, `gettimesz`, `copysz`, `lstrlen`, `lstrcpy`, `printline`, `lstrcat`, `printblankln`, `drunlock`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L281) | 281 | call | confirmed |
| Print | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L313) | 313 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L388) | 388 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 281

	  /* Calculate how many lines are needed to print this date. */
	  if (!PrintDate (idr, dt, FALSE))
	      return;
	  if (vclnDate == 0)
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 313
	       }
	  /* Print the schedule for the date. */
	  if (!PrintDate (idr, dt, TRUE))
	      return;
	  }
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 388
BOOL FAR PASCAL FnPrint (HWND, unsigned, WORD, LONG);
VOID FAR PASCAL Print (VOID);
BOOL PASCAL     PrintDate (int, DT, BOOL);
BOOL PASCAL     PrintHeading (DT);
BOOL PASCAL     PrintBlankLn (int);
```

## Calls

- [CopySz](/functions/calendar/copysz) — `char * PASCAL CopySz (szDst, szSrc) char *szDst; char *szSrc;`
- [DrUnlock](/functions/calendar/drunlock) — `VOID PASCAL DrUnlock (idr) int idr;`
- [FillBuf](/functions/calendar/fillbuf) — `BYTE * PASCAL FillBuf (pb, cb, b) BYTE *pb; int cb; BYTE b;`
- [GetTimeSz](/functions/calendar/gettimesz) — `int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */`
- [lstrcat](/functions/calc/lstrcat) — `PASCAL lstrcat (LPSTR, LPSTR)`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`
- [PbTqrFromPdr](/functions/calendar/pbtqrfrompdr) — `BYTE * PASCAL PbTqrFromPdr (pdr) DR *pdr;`
- [PdrLock](/functions/calendar/pdrlock) — `DR * PASCAL PdrLock (idr) int idr;`
- [PrintBlankLn](/functions/calendar/printblankln) — `int PASCAL PrintBlankLn (cln) int cln;`
- [PrintHeading](/functions/calendar/printheading) — `BOOL PASCAL PrintHeading (dt) DT dt;`
- [PrintLine](/functions/calendar/printline) — `BOOL PASCAL PrintLine ()`

## Related

- [FnPrint](/functions/calendar/fnprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:98`)
- [Print](/functions/calendar/print) (`WIN31/APPS/CALENDAR/CALPRINT.C:144`)
- [atopix](/functions/calendar/atopix) (`WIN31/APPS/CALENDAR/CALPRINT.C:336`)
- [PrintHeading](/functions/calendar/printheading) (`WIN31/APPS/CALENDAR/CALPRINT.C:557`)
- [PrintBlankLn](/functions/calendar/printblankln) (`WIN31/APPS/CALENDAR/CALPRINT.C:592`)
- [PrintLine](/functions/calendar/printline) (`WIN31/APPS/CALENDAR/CALPRINT.C:608`)
- [PrintHeaderFooter](/functions/calendar/printheaderfooter) (`WIN31/APPS/CALENDAR/CALPRINT.C:650`)
- [TranslateString](/functions/calendar/translatestring) (`WIN31/APPS/CALENDAR/CALPRINT.C:707`)
- [NewPage](/functions/calendar/newpage) (`WIN31/APPS/CALENDAR/CALPRINT.C:882`)
- [BeginPrint](/functions/calendar/beginprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:902`)
- [EndPrint](/functions/calendar/endprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:950`)
- [FnProcAbortPrint](/functions/calendar/fnprocabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:977`)
- [FnDlgAbortPrint](/functions/calendar/fndlgabortprint) (`WIN31/APPS/CALENDAR/CALPRINT.C:1001`)
- [DestroyAbortWnd](/functions/calendar/destroyabortwnd) (`WIN31/APPS/CALENDAR/CALPRINT.C:1037`)
- [CalPrintAlert](/functions/calendar/calprintalert) (`WIN31/APPS/CALENDAR/CALPRINT.C:1045`)
- [GetPrinterDC](/functions/calendar/getprinterdc) (`WIN31/APPS/CALENDAR/CALPRINT.C:1077`)
- [IsDefaultPrinterStillValid](/functions/calendar/isdefaultprinterstillvalid) (`WIN31/APPS/CALENDAR/CALPRINT.C:1142`)
