/*===========================================================================*/
/*          Copyright (c) 1987 - 1988, Future Soft Engineering, Inc.         */
/*                              Houston, Texas                               */
/*===========================================================================*/

#define  NOGDICAPMASKS     TRUE
#define  NOVIRTUALKEYCODES TRUE
#define  NOICONS	         TRUE
#define  NOKEYSTATES       TRUE
#define  NOSYSCOMMANDS     TRUE
#define  NOATOM	         TRUE
#define  NOCLIPBOARD       TRUE
#define  NODRAWTEXT	      TRUE
#define  NOMINMAX	         TRUE
#define  NOSCROLL	         TRUE
#define  NOTEXTMETRIC      TRUE
#define  NOHELP            TRUE
#define  NOPROFILER	      TRUE
#define  NODEFERWINDOWPOS  TRUE
#define  NOPEN             TRUE
#define  NO_TASK_DEFINES   TRUE
#define  NOLSTRING         TRUE
#define  WIN31
#define  USECOMM

#include <windows.h>
#include "dcrc.h"
#include "dynacomm.h"
#include "fileopen.h"
#include "task.h"


/*---------------------------------------------------------------------------*/

#define DCS_OLD_FKEYLEVELS       4
#define DCS_OLD_NUMFKEYS         8
#define DCS_OLD_FKEYLEN          64
#define DCS_OLD_FKEYTITLESZ      20
#define DCS_OLD_XTRALEN          44
#define DCS_OLD_MDMCMDLEN        32
#define DCS_OLD_MISCSTRLEN       21


#define TITLEREC                 struct tagTITLEREC

struct tagTITLEREC
{
   BYTE  title[DCS_OLD_FKEYTITLESZ];
   BYTE  xtra[DCS_OLD_XTRALEN];
};


#define oldTrmParams             struct tagOldTrmParams
#define LPOLDSETTINGS            oldTrmParams FAR *

struct tagOldTrmParams
{
   int         inpRefNum;
   int         outRefNum;
   int         emulate;
   int         dataBits;
   int         parity;
   int         speed;
   int         stopBits;
   BYTE        col80Or132;
   BYTE        flowControl;
   BOOLEAN     localEcho;
   BOOLEAN     lineWrap;
   BOOLEAN     inpCRLF;
   BOOLEAN     outCRLF;
   BOOLEAN     inpLFCR;
   BOOLEAN     fCtrlBits;
   STRING      fKeyText[DCS_OLD_FKEYLEVELS][DCS_OLD_NUMFKEYS][DCS_OLD_FKEYLEN];
   TITLEREC    fKeyTitle[DCS_OLD_FKEYLEVELS][DCS_OLD_NUMFKEYS];
   STRING      phone[DCS_OLD_MDMCMDLEN];
   STRING      binTXPrefix[DCS_OLD_MDMCMDLEN];
   STRING      dialPrefix[DCS_OLD_MDMCMDLEN];
   STRING      binTXSuffix[DCS_OLD_MDMCMDLEN];
   STRING      dialSuffix[DCS_OLD_MDMCMDLEN];
   STRING      binRXPrefix[DCS_OLD_MDMCMDLEN];
   STRING      hangPrefix[DCS_OLD_MDMCMDLEN];
   STRING      binRXSuffix[DCS_OLD_MDMCMDLEN];
   STRING      hangSuffix[DCS_OLD_MDMCMDLEN];
   STRING      fastInq[DCS_OLD_MDMCMDLEN];
   STRING      originate[DCS_OLD_MDMCMDLEN];
   STRING      fastRsp[DCS_OLD_MDMCMDLEN];
   STRING      answer[DCS_OLD_MDMCMDLEN];
   STRING      strXtra8[DCS_OLD_MDMCMDLEN];
   BOOLEAN     flgRetry;
   BYTE        padding2;
   int         dlyRetry;
   int         cntRetry;
   BOOLEAN     flgSignal;
   BYTE        version;
   BOOLEAN     carrierFlag;
   BYTE        padding3;
   STRING      xLinStr[DCS_OLD_MISCSTRLEN+1];
   STRING      mdmConnect[DCS_OLD_MISCSTRLEN+1];
   STRING      strXtra2[DCS_OLD_MISCSTRLEN+1];
   STRING      strXtra3[DCS_OLD_MISCSTRLEN+1];
   STRING      strXtra4[DCS_OLD_MISCSTRLEN+1];
   int         rcvBlSz;
   int         sendBlSz;
   int         retryCt;
   BYTE        remote;
   BYTE        padding9;
   int         xtraInt[4];
   int         xWrapCol;
   BYTE        termCursor;
   BOOLEAN     cursorBlink;
   BOOLEAN     bsKey;
   BYTE        language;
   STRING      autoExecute[DCS_OLD_FKEYLEN];
   BYTE        xTxtType;
   BYTE        xChrType;
   int         xChrDelay;
   BYTE        xLinType;
   BYTE        padding10;
   int         xLinDelay;
   BYTE        xMdmType;
   BOOLEAN     xWordWrap;
   BYTE        xBinType;
   BYTE        xBinFork;
};


/*---------------------------------------------------------------------------*/

#define MSSETTINGS               struct tagMSSETTINGS
#define LPMSSETTINGS             MSSETTINGS FAR *

struct tagMSSETTINGS
{
   int     iCRC;               /* The CRC checksum for the settings */
   int     iVersion;           /* The version number */
   BOOL    fModem;             /* True if port is connected to a modem */
   BOOL    fNewLine;           /* True if new-line button is on */
   BOOL    fLocalEcho;         /* True if local-echo button is on */
   BOOL    fAutoWrap;          /* True if auto-wrap button is on */
   BOOL    fVT52;              /* True if term is VT52, false if ANSI */
   BOOL    fLarge;             /* True for large text size */
   BOOL    fTone;              /* True if dial type is tone */
   BOOL    fFast;              /* True if dial pulses are short */
   int     clnBuf;             /* Count of lines in buffer */
   int     iBaud;              /* The baud rate */
   int     iPort;              /* The port number */
   int     iByteSize;          /* The number of bits per char */
   int     iStopBits;          /* The number of stop bits */
   int     iParity;            /* The parity method */
   int     iHandshake;         /* The handshake method */
   int     iAnswer;            /* The number of seconds to wait for answer */
   int     iToneWait;          /* Number of seconds to wait for tone */
   char    szPhNum[30];        /* The phone number */
   char    szFNCapture[128];   /* The capture file name */
   int     iCountry;           /* The character translation country code */
};


/*---------------------------------------------------------------------------*/

BOOL termInitSetup(HANDLE);                  /* ==> termfile.h */
BOOL termFile();
VOID termCloseEnable(BOOL);
BOOL termCloseFile(VOID);
BOOL termCloseAll(VOID);
BOOL termSaveFile(BOOL);
BOOL NEAR termReadFile(BYTE *);
VOID NEAR termCloseWindow(VOID);
BOOL NEAR termCloseFileInternal(VOID);
int TF_ErrProc(WORD, WORD, WORD);

BOOL NEAR readTermSettings(int, WORD);       /* mbbx 2.00: was LONG */
VOID NEAR convertMSToIBM(LPMSSETTINGS, recTrmParams *);
BOOL NEAR writeTermSettings(int);
/* VOID NEAR convertIBMToMac(recTrmParams *, LPMACSETTINGS); rkhx 2.00 */
VOID NEAR convertInternalToVirtual(LPSETTINGS, LPSETTINGS); /* rkhx 2.00 */


/*---------------------------------------------------------------------------*/
/* termInitSetup() -                                                   [mbb] */
/*---------------------------------------------------------------------------*/

BOOL termInitSetup(hPrevInstance)            /* mbbx 2.00: term init... */
HANDLE   hPrevInstance;
{
   WNDCLASS    termClass;

   activTerm = FALSE;

   strcpy(termData.filePath, fileDocData[FILE_NDX_SETTINGS].filePath);
   *termData.fileName = 0;
   strcpy(termData.fileExt, fileDocData[FILE_NDX_SETTINGS].fileExt);
   LoadString(hInst, STR_TERMINAL, (LPSTR) termData.title, MINRESSTR);
   termData.flags = TF_DEFTITLE;

   resetEmul();                              /* must have init settings! */

   return(TRUE);
}


/*---------------------------------------------------------------------------*/
/* termFile() -                                                        [mbb] */
/*---------------------------------------------------------------------------*/

BOOL termFile(filePath, fileName, fileExt, title, flags)
BYTE  *filePath;
BYTE  *fileName;
BYTE  *fileExt;
BYTE  *title;
WORD  flags;
{
   BYTE  work[PATHLEN];
   RECT  termRect;
   BYTE  OEMname[STR255];

   if(strlen(fileName) > 0)                     
   {
      strcpy(work, filePath);                   
      strcpy(work+strlen(work), fileName);      
      AnsiToOem((LPSTR) work, (LPSTR) OEMname); 
      if(!fileExist(OEMname))
         return(FALSE);
   }

   if(termCloseFileInternal())
   {
      if((flags & TF_DEFTITLE) && (strlen(fileName) > 0))
         strcpy(termData.title, fileName);
      else
         strcpy(termData.title, title);
      SetWindowText(hTermWnd, (LPSTR) termData.title);
      setAppTitle();

      SetCursor(LoadCursor(NULL, IDC_WAIT));

      strcpy(termData.filePath, filePath);
      strcpy(termData.fileName, fileName);
      strcpy(termData.fileExt, fileExt);
      termData.flags = flags | (termData.flags & (TF_DIM | TF_HIDE));

      setDefaults();                         
      if(strlen(fileName) > 0)
      {
         if(!termReadFile(work))
            doFileNew();
      }

      activTerm = TRUE;

      setFKeyLevel(1, TRUE);       /* mbbx 2.00 ... */
      showHidedbmyControls(trmParams.environmentFlags & DCS_EVF_FKEYSSHOW, TRUE);   /* jtf 3.20 */
      resetSerial(&trmParams, TRUE, FALSE, resetSerialError1);
      resetEmul();
      initChildSize(&termRect);              /* mbbx 2.00: reset window pos... */
      if(IsZoomed(hTermWnd))
         SetFocus(NULL);

      if(!(termData.flags & TF_HIDE))
         showTerminal(TRUE, TRUE);

      SetCursor(LoadCursor(NULL, IDC_ARROW));
   }

   return(TRUE);
}


/*---------------------------------------------------------------------------*/
/* termCloseFile() -                                                   [mbb] */
/*---------------------------------------------------------------------------*/

BOOL termCloseFile(VOID)
{
   BOOL  termCloseFile = TRUE;

   if(activTerm)
   {
      if(termCloseFile = termCloseFileInternal())
         termCloseWindow();
   }

   return(termCloseFile);
}


/*---------------------------------------------------------------------------*/
/* termCloseAll() -                                                    [mbb] */
/*---------------------------------------------------------------------------*/

BOOL termCloseAll(VOID)
{
   return(termCloseFile());
}


/*---------------------------------------------------------------------------*/
/* termSaveFile() -                                                    [mbb] */
/*---------------------------------------------------------------------------*/

BOOL termSaveFile(bGetName)
BOOL  bGetName;
{
   BOOL        termSaveFile = TRUE;
   BYTE        titleText[MINRESSTR];
   BYTE        filePath[PATHLEN+1];
   BYTE        fileName[80];        /* rjs swat */
   int         hFile;
   OFSTRUCT    ofDummy;

   SetCursor(LoadCursor(NULL, IDC_WAIT));

   if(activTerm)
   {
      if(bGetName || (strlen(termData.fileName) == 0))
      {
         /* rjs swat - default to *.trm if no default term name */
         if(strlen(termData.fileName))
            strcpy(fileName, termData.fileName);
         else
            strcpy(fileName, "*.TRM");
         /* end rjs swat */

                                             /* mbbx 1.10: CUA... */
         LoadString(hInst, !bGetName ? STR_SAVE : STR_SAVEAS, (LPSTR) titleText, MINRESSTR);
                                             /* mbbx 2.00: new FO hook scheme... */
         termSaveFile = FileOpen(termData.filePath, fileName, NULL, termData.fileExt, 
                                 titleText, NULL, NULL, FO_PUTFILE | FO_FORCEEXTENT);

         if(strrchr(fileName, '\\'))
            strcpy(termData.fileName, strrchr(fileName, '\\') + 1);
         else
            strcpy(termData.fileName, fileName);
      }

      if(termSaveFile)
      {
         setFileDocData(FILE_NDX_SETTINGS, termData.filePath, termData.fileName, NULL, NULL);   /* mbbx 2.00: no forced extents... */

         if(termData.flags & TF_DEFTITLE)
         {
            strcpy(termData.title, termData.fileName);
            SetWindowText(hTermWnd, (LPSTR) termData.fileName);
            setAppTitle();                   /* mbbx 1.00 */
         }

         strcpy(filePath, termData.filePath);
         strcat(filePath, termData.fileName);

         /* jtf 3.20 */
         if((hFile = OpenFile((LPSTR) filePath, (LPOFSTRUCT) &ofDummy, OF_CREATE | OF_WRITE)) != -1)
         {
            if(termSaveFile = writeTermSettings(hFile))
               termData.flags &= ~TF_CHANGED;

            close(hFile);
         }
         else
            termSaveFile = FALSE;

         if(!termSaveFile)
         {
            TF_ErrProc(STREWRERR, MB_OK | MB_ICONHAND, 999);
            strcpy(termData.fileName, "");      /* rjs swat */
         }
      }
      else
         strcpy(termData.fileName, "");      /* rjs swat */
   }

   SetCursor(LoadCursor(NULL, IDC_ARROW));

   return(termSaveFile);
}


/*---------------------------------------------------------------------------*/
/* termReadFile() -                                                    [mbb] */
/*---------------------------------------------------------------------------*/

BOOL NEAR termReadFile(filePath)             /* mbbx 2.00 ... */
BYTE  *filePath;
{
   BOOL        termReadFile = FALSE;
   int         hFile;
   OFSTRUCT    ofDummy;
   LOGFONT     logFont;
   BYTE        *junk;

   junk = strrchr(filePath, '.');
   AnsiUpper((LPSTR)junk);

//   if(!strcmp(junk, ".TRM"))
//   {
      if((hFile = OpenFile((LPSTR) filePath, (LPOFSTRUCT) &ofDummy, OF_READ)) != -1)
      {
         if(termReadFile = readTermSettings(hFile, filelength(hFile)))
         {
            resetTermBuffer();               /* mbbx 1.03 */
            icsResetTable((WORD) trmParams.language);    /* mbbx 1.04: ics */
            buildTermFont();                    /* mbbx 2.00: font selection... */
            trmParams.fResetDevice = TRUE;      /* mbbx 2.00: network... */
            trmParams.newDevRef = trmParams.comDevRef;
            trmParams.comDevRef = ITMNOCOM;
         }
   
         close(hFile);
      }
      else
         TF_ErrProc(STRFERROPEN, MB_OK | MB_ICONHAND, 999);
//   }
//   else /* not a .trm file */
//      TF_ErrProc(STRFERRNOTTRM, MB_OK | MB_ICONHAND, 999);

   return(termReadFile);
}


/*---------------------------------------------------------------------------*/
/* termCloseWindow() -                                                 [mbb] */
/*---------------------------------------------------------------------------*/

VOID NEAR termCloseWindow(VOID)
{
   if(IsWindowVisible(hTermWnd))
   {
      if(childZoomStatus(0x0001, NULL) && (countChildWindows(FALSE) == 1))
      {
         childZoomStatus(NULL, 0x4000);
         ShowWindow(hTermWnd, SW_RESTORE);
      }

      SetWindowPos(hTermWnd, 1, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_HIDEWINDOW);
      selectTopWindow();                     /* mbbx 1.03 ... */
   }
}


/*---------------------------------------------------------------------------*/
/* termCloseFileInternal() -                                           [mbb] */
/*---------------------------------------------------------------------------*/

BOOL NEAR termCloseFileInternal(VOID)
{
   BOOL  termCloseFileInternal = TRUE;
   if(activTerm)
   {
      if(termData.flags & TF_NOCLOSE)        /* mbbx 1.01 */
      {
         termCloseFileInternal = FALSE;
      }
      else if(xferFlag != XFRNONE)
      {
         if(termCloseFileInternal = (TF_ErrProc(STR_STOPXFER, MB_YESNO | MB_ICONEXCLAMATION, NULL) == IDYES))
         {
            xferBytes = 0;
            xferEndTimer = 0;
            xferWaitEcho = FALSE;
            xferStopped = TRUE;
            xferEnd();
               
         }
      }

      if(termCloseFileInternal)
      {
         if(termData.flags & TF_CHANGED)
         {
            switch(TF_ErrProc(STR_SAVECHANGES, MB_YESNOCANCEL | MB_ICONEXCLAMATION, NULL))
            {
            case IDYES:
               termCloseFileInternal = termSaveFile(FALSE);    /* mbbx 2.00 */
               break;
            case IDCANCEL:
               termCloseFileInternal = FALSE;
               break;
            }
         }

         if(termCloseFileInternal)
         {
            exitSerial();
            activTerm = FALSE;
         }
      }
   }

   return(termCloseFileInternal);
}


/*---------------------------------------------------------------------------*/
/* TF_ErrProc() -                                                            */
/*---------------------------------------------------------------------------*/

int TF_ErrProc(errMess, errType, errCode)
WORD  errMess;
WORD  errType;
WORD  errCode;
{
   int   result;
   BYTE  temp1[255]; /* rjs bugs 008 -> from 80 to 255 */
   BYTE  temp2[80];


   GetWindowText(hItWnd, (LPSTR) temp2, 80);
   if(!strchr(temp2, '-'))
   {
      sprintf(temp1, " - %s", termData.title);
      strcpy(temp2+strlen(temp2), temp1);
   }

/* NOTE: some messages use taskState.result to pass fileName to error handler... */
   LoadString(hInst, errMess, (LPSTR) temp1, 255); /* rjs bugs 008 -> from 80 to 255 */

   MessageBeep(errType);
   /* jtf 3.20 this was GetFocus() changed to GetActiveWindow() to stop rip */
   return(MessageBox(GetActiveWindow(), (LPSTR) temp1, (LPSTR) temp2, errType));
}


/*---------------------------------------------------------------------------*/
/*                                                                           */
/* SETTINGS FILE I/O ROUTINES                                                */
/*                                                                           */
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/* readTermSettings() -                                                [mbb] */
/*---------------------------------------------------------------------------*/

BOOL NEAR readTermSettings(hFile, fileSize)  /* mbbx 2.00: support NEW & OLD DCS and MS settings... */
int   hFile;
WORD  fileSize;                              /* mbbx 2.00: was LONG */
{
   BOOL     readTermSettings = FALSE;
   HANDLE   hData;
   LPSTR    lpData;
   BOOL     flag; /* jtf 3.31 */
   flag = TRUE;   /* jtf 3.31 */

   if((hData = GlobalAlloc(GMEM_MOVEABLE, (DWORD) fileSize)) != NULL)
   {
      if((lpData = GlobalLock(hData)) != NULL)
      {
         if(_lread(hFile, lpData, fileSize) == fileSize)
         {
            readTermSettings = TRUE;         /* mbbx 2.00: read OLD DCS... */

            switch(fileSize)
            {
            case sizeof(recTrmParams):
               lmovmem(lpData, (LPBYTE) &trmParams, fileSize);
               break;
            case sizeof(MSSETTINGS):
               convertMSToIBM((LPMSSETTINGS) lpData, &trmParams);
               break;
            default:
               TF_ErrProc(STRFERRFILELENGTH, MB_OK | MB_ICONHAND, 999);
               flag = FALSE; /* jtf 3.31 */
               readTermSettings = FALSE;
               break;
            }
         }

         GlobalUnlock(hData);
      }

      GlobalFree(hData);
   }

   if ((!readTermSettings) && (flag))
      TF_ErrProc(STRFERRREAD, MB_OK | MB_ICONHAND, 999);

   return(readTermSettings);
}

/*---------------------------------------------------------------------------*/
/* convertMSToIBM() -                                                  [mbb] */
/*---------------------------------------------------------------------------*/

#define MS_HSSOFTWARE      0
#define MS_HSHARDWARE      1
#define MS_HSNONE          2

#define MS_IDS_NONE        0
#define MS_IDS_BRITISH     1
#define MS_IDS_DANISH      2
#define MS_IDS_FINNISH     3
#define MS_IDS_FRENCH      4
#define MS_IDS_CANADIAN    5
#define MS_IDS_GERMAN      6
#define MS_IDS_ITALIAN     7
#define MS_IDS_SPANISH     8
#define MS_IDS_SWEDISH     9
#define MS_IDS_SWISS       10

VOID NEAR convertMSToIBM(lpMSSettings, ptrTrmParams)  /* mbbx 2.00 ... */
LPMSSETTINGS   lpMSSettings;
recTrmParams   *ptrTrmParams;
{

   ptrTrmParams->outCRLF   = (BYTE) lpMSSettings->fNewLine;
   ptrTrmParams->localEcho = (BYTE) lpMSSettings->fLocalEcho;
   ptrTrmParams->lineWrap  = (BYTE) lpMSSettings->fAutoWrap;
   ptrTrmParams->bufferLines = lpMSSettings->clnBuf;   /* jtf term */

   ptrTrmParams->emulate = lpMSSettings->fVT52 ? ITMVT52 : ITMVT100;
/* jtf term fix translation of baud rate */
   ptrTrmParams->speed = lpMSSettings->iBaud; /* jtf term */
   switch(lpMSSettings->iPort)               /* mbbx 2.00: network... */
   {
   case 0: /* jtf term */
   case 1:
      ptrTrmParams->comDevRef = ITMWINCOM;
      ptrTrmParams->comPortRef = ITMCOM1 + (lpMSSettings->iPort); /* jtf term */
      break;
   default:
      ptrTrmParams->comDevRef = ITMNOCOM;
      break;
   }

   switch(lpMSSettings->iByteSize)
   {
   case 4:
      ptrTrmParams->dataBits = ITMDATA4;
      break;
   case 5:
      ptrTrmParams->dataBits = ITMDATA5;
      break;
   case 6:
      ptrTrmParams->dataBits = ITMDATA6;
      break;
   case 7:
      ptrTrmParams->dataBits = ITMDATA7;
      break;
   default:
      ptrTrmParams->dataBits = ITMDATA8;
      break;
   }

   switch(lpMSSettings->iStopBits)
   {
   case ONE5STOPBITS:
      ptrTrmParams->stopBits = ITMSTOP5;
      break;
   case TWOSTOPBITS:
      ptrTrmParams->stopBits = ITMSTOP2;
      break;
   default:
      ptrTrmParams->stopBits = ITMSTOP1;
      break;
   }

   switch(lpMSSettings->iParity)
   {
   case EVENPARITY:
      ptrTrmParams->parity = ITMEVENPARITY;
      break;
   case ODDPARITY:
      ptrTrmParams->parity = ITMODDPARITY;
      break;
   case MARKPARITY:
      ptrTrmParams->parity = ITMMARKPARITY;
      break;
   case SPACEPARITY:
      ptrTrmParams->parity = ITMSPACEPARITY;
      break;
   default:
      ptrTrmParams->parity = ITMNOPARITY;
      break;
   }

   switch(lpMSSettings->iHandshake)
   {
   case MS_HSHARDWARE:
      ptrTrmParams->flowControl = ITMHARDFLOW;
      break;
   case MS_HSNONE:
      ptrTrmParams->flowControl = ITMNOFLOW;
      break;
   default:
      ptrTrmParams->flowControl = ITMXONFLOW;
      break;
   }

   ptrTrmParams->dlyRetry = (lpMSSettings->iAnswer + lpMSSettings->iToneWait);
   lstrcpy(ptrTrmParams->phone, lpMSSettings->szPhNum);

   switch(lpMSSettings->iCountry)
   {
   case MS_IDS_BRITISH:
      ptrTrmParams->language = ICS_BRITISH;
      break;
   case MS_IDS_GERMAN:
      ptrTrmParams->language = ICS_GERMAN;
      break;
   case MS_IDS_FRENCH:
      ptrTrmParams->language = ICS_FRENCH;
      break;
   case MS_IDS_SWEDISH:
      ptrTrmParams->language = ICS_SWEDISH;
      break;
   case MS_IDS_ITALIAN:
      ptrTrmParams->language = ICS_ITALIAN;
      break;
   case MS_IDS_SPANISH:
      ptrTrmParams->language = ICS_SPANISH;
      break;
   case MS_IDS_DANISH:
      ptrTrmParams->language = ICS_DANISH;
      break;
   case MS_IDS_FINNISH:
      ptrTrmParams->language = ICS_FINISH;
      break;
   case MS_IDS_CANADIAN:
      ptrTrmParams->language = ICS_CANADIAN;
      break;
   case MS_IDS_SWISS:
      ptrTrmParams->language = ICS_SWISS;
      break;
   default:
      ptrTrmParams->language = ICS_NONE;
      break;
   }
}


/*---------------------------------------------------------------------------*/
/* writeTermSettings() -                                               [scf] */
/*---------------------------------------------------------------------------*/

BOOL NEAR writeTermSettings(fileHandle)      /* mbbx 2.00 ... */
int  fileHandle;
{
   BOOL        writeTermSettings = FALSE;
   HANDLE      hSettings;
   LPSETTINGS  lpSettings;

   if((hSettings = GlobalAlloc(GMEM_MOVEABLE, (DWORD) sizeof(recTrmParams))) != NULL)
   {
      if(lpSettings = (LPSETTINGS) GlobalLock(hSettings))
      {
         lmovmem((LPBYTE) &trmParams, (LPBYTE) lpSettings, sizeof(recTrmParams));

         /* perform conversions here, if necessary... */

         if(_lwrite(fileHandle, (LPSTR) lpSettings, sizeof(recTrmParams)) == sizeof(recTrmParams)) /* jtf 3.15 */
            writeTermSettings = TRUE;

         GlobalUnlock(hSettings);
      }

      GlobalFree(hSettings);
   }

   return(writeTermSettings);
}


