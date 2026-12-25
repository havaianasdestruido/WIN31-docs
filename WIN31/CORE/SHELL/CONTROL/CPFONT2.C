#include  <windows.h>
#include  "cpfont2.h"
#define NEW_FONT_VERSION  0x0300
#define DEBUGMSGS 0

short NEAR GetFontInfo(HANDLE, HANDLE);
LPSTR NEAR PASCAL FindNextFont(LPLOGFONT, LPSTR);

#ifdef ROM
HANDLE FAR PASCAL IsROMModule(LPSTR lpName, BOOL fSelector);
#endif

/**************************Public*Routine*******************************\
*
* This routine is called to set up all fonts from the FON file passed.
* The handle returned is a handle to global memory containing LOGFONT
* structures, the number of structures contained returned in the short
* integer pointed to by the second parameter.
*
* in:
*	szFontFile font file name
* out:
*	pNumFonts
*
* NOTE: there must be matching pairs of InspectFontFile() and
*	PassedInspection() on each font so module counts don't
*	get all fucked up!
*
\***********************************************************************/

HANDLE NEAR PASCAL InspectFontFile(LPSTR lpszFontFile, int FAR *lpNumFonts)
{
  HANDLE      hlpLOGFONT;
  WORD        nFonts;
  HANDLE      hModule;
  OFSTRUCT os;

  nFonts = 0;
#ifdef ROM
  if (IsROMModule(lpszFontFile, FALSE) ||
       (OpenFile(lpszFontFile, &os, OF_EXIST) != -1) )
#else
  if (OpenFile(lpszFontFile, &os, OF_EXIST) != -1)
#endif
    {
      if (nFonts = AddFontResource(lpszFontFile))
        {
          if (hlpLOGFONT = GlobalAlloc(GMEM_MOVEABLE, (DWORD)(nFonts * sizeof(LOGFONT))))
            {
              if ((hModule = LoadLibrary(lpszFontFile)) > 32)
                {
                  nFonts = GetFontInfo(hModule, hlpLOGFONT);
                  FreeLibrary(hModule);
                }
              if (!nFonts || !hModule)
                  GlobalFree(hlpLOGFONT);
            }
        }
    }
  
  return ((*lpNumFonts = nFonts) ? hlpLOGFONT : 0);
}

/*
BOOL PassedInspection(hLogFonts, szFileName)

This function takes a handle to memory containing the information
obtained through a call to InspectFontFile, as well as the filename
where the information was retrieved.  If the handle is null,
InspectFontFile did not increase the reference count and as such the
count should not be decreased.
*/

HANDLE NEAR PASCAL PassedInspection(HANDLE hLogicalFont, LPSTR lpszFileName)
{
  if (hLogicalFont)
    {
      GlobalFree(hLogicalFont);
      RemoveFontResource(lpszFileName);
    }
  return(hLogicalFont);
}


// copy the font dir LOGFONT structures from hModule into the
// memory block hlpLOGFONT and return the count of fonts copied

short NEAR GetFontInfo(HANDLE hModule, HANDLE hlpLOGFONT)
{
  short nCount, nFonts;
  HANDLE      hResource;
  LPSTR       lpFontDir;
  LPLOGFONT   lpLOGFONT;

  nCount = 0;

  /* Read Font Directory */
  hResource = FindResource(hModule, "fontdir", RT_FONTDIR);
  if (!hResource)
      return 0;

  hResource = LoadResource(hModule, hResource);

  if (lpFontDir = GlobalLock(hResource))
    {
/* First word is number of fonts, skip to first font resource name */
      nFonts = * (short FAR *) lpFontDir;

      lpFontDir += 2;

      lpLOGFONT = (LPLOGFONT)GlobalLock(hlpLOGFONT);
      
/* Enumerate through each font and pass a pointer to the fontdir info  */
      while (nCount < nFonts)
        {
          if (!(lpFontDir = FindNextFont(lpLOGFONT, lpFontDir)))
            {
              nCount = 0;
              break;
            }
          lpLOGFONT++;
          nCount++;
        }

      GlobalUnlock(hlpLOGFONT);
      
      GlobalUnlock(hResource);
    }
  FreeResource(hResource);
  return nCount;
}


/**************************Public*Routine*******************************\
* LPSTR NEAR PASCAL FindNextFont(lpLOGFONT, lpFDirEntry)
* LPLOGFONT   lpLOGFONT;
* LPSTR       lpFDirEntry;
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*      01-Jan-1985 12:00:00 -by-    McGregor
* Edited
*         1984 12:00:00 -by-    Ed Mills
* Creation
\***********************************************************************/

LPSTR NEAR PASCAL FindNextFont(LPLOGFONT lpFontEntry, LPSTR lpFDirEntry)
{
  FFH FAR *lpFFH;
  LPSTR lpch;
  int count;
  HDC hdc;

/*
  The lpFDirEntry is a string corresponding to the resource
  index (two bytes) prepended to an Fontdefs.h FFH structure, with device
  and face name strings appended
  */

  lpFFH = (FFH FAR *) (lpFDirEntry + 2);

/* Check the version number.  */

  if ((lpFFH->dfVersion != FONT_MAN_VERSION) && 
      (lpFFH->dfVersion != SMART_FONT_VERSION) && 
      (lpFFH->dfVersion != NEW_FONT_VERSION))
      return NULL;

  // if this is a TT font slam in 24pts for the default height
  if ((lpFFH->dfType & 0x00FF) == 3) {
      hdc = GetDC(NULL);
      lpFontEntry->lfHeight = -MulDiv(24, GetDeviceCaps(hdc, LOGPIXELSY), 72);
      ReleaseDC(NULL, hdc);
      lpFontEntry->lfWidth = 0;
  } else {
      lpFontEntry->lfHeight = lpFFH->dfPixHeight;
      lpFontEntry->lfWidth = lpFFH->dfAvgWidth;
  }

  // lpFontEntry->lfWidth = 0;	// lpFFH->dfAvgWidth;
  lpFontEntry->lfEscapement = 0;
  lpFontEntry->lfOrientation = 0;
  lpFontEntry->lfWeight = lpFFH->dfWeight;
  lpFontEntry->lfItalic = lpFFH->dfItalic;
  lpFontEntry->lfUnderline = lpFFH->dfUnderline;
  lpFontEntry->lfStrikeOut = lpFFH->dfStrikeOut;
  lpFontEntry->lfCharSet = lpFFH->dfCharSet;
  lpFontEntry->lfOutPrecision = OUT_DEFAULT_PRECIS;
  lpFontEntry->lfClipPrecision = CLIP_DEFAULT_PRECIS;
  lpFontEntry->lfQuality = DEFAULT_QUALITY;

  // convert dfPitchAndFamily to lfPitchAndFamily
  lpFontEntry->lfPitchAndFamily = (lpFFH->dfPitchAndFamily & 0xF1) + 1;

  /* Check if device is intended for use on the display */
  if (((FFH FAR * )lpFFH)->dfDevice != 0)
    {
      /* Should the device name be compared if dfDevice != 0?? */
      return(0);
    }

/* Set lpFDirEntry to point to the face name.  */
  lpFDirEntry += sizeof(FFH) + 2;

/* skip over device name string */
  while (*lpFDirEntry++ != '\0') 
      ;

  lpch = lpFontEntry->lfFaceName;
  count = 0;
  while ((count < LF_FACESIZE) && *lpFDirEntry) {
      *lpch++ = *lpFDirEntry++;
      count++;
  }
  *lpch = 0;
  lpFDirEntry++;

  return lpFDirEntry;
}
