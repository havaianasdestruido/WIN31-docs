/**********************************************************************
 * Microsoft Diagnostics Version 2.0
 *
 * A diagnostic utility to detect as much useful information about a
 *   customer's computer system as is possible.
 *
 * Microsoft Diagnostics:  We detect the World.
 *
 * VIEWFILE.C - Source file for viewing a file.
 *********************************************************************/


/* Include Files */

#include "msd.h"


/*********************************************************************
 * ViewFile - Views the specified file.
 *
 * pszFilename - Filename to view.
 * fHexDump    - TRUE if a hex dump is requested.
 *
 * Returns: Pointer to the array of strings, NULL if an error occured.
 *********************************************************************/

PSZ * ViewFile (PSZ pszFilename, BOOL fHexDump)
{
  INT  iReturnValue;  /* Return Value from ReadLine               */
  PSZ  *ppszStrings;  /* Pointer to string pointer array          */
  WORD wMaxFree;      /* Maximum number of free bytes to allocate */
  WORD wNmbrStrings;  /* Number of string pointers available      */
  WORD wNmbrChars;    /* Number of character pointers available   */
  WORD wCharCount = 0;/* Total number of chars stored in memory   */
  WORD wLineCount = 1;/* Total number of lines stored in memory   */
  WORD i = 0;         /* Looping variable                         */
  FILE *fileInput;    /* File to view                             */


  /* Allocate almost all or the available memory */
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


  /* Read the file */
  fileInput = OpenFile (pszFilename, "rb", TRUE);

  if (fileInput == NULL)
    {
      free (ppszStrings[0]);
      free (ppszStrings);
      return (NULL);
    }

  while ((iReturnValue = ReadLine (ppszStrings[i],
                                   REPORT_WIDTH,
                                   fileInput,
                                   FALSE))        != EOF)
    {
      wCharCount += (WORD) iReturnValue;
      ++wLineCount;
      PrepNextString (ppszStrings, i++);

      if (wCharCount + (REPORT_WIDTH * 2) > wNmbrChars ||
          i + 2 > wNmbrStrings)
        {
          ShowError (MB_OK | 0x8000, "Insufficient memory to read entire file",
                     pszFilename, NULL);
          break;
        }
    }

  /* The last string must be a NULL pointer */
  ppszStrings[i] = NULL;


  /* Close the file */
  CloseFile (fileInput);


  /* Free up what memory we can */
  _expand (ppszStrings, (wLineCount + 1) * sizeof (PSZ));
  _expand (ppszStrings[0], wCharCount);

  return (ppszStrings);
}


/*********************************************************************
 * FindAndViewFile - Finds and views the specified file.
 *
 * pszFilename  - Filename to find and view.
 * fSearchFlags - Flags to use when searching.
 * fHexDump     - TRUE if a hex dump is requested.
 *
 * Returns:  TRUE if an error occured.
 *********************************************************************/

BOOL FindAndViewFile (PSZ pszFilename, BOOL fSearchFlags, BOOL fHexDump)
{
  FILE_INFO FAR * ffi;        /* File Information structure             */
  FILE_INFO FAR * ffi2;       /* 2nd File Information structure         */
  CHAR chBuffer[_MAX_PATH];   /* Local storage for fully qualified path */
  PSZ  *ppszStrings;          /* String array for file contents         */
  PWND pwndReturnValue;       /* Return value from CreateInfoWnd        */


  /* Inform the user that we are searching */
  DisplayStatus (ST_SEARCHING);

  /* Find the requested file */
  ffi = FindFile (pszFilename, NULL, fSearchFlags, '\0');

#if HEAP_DEBUG
  HeapCheck ("After FindFile");
#endif

  /* Return TRUE if no files were found */
  if (ffi == NULL || ffi->fpNextFileInfo == NULL)
    {
      FreeFileInfo (ffi);
      PostMessage (pwndStatusLine, WM_PAINT, NULL, NULL);
      return (TRUE);
    }

  /* Did we find more than one file */
  ffi2 = (FILE_INFO FAR *) ffi->fpNextFileInfo;
  if (ffi2->fpNextFileInfo != NULL)
    {
      pfiDlg = (FILE_INFO FAR *) ffi;
      if (DialogBox (&dlgViewWhichFile, ViewWhichFileDlg) == IDOK)
        strcpy (chBuffer, pszInsertFilename);
      else
        {
          FreeFileInfo (ffi);
          PostMessage (pwndStatusLine, WM_PAINT, NULL, NULL);
          return (TRUE);
        }
    }
  else
    {
      /* Single file -- put the filename into chBuffer */
      _fstrcpy (chBuffer, ffi->fpszPathToFile);
    }

  FreeFileInfo (ffi);

#if HEAP_DEBUG
  HeapCheck ("After FreeFileInfo");
#endif

  /* Read the file */
  ppszStrings = ViewFile (chBuffer, fHexDump);
  if (ppszStrings == NULL)
    {
      PostMessage (pwndStatusLine, WM_PAINT, NULL, NULL);
      return (TRUE);
    }

#if HEAP_DEBUG
  HeapCheck ("After ViewFile");
#endif

  /* Display the file in an Info Window */
  pwndReturnValue = CreateInfoWnd (chBuffer, ppszStrings, FALSE);

#if HEAP_DEBUG
  HeapCheck ("After CreateInfoWnd");
#endif

  PostMessage (pwndStatusLine, WM_PAINT, NULL, NULL);

  if (pwndReturnValue == NULL)
    return (TRUE);
  else
    return (FALSE);
}
