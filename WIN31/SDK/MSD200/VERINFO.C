/*********************************************************************
 * Microsoft Diagnostics Version 2.0
 *
 * A diagnostic utility to detect as much useful information about a
 *   customer's computer system as is possible.
 *
 * Microsoft Diagnostics:  We detect the World.
 *
 * VERINFO.C - Source file for determining file versions.
 ********************************************************************/


/* Include Files */

#include "msd.h"


/*********************************************************************
 * GetFileVersion - Gets the version information from a file.
 *
 * pszFilename  - Filename from which to get the version information.
 * fMinimumInfo - Gets minimum version information when TRUE.
 *
 * Returns:  Pointer to version information, NULL if an error occured.
 *********************************************************************/

BYTE * GetFileVersion (PSZ pszFilename, BOOL fMinimumInfo)
{
  WORD  wSize;        /* Size of the file's version info              */
  DWORD dwHandle;     /* Handle returned by GetFileVersionInfoSize    */
  BYTE * pVer;        /* File version info structure                  */
  BYTE * pVer32;      /* File version info structure (32 bit aligned) */
  BOOL fReturnValue;  /* Return value from GetFileVersionInfo         */


  /* Determine the size of the version info structure */
  wSize = (WORD) GetFileVersionInfoSize ((CHAR  FAR *) pszFilename,
                                         (DWORD FAR *) &dwHandle);
  if (wSize == 0)
    return (NULL);


  /* Allocate the memory required for the "structure" */
  pVer = malloc (wSize + 4);
  if (pVer == NULL)
    return (NULL);


  /* Align the pointer on 32 bits */
  pVer32 = DWORDUP (pVer);


  /* Get the version information */
  fReturnValue = GetFileVersionInfo ((CHAR FAR *) pszFilename, dwHandle,
                                     (DWORD) wSize, (BYTE FAR *) pVer32);


  /* Return the value */
  if (fReturnValue == FALSE)
    {
      free (pVer);
      return (NULL);
    }
  else
    return (pVer);
}


/*********************************************************************
 * SprintFileVersion - Put the version information into displayable
 *                     strings.
 *
 * pszFilename  - Filename from which to get the version information.
 * fMinimumInfo - Gets minimum version information when TRUE.
 *
 * Returns:  Pointer to array of strings, NULL if an error occured.
 *********************************************************************/

PSZ * SprintFileVersion (BYTE * pVer)
{
  PSZ  *ppszStrings;  /* Pointer to string pointer array          */
  WORD wMaxFree;      /* Maximum number of free bytes to allocate */
  WORD wNmbrStrings;  /* Number of string pointers available      */
  WORD wNmbrChars;    /* Number of character pointers available   */
  WORD wCharCount = 0;/* Total number of chars stored in memory   */
  WORD i = 0;         /* Looping variable                         */
  WORD wStringLen;    /* Length of a string                       */
  WORD * pWord;       /* WORD pointer                             */
  CHAR chBuffer[80];  /* Local character buffer                   */
  WORD wAlignColumn = 19; /* Alignment column                     */
  BYTE * pVer2 = pVer;    /* Original pointer value               */

  /* Values for the VS_VERSION_INFO "structure" */

  WORD wTotLength;          /* Length of VS_VERSION_BLOCK (w/out padding) */
  WORD wValLength;          /* Length of VS_FIXEDFILEINFO data            */
  VS_FIXEDFILEINFO *pValue; /* Pointer to VS_FIXEDFILEINFO struct         */


  /* Allocate almost all of the available memory */
  wMaxFree     = _memmax() - 2048;
  wNmbrStrings = wMaxFree / (32 + sizeof (PSZ)) + 1;
  wNmbrChars   = wMaxFree - (wNmbrStrings * sizeof (PSZ));

  if ((ppszStrings = calloc (wNmbrStrings, sizeof (PSZ))) != NULL)
    ppszStrings[0] = malloc (wNmbrChars);

  if (ppszStrings == NULL || ppszStrings[0] == NULL)
    {
      free (ppszStrings);
      OutOfMemory();
      return (NULL);
    }


  /* Interpret the version information */
  {
    /* Align pVer onto a 32 bit boundary */
    pVer = DWORDUP (pVer);

    /* Get wTotLength and wValLength */
    pWord = (WORD *) pVer;
    wTotLength = *pWord;
    wValLength = *(++pWord);

    /* Key */
    strcpyAlign (ppszStrings[i], "Key: ", wAlignColumn);
    strcat (ppszStrings[i], &pVer[4]);
    PrepNextString (ppszStrings, i);
    wCharCount += strlen (ppszStrings[i++]) + 1;


    /* Find VS_FIXEDFILEINFO data */
    wStringLen = strlen (&pVer[4]);
    pVer = &pVer[4 + wStringLen + 1];
    pVer = DWORDUP (pVer);
    pValue = (VS_FIXEDFILEINFO *) pVer;


    /* Interpret the VS_FIXEDFILEINFO data */

    /* Signature */
    strcpyAlign (ppszStrings[i], "Signature: ", wAlignColumn);
    sprintf (chBuffer, "%04X%04X",
             FP_SEG (pValue->dwSignature),
             FP_OFF (pValue->dwSignature));
    strcat (ppszStrings[i], chBuffer);
    PrepNextString (ppszStrings, i);
    wCharCount += strlen (ppszStrings[i++]) + 1;


    /* Structure version */
    strcpyAlign (ppszStrings[i], "Structure Version: ", wAlignColumn);
    sprintf (chBuffer, "%u.%u",
             FP_SEG (pValue->dwStrucVersion),
             FP_OFF (pValue->dwStrucVersion));
    strcat (ppszStrings[i], chBuffer);
    PrepNextString (ppszStrings, i);
    wCharCount += strlen (ppszStrings[i++]) + 1;


    /* File Version */
    strcpyAlign (ppszStrings[i], "File Version: ", wAlignColumn);
    sprintf (chBuffer, "%u.%u.%u.%u",
             FP_SEG (pValue->dwFileVersionMS),
             FP_OFF (pValue->dwFileVersionMS),
             FP_SEG (pValue->dwFileVersionLS),
             FP_OFF (pValue->dwFileVersionLS));
    strcat (ppszStrings[i], chBuffer);
    PrepNextString (ppszStrings, i);
    wCharCount += strlen (ppszStrings[i++]) + 1;


    /* Product Version */
    strcpyAlign (ppszStrings[i], "Product Version: ", wAlignColumn);
    sprintf (chBuffer, "%u.%u.%u.%u",
             FP_SEG (pValue->dwProductVersionMS),
             FP_OFF (pValue->dwProductVersionMS),
             FP_SEG (pValue->dwProductVersionLS),
             FP_OFF (pValue->dwProductVersionLS));
    strcat (ppszStrings[i], chBuffer);
    PrepNextString (ppszStrings, i);
    wCharCount += strlen (ppszStrings[i++]) + 1;


    /* File Flags */
    strcpyAlign (ppszStrings[i], "File Flags: ", wAlignColumn);

    if (VS_FF_DEBUG & pValue->dwFileFlagsMask & pValue->dwFileFlags)
      strcat (ppszStrings[i], "Debug ");

    if (VS_FF_INFOINFERRED & pValue->dwFileFlagsMask & pValue->dwFileFlags)
      strcat (ppszStrings[i], "Inferred ");

    if (VS_FF_PATCHED & pValue->dwFileFlagsMask & pValue->dwFileFlags)
      strcat (ppszStrings[i], "Patched ");

    if (VS_FF_PRERELEASE & pValue->dwFileFlagsMask & pValue->dwFileFlags)
      strcat (ppszStrings[i], "Prerelease ");

    if (VS_FF_PRIVATEBUILD & pValue->dwFileFlagsMask & pValue->dwFileFlags)
      strcat (ppszStrings[i], "Private-Build ");

    if (VS_FF_SPECIALBUILD & pValue->dwFileFlagsMask & pValue->dwFileFlags)
      strcat (ppszStrings[i], "Special-Build ");

    PrepNextString (ppszStrings, i);
    wCharCount += strlen (ppszStrings[i++]) + 1;


    /* File Operating System */
    strcpyAlign (ppszStrings[i], "File Operating System: ", wAlignColumn);

    if ((VOS_UNKNOWN & pValue->dwFileOS) == 0)
      strcat (ppszStrings[i], "Unknown");

    if (VOS_DOS & pValue->dwFileOS)
      strcat (ppszStrings[i], "MS-DOS");

    if (VOS_OS216 & pValue->dwFileOS)
      strcat (ppszStrings[i], "16 Bit OS/2");

    if (VOS_OS232 & pValue->dwFileOS)
      strcat (ppszStrings[i], "32 Bit OS/2");

    if (VOS_NT & pValue->dwFileOS)
      strcat (ppszStrings[i], "MS-NT");

    /* Add a separator if an extention is used
    if ((VOS_BASE & pValue->dwFileOS) != 0)
      strcat (ppszStrings[i], " - ");

    if (VOS_WINDOWS16 & pValue->dwFileOS)
      strcat (ppszStrings[i], "16 Bit Windows");

    if (VOS_PM16 & pValue->dwFileOS)
      strcat (ppszStrings[i], "16 Bit Presentation Manager");

    if (VOS_PM32 & pValue->dwFileOS)
      strcat (ppszStrings[i], "32 Bit Presentation Manager");

    if (VOS_WINDOWS32 & pValue->dwFileOS)
      strcat (ppszStrings[i], "32 Bit Windows");

    PrepNextString (ppszStrings, i);
    wCharCount += strlen (ppszStrings[i++] + 1;


    /* File Type */
    strcpyAlign (ppszStrings[i], "File Type: ", wAlignColumn);

    switch (pValue->dwFileType)
      {
        case VFT_UNKNOWN:
          strcat (ppszStrings[i], "Unknown");
          break;

        case VFT_APP:
          strcat (ppszStrings[i], "Application");
          break;

        case VFT_DLL:
          strcat (ppszStrings[i], "Dynamic Link Library");
          break;

        case VFT_DRV:
          switch (pValue->dwFileSubtype)
            {
              case VFT_UNKNOWN:
                strcat (ppszStrings[i], "Unknown");
                break;

              case VFT2_DRV_PRINTER:
                strcat (ppszStrings[i], "Printer");
                break;

              case VFT2_DRV_KEYBOARD:
                strcat (ppszStrings[i], "Keyboard");
                break;

              case VFT2_DRV_LANGUAGE:
                strcat (ppszStrings[i], "Language");
                break;

              case VFT2_DRV_DISPLAY:
                strcat (ppszStrings[i], "Display");
                break;

              case VFT2_DRV_MOUSE:
                strcat (ppszStrings[i], "Pointing Device");
                break;

              case VFT2_DRV_NETWORK:
                strcat (ppszStrings[i], "Network");
                break;

              case VFT2_DRV_SYSTEM:
                strcat (ppszStrings[i], "System");
                break;

              case VFT2_DRV_INSTALLABLE:
                strcat (ppszStrings[i], "Installable");
                break;

              case VFT2_DRV_SOUND:
                strcat (ppszStrings[i], "Sound");
                break;

              default:
                strcat (ppszStrings[i], "Unknown");
                break;
            }

          strcat (ppszStrings[i], " Driver");
          break;

        case VFT_FONT:
          switch (pValue->dwFileSubtype)
            {
              case VFT2_UNKNOWN:
                strcat (ppszStrings[i], "Unknown Font Type");
                break;

              case VFT2_FONT_RASTER:
                strcat (ppszStrings[i], "Raster Font");
                break;

              case VFT2_FONT_VECTOR:
                strcat (ppszStrings[i], "Vector Font");
                break;

              case VFT2_FONT_TRUETYPE:
                strcat (ppszStrings[i], "True Type Font");
                break;

              default:
                strcat (ppszStrings[i], "Unknown Font Type");
                break;
            }
          break;

        case VFT_VXD:
          strcat (ppszStrings[i], "VxD");
          break;

        case VFT_STATIC_LIB:
          strcat (ppszStrings[i], "Static Library");
          break;

        default:
          strcat (ppszStrings[i], "Unknown");
      }

    PrepNextString (ppszStrings, i);
    wCharCount += strlen (ppszStrings[i++]) + 1;


    /* File date */

    /* This will have to wait until I learn how to calculate */
    /*   the number of 100-nanosecond intervals have occured */
    /*   since midnight, January 1, 1601 (the NT standard    */
    /*   time/date stamp).                                   */
  }

  {
    /* String information */

    WORD wSfiTotLength;     /* StringFileInfo total length              */
    WORD wSfiValLength;     /* StringFileInfo value length              */
    BYTE * pSfiVer;         /* Pointer to start of StringFileInfo block */


    /* Add a blank line */
    ppszStrings[i][0] = '\0';
    PrepNextString (ppszStrings, i);
    wCharCount += strlen (ppszStrings[i++]) + 1;


    /* Set pVer to point to StringFileInfo */
    pVer += sizeof (VS_FIXEDFILEINFO);
    pVer = DWORDUP (pVer);
    pSfiVer = pVer;

    /* Set the length variables */
    pWord = (WORD *) pVer;
    wSfiTotLength = *pWord;
    wSfiValLength = *(++pWord);
    pVer += 4;

    /* Add "StringFileInfo" */
    strcpy (ppszStrings[i], pVer);
    PrepNextString (ppszStrings, i);
    wCharCount += strlen (ppszStrings[i++]) + 1;

    /* Point to the first child */
    pVer += strlen (pVer) + 1;
    pVer = DWORDUP (pVer);


    /* Get the String Table Blocks */
    while (pVer < &pSfiVer[wSfiTotLength])
      {
        WORD wStTotLength;    /* StringTable total length              */
        WORD wStValLength;    /* StringTable value length              */
        WORD wLanguageId;     /* Language ID of string info block      */
        WORD wCodePage;       /* CodePage of string info block         */
        WORD u;               /* Index variable                        */
        BYTE * pStVer = pVer; /* Pointer to start of StringTable block */


        /* Set the length variables */
        pWord = (WORD *) pVer;
        wStTotLength = *pWord;
        wStValLength = *(++pWord);
        pVer += 4;

        /* Interpret the 8 digit hex number */
        strncpy (chBuffer, pVer, 4);
        chBuffer[4] = ' ';
        strncpy (&chBuffer[5], &pVer[4], 4);
        chBuffer[9] = '\0';
        sscanf (chBuffer, "%x %x", &wLanguageId, &wCodePage);

        /* Determine the Language ID */
        strcpy (ppszStrings[i], "Microsoft Language ID: ");
        for (u = 0;
             u < MAX_LANGUAGE_IDS && rgLang[u].wLanguageId != wLanguageId;
             ++u)
          ;

        strcat (ppszStrings[i], rgLang[u].pszLanguageId);
        PrepNextString (ppszStrings, i);
        wCharCount += strlen (ppszStrings[i++]) + 1;

        /* Determine the CodePage */
        strcpy (ppszStrings[i], "Windows CodePage: ");
        for (u = 0;
             u < MAX_CODEPAGE && rgCP[u].wCodePage != wCodePage;
             ++u)
          ;

        strcat (ppszStrings[i], rgCP[u].pszCodePage);
        PrepNextString (ppszStrings, i);
        wCharCount += strlen (ppszStrings[i++]) + 1;


        /* Point to the first child */
        pVer += strlen (pVer) + 1;
        pVer = DWORDUP (pVer);


        /* Get the String blocks */
        while (pVer < &pStVer[wStTotLength])
          {
            CHAR chBuffer[80];    /* String buffer                    */
            WORD wSTotLength;     /* StringTable total length         */
            WORD wSValLength;     /* StringTable value length         */
            BYTE * pSVer = pVer;  /* Pointer to start of String block */


            /* Set the length variables */
            pWord = (WORD *) pVer;
            wSTotLength = *pWord;
            wSValLength = *(++pWord);
            pVer += 4;

            /* Add the key string */
            strcpy (chBuffer, pVer);
            strcat (chBuffer, ": ");
            wAlignColumn = max (wAlignColumn, strlen (chBuffer));
            strcpyAlign (ppszStrings[i], chBuffer, wAlignColumn);

            /* Add the value string */
            pVer += strlen (pVer) + 1;
            pVer = DWORDUP (pVer);
            strcat (ppszStrings[i], pVer);
            PrepNextString (ppszStrings, i);
            wCharCount += strlen (ppszStrings[i++]) + 1;

            /* Point to the next sibling */
            pVer = pSVer + wSTotLength;
            pVer = DWORDUP (pVer);
          }
      }
  }

  /* The last string must be a NULL pointer */
  ppszStrings[i] = NULL;


  /* Free up what memory we can */
  _expand (ppszStrings, (i + 1) * sizeof (PSZ));
  _expand (ppszStrings[0], wCharCount);

  return (ppszStrings);
}
