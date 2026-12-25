#include  <os2.h>
#include  "..\fd_lib\os_spe.h"

#include  "pmifi.h"
#include  "FixMath.h"
#include  "fixmath.h"
#include  "FSCdefs.h"
#include  "sfnt.h"
#include  "fnt.h"
#include  "sc.h"
#include  "fsglue.h"
#include  "fd_royal.h"
#include  "..\fd_lib\fd_file.h"

#define   NO_DLL

#define   CONVERT_BUFSIZE    (8 * 1024)

// public functions

static PFILE CheckHeader (PSZ pszFileName);

#ifndef   NO_DLL

// Dll header structs

#endif

/*
**  Requests that the Font Driver claim this font file as one that
**  it can use.
*/

LONG FDENTRY2 FdClaimFontFile (PSZ pszFileName)
{
  PFILE     fp;

  if (fp = CheckHeader (pszFileName))
  {
    close (fp);
    return 1;
  }
  return 0;
}

/*
**
**  Requests that the font driver install the distribution font
**  data file to the directory specified in pszDestDir. At this
**  time, the font driver will be able to do any conversions
**  necessary to prepare the file for use. The font driver
**  should return the new name of the file in the 256 byte
**  buffer pointed to by pszName.
**
**  If pszDestDir and pszName are both NULL, then the font
**  driver should remove the installed files at pszSrc.
**
*/

LONG FDENTRY2 FdConvertFontFile (PSZ pszSrc, PSZ pszDestDir, PSZ pszName)
{
  PFILE                 fpSrc, fpDest;
  unsigned int          Size, cFileName, cFileName2;
  char                  *pDatas;
  PSZ                   psz;
  PSZ                   psz2;

    // Add or remove the font
  if (!pszDestDir)
    return remove (pszSrc) ? -1 : 0;

    // Check the file name
  if ((fpSrc = CheckHeader (pszSrc)) == NULL)
    RET_ERROR (ERROR, PMERR_NOT_A_FONT_FILE, LONG);

    // build the target file name
  strcpy (pszName, pszDestDir);
  for (psz = psz2 = pszSrc + strlen (pszSrc) - 1; *psz != '\\'; psz--)
    if (*psz == '.')
      psz2 = psz;
  cFileName = (psz2 - psz);
  cFileName2 = strlen (pszName);
  memcpy (pszName + cFileName2, psz, cFileName);
  *(pszName + (cFileName + cFileName2)) = '\0';
  strcat (pszName, ".ttf");

    // Open the destination font file
  if ((fpDest = open (pszName, O_RDWR | OF_SHARE_EXCLUSIVE)) == NULL)
    RET_ERROR (ERROR, PMERR_BASE_ERROR, LONG);

    // Allocate the space for this font file
  if ((pDatas = fs_malloc (CONVERT_BUFSIZE)) == NULL)
  {
    close (fpSrc);
    RET_ERROR (ERROR, PMERR_BASE_ERROR, LONG);
  }

    // copy the source file onto the destination
  lseek (fpDest, 0, SEEK_SET);

  for (Size = CONVERT_BUFSIZE; Size; )
  {
    Size = read (fpSrc, pDatas, Size);
    Size = write (fpDest, pDatas, Size);
  }

  fs_free (pDatas);
  close (fpSrc);
  close (fpDest);
  return 0;
}

  // Check the file name
PFILE CheckHeader (PSZ pszFile)
{
  unsigned            i;
  PFILE               fp;
  ULONG               ulHeaderData [2];
  unsigned            cTables;
  sfnt_OffsetTable    OffsetTable;
  sfnt_DirectoryEntry Table;

  if ((fp = open (pszFile, O_RDONLY | OF_SHARE_DENY_WRITE)) == NULL)
    return fp;

  read (fp, &OffsetTable, sizeof (OffsetTable) - sizeof (sfnt_DirectoryEntry));
  cTables = (int) SWAPW (OffsetTable.numOffsets);

  for ( i = 0; i < cTables && i < 40; i++)
  {
    read (fp, &Table, sizeof (Table));
    if (Table.tag == tag_FontHeader)
    {
      lseek (fp, FSWAPL (Table.offset) + 12, SEEK_SET);
      read (fp, &ulHeaderData, sizeof (ulHeaderData));
      lseek (fp, 0, SEEK_SET);

      if (FSWAPL (ulHeaderData [0]) == SFNT_MAGIC)
        return fp;

      break;
    }
  }

  close (fp);
  return NULL;
}
