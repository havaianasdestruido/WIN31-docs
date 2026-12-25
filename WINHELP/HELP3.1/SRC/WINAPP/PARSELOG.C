/*****************************************************************************
*
*  PARSELOG.C
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent
*
*  This module parses the log file and creates a summary file that just lists
*  each event in a more readable and useful format.
*
******************************************************************************
*
*  Testing Notes
*
*  This whole module is for testing, usability testing that is.
*
******************************************************************************
*
*  General Notes
*
*  This file is a stand alone tool that does not use any of the Help include
*  files.  I have tried to keep to most of the Hungarian naming conventions
*  regardless.
*
******************************************************************************
*
*  Current Owner:  w-bethf
*
******************************************************************************
*
*  Released by Development:
*
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created 07/26/90 by w-bethf
*
*  01/02/90  JohnD  Sample revision history comment.
*
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Includes                                     *
*                                                                            *
*****************************************************************************/

#include <stdio.h>
#include <string.h>
#include <malloc.h>
#include <process.h>
#include <stdlib.h>
#include <io.h>
#include <errno.h>
#include <time.h>

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define cchMaxPathName 144

/* Window Messages */
#define WM_NULL	               0x0000
#define WM_CREATE	             0x0001
#define WM_DESTROY             0x0002
#define WM_MOVE	               0x0003
#define WM_SIZEWAIT	           0x0004
#define WM_SIZE	               0x0005
#define WM_ACTIVATE	           0x0006
#define WM_SETFOCUS	           0x0007
#define WM_KILLFOCUS           0x0008
#define WM_SETVISIBLE	         0x0009
#define WM_ENABLE	             0x000A
#define WM_SETREDRAW           0x000B
#define WM_SETTEXT             0x000C
#define WM_GETTEXT             0x000D
#define WM_GETTEXTLENGTH       0x000E
#define WM_PAINT               0x000F
#define WM_CLOSE               0x0010
#define WM_QUERYENDSESSION     0x0011
#define WM_QUIT	               0x0012
#define WM_QUERYOPEN           0x0013
#define WM_ERASEBKGND	         0x0014
#define WM_SYSCOLORCHANGE      0x0015
#define WM_ENDSESSION	         0x0016
#define WM_SYSTEMERROR         0x0017
#define WM_SHOWWINDOW	         0x0018
#define WM_CTLCOLOR	           0x0019
#define WM_WININICHANGE	       0x001A
#define WM_DEVMODECHANGE       0x001B
#define WM_ACTIVATEAPP         0x001C
#define WM_FONTCHANGE	         0x001D
#define WM_TIMECHANGE	         0x001E
#define WM_CANCELMODE	         0x001F
#define WM_SETCURSOR           0x0020
#define WM_MOUSEACTIVATE       0x0021
#define WM_CHILDACTIVATE       0x0022
#define WM_QUEUESYNC           0x0023
#define WM_GETMINMAXINFO       0x0024
#define WM_PAINTICON           0x0026
#define WM_ICONERASEBKGND      0x0027
#define WM_NEXTDLGCTL	         0x0028
#define WM_ALTTABACTIVE        0x0029
#define WM_SPOOLERSTATUS       0x002A
#define WM_DRAWITEM            0x002B
#define WM_MEASUREITEM         0x002C
#define WM_DELETEITEM          0x002D
#define WM_VKEYTOITEM          0x002E
#define WM_CHARTOITEM          0x002F
#define WM_SETFONT             0x0030
#define WM_GETFONT             0x0031

#define WM_FILESYSCHANGE       0x0034
#define WM_ISACTIVEICON        0x0035
#define WM_QUERYPARKICON       0x0036
#define WM_QUERYDRAGICON       0x0037

#define WM_COMPAREITEM         0x0039
#define WM_TESTING             0x0040
#define WM_COMPACTING          0x0041

#define WM_NCCREATE	           0x0081
#define WM_NCDESTROY           0x0082
#define WM_NCCALCSIZE	         0x0083
#define WM_NCHITTEST           0x0084
#define WM_NCPAINT             0x0085
#define WM_NCACTIVATE          0x0086
#define WM_GETDLGCODE	         0x0087
#define WM_SYNCPAINT           0x0088
#define WM_SYNCTASK	           0x0089
#define WM_NCMOUSEMOVE         0x00A0
#define WM_NCLBUTTONDOWN       0x00A1
#define WM_NCLBUTTONUP         0x00A2
#define WM_NCLBUTTONDBLCLK     0x00A3
#define WM_NCRBUTTONDOWN       0x00A4
#define WM_NCRBUTTONUP         0x00A5
#define WM_NCRBUTTONDBLCLK     0x00A6
#define WM_NCMBUTTONDOWN       0x00A7
#define WM_NCMBUTTONUP         0x00A8
#define WM_NCMBUTTONDBLCLK     0x00A9

#define WM_KEYFIRST	           0x0100
#define WM_KEYDOWN             0x0100
#define WM_KEYUP               0x0101
#define WM_CHAR	               0x0102
#define WM_DEADCHAR	           0x0103
#define WM_SYSKEYDOWN	         0x0104
#define WM_SYSKEYUP	           0x0105
#define WM_SYSCHAR             0x0106
#define WM_SYSDEADCHAR         0x0107
#define WM_YOMICHAR	           0x0108
#define WM_KEYLAST             0x0108

#define WM_CONVERTREQUEST      0x010A
#define WM_CONVERTRESULT       0x010B
#define WM_INITDIALOG	         0x0110
#define WM_COMMAND             0x0111
#define WM_SYSCOMMAND	         0x0112
#define WM_TIMER               0x0113
#define WM_HSCROLL             0x0114
#define WM_VSCROLL             0x0115
#define WM_INITMENU	           0x0116
#define WM_INITMENUPOPUP       0x0117
#define WM_SYSTIMER	           0x0118
#define WM_MENUSELECT	         0x011F
#define WM_MENUCHAR	           0x0120
#define WM_ENTERIDLE           0x0121

#define WM_LBTRACKPOINT        0x0131

#define WM_MOUSEFIRST	         0x0200
#define WM_MOUSEMOVE           0x0200
#define WM_LBUTTONDOWN         0x0201
#define WM_LBUTTONUP           0x0202
#define WM_LBUTTONDBLCLK       0x0203
#define WM_RBUTTONDOWN         0x0204
#define WM_RBUTTONUP           0x0205
#define WM_RBUTTONDBLCLK       0x0206
#define WM_MBUTTONDOWN         0x0207
#define WM_MBUTTONUP           0x0208
#define WM_MBUTTONDBLCLK       0x0209
#define WM_MOUSELAST           0x0209

#define WM_PARENTNOTIFY        0x0210
#define WM_ENTERMENULOOP       0x0211
#define WM_EXITMENULOOP        0x0212
#define WM_NEXTMENU            0x0213
#define WM_MDICREATE           0x0220
#define WM_MDIDESTROY	         0x0221
#define WM_MDIACTIVATE         0x0222
#define WM_MDIRESTORE	         0x0223
#define WM_MDINEXT             0x0224
#define WM_MDIMAXIMIZE         0x0225
#define WM_MDITILE             0x0226
#define WM_MDICASCADE	         0x0227
#define WM_MDIICONARRANGE      0x0228
#define WM_MDIGETACTIVE        0x0229
#define WM_DROPOBJECT	         0x022A
#define WM_QUERYDROPOBJECT     0x022B
#define WM_BEGINDRAG           0x022C
#define WM_DRAGLOOP	           0x022D
#define WM_DRAGSELECT	         0x022E
#define WM_DRAGMOVE	           0x022F
#define WM_MDISETMENU	         0x0230
#define WM_ENTERSIZEMOVE       0x0231
#define WM_EXITSIZEMOVE        0x0232

#define WM_KANJIFIRST	         0x0280
#define WM_KANJILAST           0x029F

#define WM_CUT                 0x0300
#define WM_COPY	               0x0301
#define WM_PASTE               0x0302
#define WM_CLEAR               0x0303
#define WM_UNDO	               0x0304
#define WM_RENDERFORMAT	       0x0305
#define WM_RENDERALLFORMATS    0x0306
#define WM_DESTROYCLIPBOARD    0x0307
#define WM_DRAWCLIPBOARD       0x0308
#define WM_PAINTCLIPBOARD      0x0309
#define WM_VSCROLLCLIPBOARD    0x030A
#define WM_SIZECLIPBOARD       0x030B
#define WM_ASKCBFORMATNAME     0x030C
#define WM_CHANGECBCHAIN       0x030D
#define WM_HSCROLLCLIPBOARD    0x030E
#define WM_QUERYNEWPALETTE     0x030F
#define WM_PALETTEGONNACHANGE  0x0310
#define WM_PALETTEISCHANGING   0x0310
#define WM_CHANGEPALETTE       0x0311
#define WM_PALETTECHANGED      0x0311

#define tagEvent      1
#define tagFocusLost  2
#define tagFocusBack  3
#define tagDelEvent   4
#define tagCompEvent  5
#define tagEndEvent   6
#define tagTopic      7
#define tagFilename   8
#define tagStart      9
#define tagComments  10
#define tagFinished  11
#define tagFound     12

/* Possible values for word in tagFound. */
#define wFoundYes 115
#define wFoundNo  116
#define wFoundNA  121

/* Types of non-system events being recorded. */

#define wNoEvent              0

#define wStart                1

#define wBtnStart             1
#define wBtnIndex             1
#define wBtnSearch            2
#define wBtnBack              3
#define wBtnHistory           4
#define wBtnBrowsePrev        5
#define wBtnBrowseNext        6
#define wBtnAuthor            7
#define wBtnEnd               7

#define wMnuStart             8
#define wMnuFileOpen          8
#define wMnuFilePrint         9
#define wMnuFilePrintSetup   10
#define wMnuFileExit         11
#define wMnuEditCopy         12
#define wMnuEditCopySpecial  13
#define wMnuEditAnnotate     14
#define wMnuBookmarkDefine   15
#define wMnuBookmarkGoto     16
#define wMnuBookmarkMore     17
#define wMnuHelpOnHelp       18
#define wMnuHelpAbout        19
#define wMnuAuthor           20
#define wMnuEnd              20

#define wJump                21
#define wGlossary            22

#define wEnd                 22

#define cEventTypes          23

/*****************************************************************************
*                                                                            *
*                                Macros                                      *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

typedef char *SZ;

typedef struct
  {
    int 	left;
    int 	top;
    int 	right;
    int 	bottom;
  } RECT;

typedef RECT      *PRECT;

typedef struct
  {
  unsigned long cbLogFile;
  unsigned int  wCmdLine;
  RECT          rctHelp;
  unsigned int  cchFilename;
  char          rgchFilename[0];
  }  HEADER;

typedef struct
  {
  unsigned int  message;
  unsigned int  paramL;
  unsigned int  paramH;
  unsigned long time;
  } EVENTMSG;

typedef unsigned char TAG;

typedef struct
  {
  TAG           tag;
  unsigned int  cbData;
  unsigned char rgbData[0];
  } TAGDATA;

typedef struct
  {
  unsigned int  cbBuffer;
  unsigned char rgbBuffer;
  } BUFFER;

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/
SZ rgszEvents[cEventTypes] = { "Not an event",
                               "Index button",
                               "Search button",
                               "Back button",
                               "History button",
                               "Browse Previous button",
                               "Browse Next button",
                               "Author-defined button",
                               "File Open menu item",
                               "Print menu item",
                               "Printer Setup menu item",
                               "Exit menu item",
                               "Copy menu item",
                               "Copy Special menu item",
                               "Annotate menu item",
                               "Bookmark Define menu item",
                               "Bookmark Goto menu item",
                               "Bookmark More menu item",
                               "Help On Help menu item",
                               "Help About menu item",
                               "Author-defined menu item",
                               "Hyperlink",
                               "Glossary hotspot" };

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/
void main( argc, argv, envp )
  int   argc;
  char *argv[];
  char *envp[];
{
  HEADER       *qHeader;
  unsigned int  cbHeader;
  char          rgchLogFile[cchMaxPathName];
  char          rgchSummaryFile[cchMaxPathName];
  char         *pchExt;
  FILE         *pfLog;
  FILE         *pfSummary;
  TAGDATA       tagData;
  char          rgchFilename[144];
  char          rgchTopic[100];
  char          rgchToPrint[300];
  char         *qchText;
  int           nError;
  long          cbLogFile;
  unsigned long lTime1;
  unsigned long lTime2;
  unsigned int  wEventType;
  unsigned int  wFound;
  unsigned int  cbRead;

  /* Parse the command line. */
  if ( argc != 2 )
    {
    printf( "Usage: parselog <name of logfile>\n" );
    exit( -1 );
    }
  strcpy( rgchLogFile, argv[1] );

  /* Create the name for the summary file. */
  strcpy( rgchSummaryFile, rgchLogFile );
  pchExt = strchr( rgchSummaryFile, '.' );
  strcpy( (pchExt+1), "sum" );

  /* Open the log file. */
  pfLog = fopen( rgchLogFile, "rb" );
  cbLogFile = filelength( fileno( pfLog ) );

  /* Open the summary file. */
  pfSummary = fopen( rgchSummaryFile, "w" );

  /* Allocate memory for the header. */
  cbHeader = sizeof( HEADER ) + 144;
  if ( cbHeader > (unsigned int)cbLogFile )
    cbHeader = (unsigned int)cbLogFile;
  qHeader = malloc( cbHeader );

  /* Read in the header information from the log file. */
  if ( fread( qHeader, cbHeader, 1, pfLog ) != 1 )
    {
    printf( "Error occured in reading header information.\n" );
    goto close_exit;
    }
  qHeader->rgchFilename[qHeader->cchFilename] = '\0';

  /* Seek to where we really are in the log file. */
  cbHeader = sizeof( HEADER ) + qHeader->cchFilename;
  fseek( pfLog, cbHeader, SEEK_SET );

  /* Summarize the header information from the log file. */
  sprintf( rgchFilename, "%s\n", qHeader->rgchFilename );
  if ( fputs( rgchFilename, pfSummary ) < 0 )
    {
    printf( "Error occurred in output\n" );
    goto close_exit;
    }
  sprintf( rgchToPrint, "RECT: %d, %d, %d, %d\n", qHeader->rctHelp.left,
      qHeader->rctHelp.top, qHeader->rctHelp.right, qHeader->rctHelp.bottom );
  if ( fputs( rgchToPrint, pfSummary ) < 0 )
    {
    printf( "Error occurred in output\n" );
    goto close_exit;
    }

  /* Find the size of the information stored in the log file. */
  cbLogFile = qHeader->cbLogFile;
  cbRead = 0;

  /* We currently have no event. */
  wEventType = wNoEvent;

  printf( "Entering for loop\n" );
  for (;;)
    {

    /* If the end of file has been reached, then stop. */
    if ( feof( pfLog ) )
      {
      goto close_exit;
      }

    /* Read the next tag. */
    cbRead += sizeof(TAG);
    if ( ( nError = fread( &tagData.tag, sizeof(TAG), 1, pfLog ) ) != 1 )
      {
      goto close_exit;
      }

    cbRead += sizeof(unsigned int);
    if ( ( nError = fread( &tagData.cbData, sizeof(unsigned int), 1, pfLog ) ) != 1 )
      {
      goto close_exit;
      }

    switch( tagData.tag )
      {
      case tagFocusLost:
        if ( tagData.cbData != sizeof(unsigned long) )
          {
          printf( "File corrupt - reading tagFocusLost.\n" );
          goto close_exit;
          }
        cbRead += sizeof(unsigned long);
        if ( ( nError = fread( &lTime1, sizeof(unsigned long), 1, pfLog ) ) != 1 )
          {
          goto close_exit;
          }
        break;

      case tagFocusBack:
        if ( tagData.cbData != sizeof(unsigned long) )
          {
          printf( "File corrupt - reading tagFocusBack.\n" );
          goto close_exit;
          }
        cbRead += sizeof(unsigned long);
        if ( ( nError = fread( &lTime2, sizeof(unsigned long), 1, pfLog ) ) != 1 )
          {
          goto close_exit;
          }
        sprintf( rgchToPrint, "\Lost focus for %d seconds\n", (int)((lTime2-lTime1)/CLOCKS_PER_SEC) );
        if ( fputs( rgchToPrint, pfSummary ) < 0 )
          {
          printf( "Error occurred in output\n" );
          goto close_exit;
          }
        break;

      case tagCompEvent:

        /* Read the event type. */
        if ( tagData.cbData < sizeof(unsigned int) )
          {
          printf( "File corrupt - reading tagCompEvent.\n" );
          goto close_exit;
          }
        cbRead += sizeof(unsigned int);
        if ( ( nError = fread( &wEventType, sizeof(unsigned int), 1, pfLog ) ) != 1 )
          {
          goto close_exit;
          }

        /* Initialize the file name and topic variables. */
        rgchFilename[0] = '\0';
        rgchTopic[0] = '\0';

        break;

      case tagEndEvent:

        if ( wEventType == 0 )
          printf( "Error - End Event with no Start Event\n" );

        /* Make sure there is no data associated with this tag. */
        if ( tagData.cbData != 0 )
          {
          printf( "File corrupt - reading tagEndEvent.\n" );
          goto close_exit;
          }

        /* Summarize the event in the summary file. */
        sprintf( rgchToPrint, "%s %s %s\n", rgszEvents[wEventType],
            rgchTopic, rgchFilename );
        if ( fputs( rgchToPrint, pfSummary ) < 0 )
          {
          printf( "Error occurred in output\n" );
          goto close_exit;
          }

        /* Reset wEventType. */
        wEventType = wNoEvent;

        break;

      case tagTopic:
        if ( wEventType == 0 )
          printf( "Error - Topic title with no event.\n" );
        cbRead += sizeof(char)*tagData.cbData;
        if ( ( nError = fread( rgchTopic, sizeof(char), tagData.cbData, pfLog ) ) != (int)tagData.cbData )
          {
          goto close_exit;
          }
        rgchTopic[tagData.cbData] = '\0';
        break;

      case tagFilename:
        if ( wEventType == 0 )
        cbRead += sizeof(char)*tagData.cbData;
        if ( ( nError = fread( rgchFilename, sizeof(char), tagData.cbData, pfLog ) ) != (int)tagData.cbData )
          {
          goto close_exit;
          }
        rgchFilename[tagData.cbData] = '\0';
        break;

      case tagFound:
        if ( tagData.cbData != sizeof( unsigned int ) )
          {
          printf( "File corrupt - reading tagFound.\n" );
          goto close_exit;
          }

        cbRead += sizeof(unsigned int);
        if ( ( nError = fread( &wFound, sizeof(unsigned int), 1, pfLog ) ) != 1 )
          {
          goto close_exit;
          }

        if ( wFound == wFoundYes )
          strcpy( rgchToPrint, "Found Yes\n" );
        else if ( wFound == wFoundNo )
          strcpy( rgchToPrint, "Found No\n" );
        else if ( wFound == wFoundNA )
          strcpy( rgchToPrint, "Found N/A\n" );
        else
          rgchToPrint[0] = '\0';

        if ( fputs( rgchToPrint, pfSummary ) < 0 )
          {
          printf( "Error occurred in output\n" );
          goto close_exit;
          }

        break;

      case tagStart:
      case tagComments:
      case tagFinished:
        qchText = malloc( tagData.cbData );
        cbRead += sizeof(char)*tagData.cbData;
        if ( ( nError = fread( qchText, sizeof(char), tagData.cbData, pfLog ) ) != (int)tagData.cbData )
          {
          goto close_exit;
          }
        qchText[tagData.cbData] = '\n';
        qchText[tagData.cbData+1] = '\0';

        if ( fputs( qchText, pfSummary ) < 0 )
          {
          printf( "Error occurred in output\n" );
          goto close_exit;
          }

        free( qchText );

        break;

      default:
        /* Skip ahead to next tag in file. */
        fseek( pfLog, tagData.cbData, SEEK_CUR );
        break;
      }
    }  /* for */

close_exit:
  printf( "In close\n" );
  fclose( pfLog );
  fclose( pfSummary );
  free( qHeader );
  exit( 0 );

}

