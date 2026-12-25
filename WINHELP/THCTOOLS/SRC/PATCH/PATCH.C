/*****************************************************************************
*                                                                            *
*  PATCH.C                                                                   *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Patch the module name and the description string in a new .EXE header.    *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  RobertBu                                                  *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created ??/??/90 by RobertBu
*
*  20-Sep-1990	leon	Changed the way strings are replaced. Rather than
*			Stuffing a shorter string, we NULL-pad.
*
*****************************************************************************/

/* Note:  Base on code written by ToddLa */

#include <dos.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <process.h>

#include "newexe.h"


/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

typedef unsigned char  BYTE;
typedef unsigned short WORD;
typedef unsigned long  DWORD;
typedef int            BOOL;

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define MAJOR_VERSION   0
#define MINOR_VERSION   1
#define SVERSION        "0.1"

#define MAX_STRING 255
                                        /* Return code for wSetEXEInfo()    */
#define wSUCCESS      0                 /* successful                       */
#define wNOTEXE       1                 /* not a .EXE                       */
#define wNOTNEWEXE    2                 /* not a new type .EXE              */
#define wREADERR      3                 /* read error                       */
#define wOVERFLOW     4                 /* patch string is too long         */
#define wWRITEERR     5                 /* problem writing into file        */

                                        /* Commands for wSetEXEInfo()       */
#define wEXENAME      0                 /* Patch the .EXE name              */
#define wEXEDESCRIP   1                 /* Patch the description            */

                /* ############### ERRORS #############*/
#define ERR_NO_ERROR          0
#define ERR_OPEN              1
#define ERR_NOTEXE            2
#define ERR_NOTNEWEXE         3
#define ERR_READERR           4
#define ERR_OVERFLOW          5
#define ERR_WRITEERR          6

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

WORD near pascal wSetEXEInfo(int, char *, WORD);
WORD near pascal wCalcEXECksum(int);
void near pascal Error(int, char *, long);
void cdecl main(int, char **);

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

                                        /* Table for outputing errors       */
static char *ErrorTable[] = {
            "",                                              /*  0  */
        "Unable to open specified file: %s",                 /*  1  */
        "The file %s is not a valid .EXE",                   /*  2  */
        "The file %s does not contain a new .EXE header",    /*  3  */
        "Failure reading file %s",                           /*  4  */
        "The patch string is longer than the original",      /*  5  */
        "Problem writing into %s - file may be damaged",     /*  6  */
 };

static char szNulls[128] = {0};


/***************************************************************************
 *
 -  Name:       wSetEXEInfo
 -
 *  Purpose:    This function replaces a string in a new .EXE header
 *
 *  Arguments:  fh     - file handle of file to replace
 *              sz     - string to insert
 *              fWhich - which item to replace.  Can be wEXENAME for
 *                       .EXE name or can be wEXEDESCRIP for .EXE
 *                       description.
 *
 *  Returns:    wSUCCESS     - successful
 *              wNOTEXE      - not a .EXE
 *              wNOTNEWEXE   - not a new .EXE
 *              wREADERR     - read error
 *              wOVERFLOW    - requested patch string is too long to patch
 *
 *
 *  Notes:      Will only patch with a string that is less than or
 *              equal to the original.
 *
 ***************************************************************************/

WORD near pascal wSetEXEInfo(fh, sz, fWhich)
int fh;
char *sz;
WORD fWhich;
  {
  DWORD       off;
  WORD        iETable;                  /* Index into entry table.          */
  BYTE        cbNew;                    /* Size of the string to patch in   */
  BYTE        cbOld;                    /* Size of old string to be patched */

  char rgchBuf[MAX_STRING];

  struct exe_hdr exehdr;
  struct new_exe newexe;

  lseek(fh, 0L, SEEK_SET);

  if (read(fh, (char *)&exehdr, sizeof(struct exe_hdr)) !=
      sizeof(struct exe_hdr) ||
      exehdr.e_magic != EMAGIC)
          return wNOTEXE;               /* Not a a vaid .EXE der            */

   if (exehdr.e_lfanew == 0L)
    return wNOTNEWEXE;                  /* Invalid new .EXE                 */

  lseek(fh, exehdr.e_lfanew, SEEK_SET);

  if (read(fh, (char *)&newexe, sizeof(struct new_exe)) !=
           sizeof(struct new_exe))
    return wREADERR;                    /* Read error                       */

  if (newexe.ne_magic != NEMAGIC)
    return wNOTNEWEXE;                  /* Invalid new .EXE                 */

  switch (fWhich)
    {
    /* module name is the first entry in the resident name table */
    case wEXENAME:                      /* Module name is first entry in    */
                                        /*   the resident name table        */
        off = exehdr.e_lfanew + newexe.ne_restab;
        break;
                                        /* Description name is first entry  */
                                        /*   in the non-resident name table */
    case wEXEDESCRIP:
        off = newexe.ne_nrestab;
        break;

   default:
     assert(0);
   }

  cbNew = (BYTE)strlen(sz);                   /* Get size of new string           */

  lseek(fh, off, SEEK_SET);             /* Get size of old string           */
  if (read(fh, &cbOld, sizeof(BYTE)) != sizeof(BYTE))
     return wREADERR;
                                        /* Can only patch if old string is  */
  if (cbOld < cbNew)                    /*   bigger or equal in length      */
    return wOVERFLOW;

  if (read(fh, rgchBuf, cbOld) != cbOld)
    return wREADERR;

  rgchBuf[cbOld] = '\0';
                                        /* Get the entry table record       */
  if (read(fh, (char *)&iETable, sizeof(WORD)) != sizeof(WORD))
    return wREADERR;
                                        /* Write the new string in          */
  lseek(fh, off+1, SEEK_SET);

// Writing a shorter name causes the EXE not to run under OS/2, so instead
// we write a same-length string, and null-fill it. This seems to work under
// windows, in that it correctly recognizes multiple instances based on
// module name and such.
//

//  if (write(fh, (char *)&cbNew, sizeof(BYTE)) != sizeof(BYTE))
//    return wWRITEERR;

  if (write(fh, sz, cbNew) != cbNew)
    return wWRITEERR;

  if (cbOld>cbNew)
    if (write(fh, szNulls, cbOld-cbNew) != (cbOld-cbNew))
      return wWRITEERR;

//  if (write(fh, (char *)&iETable, sizeof(WORD)) != sizeof(WORD))
//    return wWRITEERR;

  printf("%s -> %s\n", rgchBuf, sz);

  return wSUCCESS;
  }

/*###########################################################################
################################## M A I N ##################################
###########################################################################*/

void cdecl main(argc, argv)
int argc;
char *argv[];
  {
  int fh;
  WORD rc;

  fprintf(stderr,"Microsoft (R) PATCH Version "SVERSION"\n");
  fprintf(stderr, "Copyright (C) Microsoft Corp 1990.  All rights reserved.\n\n");

  if (argc != 4)
    {
    fprintf(stderr, "Usage:  PATCH <filename> <module name> <descripton string>\n");
    fprintf(stderr, "Action: patches the module name and description string in the new .EXE header");
    exit(1);
    }
                                        /* Open the file                    */
  if ((fh = open(argv[1], O_RDWR | O_BINARY)) == -1)
    {
    Error(ERR_OPEN, argv[1], 0L);
    exit(1);
    }
                                        /* Patch the header                 */
  if ((rc = wSetEXEInfo(fh, argv[2], wEXENAME)) == wSUCCESS)
    rc = wSetEXEInfo(fh, argv[3], wEXEDESCRIP);

  if (rc != wSUCCESS)
    {
    switch(rc)
      {
      case wNOTEXE     : Error(ERR_NOTEXE    ,argv[1], 0L); break;
      case wNOTNEWEXE  : Error(ERR_NOTNEWEXE ,argv[1], 0L); break;
      case wREADERR    : Error(ERR_READERR   ,argv[1], 0L); break;
      case wWRITEERR   : Error(ERR_WRITEERR  ,argv[1], 0L); break;
      case wOVERFLOW   : Error(ERR_OVERFLOW  ,NULL,    0L); break;
      default          : assert(0);                         break;
      }
    exit(1);
    }
  exit(0);
  } /* main() */

/***************************************************************************
 *
 -  Name       Error
 -
 *  Purpose    Displays an error message
 *
 *  Arguments  n - index of message to display.
 *             p - aux. string that may be used by the message
 *             w - aux. long that may be used by the message.
 *
 *  Returns    Nothing.
 *
 ***************************************************************************/

void near pascal Error(n, p, l)
int n;
char *p;
long l;
  {
  printf("Error P100%d: ", n);
  printf(ErrorTable[n], p, l);
  }
