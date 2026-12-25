/*
 *      File:   devmode.c
 *
 *              Procs for handling driver-specific dialog.
 *
 * $Revision:   1.20  $
 *
 *     $Date:   06 Oct 1989  8:37:28  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/devmode.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/devmode.c_v  $
 * 
 *    Rev 1.20   06 Oct 1989  8:37:28   steved
 * 
 * 	Added code to update the cartridge box when the soft font memory is
 * 	changed.  See DialogFn, case MEMBOX.
 * 
 *    Rev 1.19   03 Oct 1989 16:43:38   steved
 * 
 * 	Changes to put cartridge fonts back in resource file as PCM files.
 * 
 *    Rev 1.18   27 Sep 1989 16:50:12   robinm
 * 
 * 	Changed name of help file from hppcl.hlp deskjet.hlp
 * 
 *    Rev 1.17   27 Sep 1989 15:34:42   steved
 * 
 * 	Added code to debug cartridge list box.  Turns out that the iPCM
 * 	field of the CARTINFO structure was not being initialized.  Field
 * 	is now initialized in environ.c GetCartList.
 * 
 *    Rev 1.16   27 Sep 1989  8:50:54   steved
 * 
 * 	Cleaned up the code that was getting the cartridge information from
 * 	the resource file.  Converted the for loop to a while loop for 
 * 	clarity and collapsed the call to GetCartItem into the condition.
 * 
 *    Rev 1.15   26 Sep 1989 18:29:36   steved
 * 
 * 	A call to one of the debug routines was flagged with #ifdef DEBUG.
 * 	Changed it to #ifdef LOCAL_DEBUG.
 * 
 *    Rev 1.14   26 Sep 1989 18:20:14   steved
 * 
 * 	GetCartList - had to decrement CARTINFO structure by one before 
 * 	getting the PCM cartridges.
 * 
 *    Rev 1.13   26 Sep 1989 16:56:18   steved
 * 
 * 	Removed extraneous debug message.
 * 
 *    Rev 1.12   26 Sep 1989 16:35:58   steved
 * 
 * 	Modified GetCartList to support both resource cartridges and PCM
 * 	cartridges.
 * 
 *    Rev 1.11   15 Sep 1989  9:36:20   robinm
 * 
 * 	Updated DialogFn to handle About Dialog box, and return value from
 * 	softfont installer of 1 - 32 that are legal non-error return values
 * 	Removed a lot of commented out code
 * 
 *    Rev 1.10   05 Sep 1989 15:57:00   robinm
 * 
 * 	Added new version of WriteWinIni
 * 	Changed structure member orient to dm.dmOrientation
 * 	Changed structure member tray to dm.dmDefaultSource
 * 	Changed structure member paper to dm.dmPaperSize
 * 
 *    Rev 1.9   31 Aug 1989 13:33:32   robinm
 * 
 * 	Removed every thing exclusive to windows 2.X
 * 
 *    Rev 1.8   18 Aug 1989 18:07:58   steved
 * 
 * 	DialogFn was causing a protected mode error.  lmemcpy of portName
 * 	to captionText was copying past the end of portName.
 * 
 *    Rev 1.7   16 Aug 1989 15:58:26   steved
 * 
 * 	Added code to pass correct printClass to soft font installer.
 * 
 *    Rev 1.6   11 Aug 1989 17:30:26   steved
 * 
 * 	Added case for WININI_FSVERS in WriteWinIniEnv.
 * 
 *    Rev 1.5   01 Aug 1989 16:32:20   robinm
 * 
 * 	Replaced module_hInst wiht global hLibInst variable in numCart routines
 * 	Also added envvelope in paper routines
 * 
 *    Rev 1.4   29 Jul 1989 12:20:54   robinm
 * 
 * 	Moved MakeAppName30 procedure to utils.c
 * 
 *    Rev 1.3   26 Jul 1989  9:10:04   robinm
 * 
 * 	Added debugging and Comment headers to procedures
 * 
 *    Rev 1.2   17 Jul 1989  8:19:28   robinm
 * 
 * 	Added new 3.0 functions all within conditional compile statements
 * 
 *    Rev 1.1   13 Jul 1989 11:37:14   robinm
 * 
 * 	Added ExtTextMode routine and altered Devmode routine to
 * 	call ExtTextMode. Also changed all references to PCLDevMode
 * 	structures to DJDevMode.
 * 
 *    Rev 1.0   18 Feb 1989 17:54:06   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */


/***************************************************************************\
 *							Include  Files
\***************************************************************************/

#undef LASERJET
#include "nocrap.h"
#undef NOCTLMGR
#undef NOWINMESSAGES
#undef NOMB
#undef NOMEMMGR
#undef NOSCROLL

#undef NOGDI
#undef NOCTLMGR
#undef NOWINMESSAGES
#undef NOMB
#undef NOMENUS
#undef NOSYSCOMMANDS
#undef NOMEMMGR
#undef NOSCROLL
#undef NOVIRTUALKEYCODES
#undef NOSHOWWINDOW
#undef NODRAWTEXT	    /***** HACK HACK HACK ******/
#include "windows.h"
#define NO_PRINTER_STUFF
#include "hppcl.h"
#include "pfm.h"
#include "resource.h"
#include "debug.h"
#define FONTMAN_ENABLE
#include "fontman.h"
#include "strings.h"
#include "dlgutils.h"
#define PRTCARTITEMS
#include "environ.h"
#define NO_OUTUTIL
#include "utils.h"

#define NO_PAPERBANDCRAP
#include "paperfmt.h"
#include "paper.h"
#include "fntutils.h"
#include "lclstr.h"

#include "sfinstal.h"

/*	Needed in
MakeAppName.
 */
LPSTR	FAR PASCAL lstrcpy(LPSTR, LPSTR);
LPSTR	FAR PASCAL lstrcat( LPSTR, LPSTR );
int		FAR PASCAL lstrlen( LPSTR );
int		FAR PASCAL lstrcmp(LPSTR, LPSTR);
LPSTR	FAR PASCAL lmemcpy( LPSTR, LPSTR, WORD );
LPSTR	FAR PASCAL lmemset( LPSTR, BYTE, WORD );

/***************************************************************************\
 *							Utilities
\***************************************************************************/

#include "appname.c"
#include "getint.c"

/***************************************************************************\
 *							Constant Definintions
\***************************************************************************/

#define LOCAL static

/***************************************************************************\
 *							Debugging Definintions
\***************************************************************************/

#ifdef DEBUG
	#undef LOCAL_DEBUG
	#undef DBGdumpcartinfo
	#undef DBGdump
	#undef FLARP
#endif

#ifdef LOCAL_DEBUG
	#define DBGprtbox(msg)      DBMSG(msg)
	#define DBGerr(msg)         DBMSG(msg)
	#define DBGDevMode(msg)     DBMSG(msg)
	#define DBGDlg(msg)         DBMSG(msg)
	#define DBGdispmemop(msg)   DBMSG(msg)
	#define DBGCartInfo(msg)    DBMSG(msg)
	#define DBGupdatecart(msg)  DBMSG(msg)
	#define DBGsfdcase(msg)     DBMSG(msg)
	#define DBGpaper(msg)       DBMSG(msg)
#else
	#define DBGprtbox(msg)      /*null*/
	#define DBGerr(msg)         /*null*/
	#define DBGDevMode(msg)     /*null*/
	#define DBGDlg(msg)         /*null*/
	#define DBGdispmemop(msg)   /*null*/
	#define DBGCartInfo(msg)    /*null*/
	#define DBGupdatecart(msg)  /*null*/
	#define DBGsfdcase(msg)     /*null*/
	#define DBGpaper(msg)       /*null*/
#endif


/***************************************************************************\
 *							Global & Module Variables
\***************************************************************************/

static BOOL DevModeBusy = FALSE;

extern HANDLE hLibInst; 	/* Driver library Instance handle */
static HANDLE hDMdata;		/* only used if DevMode Dialog box used */
static BOOL HelpWasCalled = FALSE;

/***************************************************************************\
 *							Data Structures
\***************************************************************************/

typedef struct tagDMData {	/* for "large" DeviceMode() "local" data */

    DJDEVMODE CurEnv, OldEnv;
    PRTINFO    PrtStuff[MAX_PRINTERS];
    CARTINFO   CartStuff[MAX_CARTRIDGES];

    WORD totalCarts;
    WORD totalPrinters;
    WORD paperbits[MAX_PAPERLIST];
    WORD paperStrs[MAX_PAPERSIZES];
    WORD sourceStrs[MAX_PAPERSOURCES];

    BOOL fontsOK;
    BOOL cartsVisible;
    BOOL LaserPortOn;

    char portName[32];

} FAR * LPDMDATA;


/***************************************************************************\
 *							Forward References
\***************************************************************************/

LOCAL WORD  GetFillPrtList(HWND,PRTINFO FAR *);
LOCAL VOID  DisplayMemoryOptions(HWND, PRTINFO FAR *, short, short, WORD);
LOCAL BOOL  UpdateCartridges(HWND, HWND, LPDMDATA, WORD);
LOCAL void  CheckDuplex(LPDJDEVMODE);
LOCAL short UpdatePaperSource(HWND,WORD, short, BOOL, WORD FAR *);
LOCAL short UpdatePaperSize(HWND, WORD, WORD, WORD FAR *);
extern short FAR PASCAL OptionsDlg(HANDLE, HWND, LPDJDEVMODE);
void NEAR PASCAL SetOrientIcon(HWND, LPDJDEVMODE);
LOCAL void  GetCartList(HWND, LPDMDATA);
LOCAL short LBCartIndex(LPDMDATA, short);
LOCAL short PaperBit2Str(short);
 
int FAR PASCAL lp_enbl(void);
int FAR PASCAL lp_disable(void);

#if defined(LOCAL_DEBUG)
LOCAL void  dumpDevMode(LPDJDEVMODE);
LOCAL void  dumpPrtInfo(PRTINFO FAR *);
      void  dumpCartInfo(CARTINFO FAR *);
#endif

LOCAL void  MergeEnvironment(LPDMDATA,LPDJDEVMODE,LPDJDEVMODE);
BOOL FAR PASCAL DialogFn(HWND, unsigned, WORD, LONG);
LOCAL void shiftCarts(LPDJDEVMODE, WORD, WORD);
LOCAL void UpdateNumCarts(HWND, WORD);
LOCAL void WriteWinIniEnv(LPDJDEVMODE, LPDJDEVMODE, LPSTR, LPSTR);
static void DLLErrorMsg();

/***********************************************************************\
 *		     D E B U G	  R O U T I N E S
\***********************************************************************/
#ifdef DBGdump

LOCAL void
dumpDevMode(LPDJDEVMODE lpEnv) {

#ifdef FLARP
    short ind;
#endif

    DBGDevMode(("     dmDeviceName: %ls\n",(LPSTR)lpEnv->dm.dmDeviceName));
    DBGDevMode(("     dmSpecVersion: %4xh\n",lpEnv->dm.dmSpecVersion));
    DBGDevMode(("     dmDriverVersion: %4xh\n",lpEnv->dm.dmDriverVersion));
    DBGDevMode(("     dmSize: %d\n",lpEnv->dm.dmSize));
    DBGDevMode(("     dmDriverExtra: %d\n",lpEnv->dm.dmDriverExtra));
    DBGDevMode(("     dmFields: %8lxh\n",lpEnv->dm.dmFields));
    DBGDevMode(("     dmOrientation: %d\n",lpEnv->dm.dmOrientation));
    DBGDevMode(("     dmPaperSize: %d\n",lpEnv->dm.dmPaperSize));
    DBGDevMode(("     dmCopies: %d\n",lpEnv->dm.dmCopies));
    DBGDevMode(("     dmDefaultSource: %d\n",lpEnv->dm.dmDefaultSource));
    DBGDevMode(("     dmPrintQuality: %d\n",lpEnv->dm.dmPrintQuality));
    DBGDevMode(("     dmColor: %d\n",lpEnv->dm.dmColor));
    DBGDevMode(("     dmDuplex: %d\n",lpEnv->dm.dmDuplex));
    DBGDevMode(("     prtIndex: %d\n",lpEnv->prtIndex));
    DBGDevMode(("     romind: %d\n",lpEnv->romind));
    DBGDevMode(("     romcount: %d\n",lpEnv->romcount));
    DBGDevMode(("     prtCaps: %4xh\n",lpEnv->prtCaps));
    DBGDevMode(("     prtResFac: %d\n",lpEnv->prtResFac));
    DBGDevMode(("     availmem: %d KB\n",lpEnv->availmem));
    DBGDevMode(("     paperInd: %d\n",lpEnv->paperInd));
    DBGDevMode(("     maxPgSoft: %d KB\n",lpEnv->maxPgSoft));
    DBGDevMode(("     maxSoft: %d KB\n",lpEnv->maxSoft));
    DBGDevMode(("     numCartridges: %d\n", lpEnv->numCartridges));

#ifdef FLARP
    for (ind = 0; ind < DEVMODE_MAXCART; ++ind) {
        DBGDevMode(("%d:  cartIndex=%d, cartind=%d, cartcount=%d\n",
	    ind, lpEnv->cartIndex[ind], lpEnv->cartind[ind],
	    lpEnv->cartcount[ind]));
    }
#endif
}

void dumpPRTINFO(lpPI)
	PRTINFO FAR *lpPI;
	{
	DBMSG(("    lpPI->devname      = %ls\n", lpPI->devname));
	DBMSG(("    lpPI->availmem     = %d\n",  lpPI->availmem));
	DBMSG(("    lpPI->realmem      = %ls\n", lpPI->realmem));
	DBMSG(("    lpPI->caps         = %d\n",  lpPI->caps));
	DBMSG(("    lpPI->romind       = %d\n",  lpPI->romind));
	DBMSG(("    lpPI->romcount     = %d\n",  lpPI->romcount));
	DBMSG(("    lpPI->maxpgsoft    = %d\n",  lpPI->maxpgsoft));
	DBMSG(("    lpPI->maxsoft      = %d\n",  lpPI->maxsoft));
	DBMSG(("    lpPI->numcart      = %d\n",  lpPI->numcart));
	DBMSG(("    lpPI->indlistbox   = %d\n",  lpPI->indlistbox));
	DBMSG(("    lpPI->indpaperlist = %d\n",  lpPI->indpaperlist));
	}	

void dumpCartInfo(cinfo)
CARTINFO FAR *cinfo;
{
	DBGCartInfo(("CartInfo is cartname: %ls\n",cinfo->cartname));
	DBGCartInfo(("            cartind: %d\n",cinfo->cartind));
	DBGCartInfo(("            cartcount: %d\n",cinfo->cartcount));
}	
#endif


/****************************************************************************\
 *
 *  name: DialogFn
 *
 *	 description:
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

BOOL FAR PASCAL
DialogFn(HWND hDB, unsigned message, WORD wParam, LONG lParam) {

    short temp;
    LPDMDATA lpDM;
    PRTINFO FAR *lpPI;
    LPDJDEVMODE lpDevmode;
    char buf[30];
    // HANDLE gHSysMenu; // for about box system menu item

    /* lock down the DevMode data--terminate DialogBox if we can't */

    if (!(lpDM = (LPDMDATA) GlobalLock(hDMdata))) {
	EndDialog(hDB,SP_OUTOFMEMORY);
	return TRUE;
    }


    lpDevmode = &lpDM->CurEnv;			    /* used a bunch */
    lpPI = &lpDM->PrtStuff[lpDevmode->prtIndex];    /*	   ditto    */


    switch (message) {

	/*  Initialize the dialog box values --------------------------- */

        case WM_INITDIALOG:

            CenterDlg(hDB);
			/*************************************************************\
             *  Set the caption of the dialog to "DeskJet Family on <port>
            \*************************************************************/
            {
			short printlen;
			char captionText[64];

			printlen = GetWindowText(hDB, captionText, sizeof(captionText));

			if (sizeof(captionText) > printlen+1)
				if ((sizeof(captionText)-printlen-1) > sizeof(lpDM->portName))
					{
					lmemcpy(&captionText[printlen], lpDM->portName,
						sizeof(lpDM->portName));
					captionText[printlen+sizeof(lpDM->portName)] = '\0';
					}
				else
					{
					lmemcpy(&captionText[printlen], lpDM->portName,
						sizeof(captionText)-printlen-1);
					captionText[sizeof(captionText)-1] = '\0';
					}
			else
				captionText[sizeof(captionText)-1] = '\0';

			SetWindowText(hDB, captionText);
            }

		/********************************************\
	     *	Get PrtStuff and fill in printer listbox.
		\********************************************/

	    lpDM->totalPrinters = GetFillPrtList(hDB, lpDM->PrtStuff);

	    if (lpDevmode->prtIndex > lpDM->totalPrinters)
		lpPI = &lpDM->PrtStuff[lpDevmode->prtIndex = 0];

	    SendDlgItemMessage(hDB, PRTBOX, CB_SETCURSEL,
			       lpPI->indlistbox,0L);

		/**************************\
		 *  Fill in memory options.
		\**************************/
        {
		short i, refind = lpPI->indlistbox;

		/* find first occurrance of this printer */

		for (i = 0; i < lpDM->totalPrinters &&
		    lpDM->PrtStuff[i].indlistbox < refind; ++i)
		    ;

		DBGdispmemop(("CurEnv.prtIndex=%d, refind=%d,"
			      " first occurance=%d\n", lpDevmode->prtIndex,
			      refind, i));

		DisplayMemoryOptions(hDB, lpDM->PrtStuff, i, lpPI->availmem,
				     lpDM->totalPrinters);
        }

#ifdef SUPPORT_DUPLEX
	    CheckDuplex(lpDevmode);	/*  Make sure Duplex is setup okay */
#endif
		/****************\
		 *	Get CartStuff
        \****************/

	    GetCartList(hDB, lpDM);

	    /*	Display or disable cartridges (depending upon printer). */

	    lpDM->cartsVisible = FALSE;
	    UpdateNumCarts(hDB, lpPI->numcart);

	    if (lpPI->numcart > 0)

		lpDM->cartsVisible =
		    UpdateCartridges(hDB,GetDlgItem(hDB,CARTBOX),lpDM,
				     lpPI->numcart);

		/***************************************************************\
		 * Put allowed paper trays (sources) into paper source combobox
		\***************************************************************/

	    lpDevmode->dm.dmDefaultSource =

		UpdatePaperSource(hDB,lpDevmode->prtCaps,
				  lpDevmode->dm.dmDefaultSource,0,
				  lpDM->sourceStrs);

		/****************************************\
		 * Put allowed paper sizes into combobox
		\****************************************/

	    GetPaperBits(hLibInst, lpDM->paperbits);

	    lpDevmode->dm.dmPaperSize =

		UpdatePaperSize(hDB,lpDM->paperbits[lpDevmode->paperInd],
				lpDevmode->dm.dmPaperSize,lpDM->paperStrs);

	    if ((lpDevmode->prtCaps & NOSOFT) || !lpDM->fontsOK)
                EnableWindow(GetDlgItem(hDB,IDSOFTFONT),FALSE);

		/******************************\
		 * Set the current orientation
		\******************************/

	    CheckRadioButton(hDB, PORTRAIT, LANDSCAPE,
			    (lpDevmode->dm.dmOrientation == DMORIENT_PORTRAIT) ?
			    PORTRAIT : LANDSCAPE);

	    SetOrientIcon(hDB, lpDevmode);

		/**************************************\
	     * Set the current graphics resolution
		\**************************************/

	    if (lpDevmode->prtResFac == SF300)
                CheckRadioButton(hDB, DPI75, DPI300, DPI300);
	    else if (lpDevmode->prtResFac == SF150)
                CheckRadioButton(hDB, DPI75, DPI300, DPI150);
		else
                CheckRadioButton(hDB, DPI75, DPI300, DPI75);

		/***************************************************************\
		 * Disable the Options... button if the printer doesn't support
	     * duplex and the DP-TEK LaserPort isn't available.
		\***************************************************************/

#ifdef SUPPORT_LASERPORT
	    if (lpDM->LaserPortOn = lp_enbl())	    /* LaserPort available? */
		lp_disable();
#endif

#ifdef SUPPORT_OPTIONS_MENU
	    if (!(lpDevmode->prtCaps & ANYDUPLEX) && !lpDM->LaserPortOn)
		EnableWindow(GetDlgItem(hDB, IDOPTION), FALSE);
		//ShowWindow(GetDlgItem(hDB, IDOPTION), SW_HIDE);
#endif

#ifdef SUPPORT_COPIES
	    SetDlgItemInt(hDB,COPYBOX,lpDevmode->dm.dmCopies,0);
#endif

	    /* Necessary due to a Windows 3.0 bug?!? ************************/

	    SetFocus(GetDlgItem(hDB, PRTBOX));

            break;

	/*********************************************************************\
	 * Process System commands (make About dialog appear, in this case....
	\*********************************************************************/

	case WM_SYSCOMMAND:

		switch (wParam)
		    {
		    case SC_CLOSE:		// close with System menu
				wParam = IDOK;		// fake the OK button..
		    	goto closeprogram;

		    default:
				GlobalUnlock(hDMdata);
				return FALSE;
		    }
			break;	/* end of case WM_SYSCOMMAND */


	/* Process messages from the dialog controls ------------------- */

	case WM_COMMAND:

	    switch (wParam)
			{
			case PORTRAIT:
			case LANDSCAPE:

			    CheckRadioButton(hDB, PORTRAIT, LANDSCAPE, wParam);
			    lpDevmode->dm.dmOrientation = (wParam == PORTRAIT) ?
			       DMORIENT_PORTRAIT : DMORIENT_LANDSCAPE;
			    SetOrientIcon(hDB, lpDevmode);
				break;

			case DPI75:
			case DPI150:
			case DPI300:

                CheckRadioButton(hDB, DPI75, DPI300, wParam);
		    	if (wParam==DPI300)
					{
					lpDevmode->prtResFac=SF300;
					lpDevmode->dm.dmPrintQuality = DMRES_HIGH;
		    		}
				else if (wParam==DPI150)
					{
					lpDevmode->prtResFac=SF150;
					lpDevmode->dm.dmPrintQuality = DMRES_MEDIUM;
		    		}
				else
					{
					lpDevmode->prtResFac=SF75;
					lpDevmode->dm.dmPrintQuality = DMRES_LOW;
		    		}
                break;


			case MEMBOX:
				{
				short i, refind;

                DBGdispmemop(("MEMBOX...\n"));

				temp = (short)SendDlgItemMessage(hDB, MEMBOX, CB_GETCURSEL,
						     0, 0L);
				if (temp == CB_ERR)
					{
					SendDlgItemMessage(hDB, MEMBOX, CB_SETCURSEL, 0, 0L);
					temp = 0;
					}
				/**********************************************\
				 * Locate the first occurrance of this printer
				 * in the array of prtinfo structs.
				\**********************************************/

				refind = lpPI->indlistbox;
				for (i = 0; i < lpDM->totalPrinters &&
				lpDM->PrtStuff[i].indlistbox < refind; ++i)
				/* do nothing statement */;

				DBGdispmemop(("temp=%d, refind=%d, first occurance=%d\n", temp, refind, i));

				/***************************************************\
				 *  The currently selected printer is the first
				 *  occurrance of the printer in the prtinfo array
				 *  plus the index of the selected memory option
				 *  (this works because we displayed the memory
				 *  options in the order they appear in the prtinfo
				 *  list and we've required the operator to list
				 *  the same printer with different memory in order
				 *  in the resource file).
				\***************************************************/

			    lpPI = &lpDM->PrtStuff[lpDevmode->prtIndex = i + temp];

			    lpDevmode->availmem = lpPI->availmem;

				DBGdispmemop(("prtIndex=%d, availmem=%d\n",
							   lpDevmode->prtIndex, lpDevmode->availmem));

					/*****************************************************\
					 * Update cartridge listbox to reflect printer change
					\*****************************************************/

					UpdateNumCarts(hDB, lpPI->numcart);

					if (lpPI->numcart > 0)
					    lpDM->cartsVisible =
							UpdateCartridges(hDB,GetDlgItem(hDB,CARTBOX),
						 					 lpDM,lpPI->numcart);
					else
						{
						if (lpDM->cartsVisible)
							SendDlgItemMessage(hDB,CARTBOX,LB_RESETCONTENT, 0,0L);

					    lpDM->cartsVisible = FALSE;
					    lpDevmode->numCartridges = 0;
			    		lmemset((LPSTR)lpDevmode->cartIndex, 0, DEVMODE_MAXCART*2);
						lmemset((LPSTR)lpDevmode->cartind,   0, DEVMODE_MAXCART*2);
						lmemset((LPSTR)lpDevmode->cartcount, 0, DEVMODE_MAXCART*2);
						}
				break;
                }


			case PRTBOX:
            	{
				short i, j;

				/**********************************************************\
				 * Pick up the selected printer from the printer combobox.
				\**********************************************************/

				temp = (short)SendDlgItemMessage(hDB, PRTBOX, CB_GETCURSEL, 0, 0L);

				DBGprtbox(("case PRTBOX: temp = %d\n", temp));

				if (temp == CB_ERR)
					{
					SendDlgItemMessage(hDB, PRTBOX, CB_SETCURSEL, 0, 0L);
					temp = 0;
					}

				/***********************************************\
				 * Locate the range of printers (same printer,
				 * different memory options) for which this
				 * printer exists.
				\***********************************************/

				for (i = 0; i < lpDM->totalPrinters &&
				lpDM->PrtStuff[i].indlistbox < temp; ++i)
				DBGprtbox(("i = %d, indlistbox = %d\n", i, lpDM->PrtStuff[i].indlistbox));

		    	for (j = i; j < lpDM->totalPrinters &&
				lpDM->PrtStuff[j].indlistbox == temp; ++j)
				DBGprtbox(("j = %d, indlistbox = %d\n", j, lpDM->PrtStuff[j].indlistbox));

				/**************************************************\
				 * Change all the printer data only if the printer
				 * selection has really changed.
				\**************************************************/

				if (lpDevmode->prtIndex < i || lpDevmode->prtIndex >= j)
					{
					BOOL prevWasAuto = (lpDevmode->prtCaps & AUTOSELECT);

					lpPI = &lpDM->PrtStuff[lpDevmode->prtIndex = i];

#ifdef LOCAL_DEBUG
					/*dumpPRTINFO(lpPI);*/
#endif

					lpDevmode->availmem = lpPI->availmem;

					DBGdispmemop(("PRTBOX: prtIndex=%d, availmem=%d\n",
				     				lpDevmode->prtIndex,lpDevmode->availmem));

					lpDevmode->prtCaps   = lpPI->caps;
					lpDevmode->romind    = lpPI->romind;
					lpDevmode->romcount  = lpPI->romcount;
					lpDevmode->maxPgSoft = lpPI->maxpgsoft;
					lpDevmode->maxSoft   = lpPI->maxsoft;
					lpDevmode->paperInd  = lpPI->indpaperlist;

					if (lpDevmode->options & OPTIONS_FORCESOFT)
						lpDevmode->prtCaps &= ~(NOSOFT);

					/**************************\
				     *  Display memory options
					\**************************/

					DisplayMemoryOptions(hDB,lpDM->PrtStuff,i,
					    lpPI->availmem,lpDM->totalPrinters);
#ifdef SUPPORT_DUPLEX
					CheckDuplex(lpDevmode);     /* verify duplex fields */
#endif
					/************************\
					 * Update tray selection
					\************************/

					lpDevmode->dm.dmDefaultSource =

				    UpdatePaperSource(hDB,lpDevmode->prtCaps,
									  lpDevmode->dm.dmDefaultSource,
									  prevWasAuto,lpDM->sourceStrs);

					/************************\
                     * Update paper sizes.
					\************************/

					lpDevmode->dm.dmPaperSize =

			    	UpdatePaperSize(hDB,
									lpDM->paperbits[lpDevmode->paperInd],
									lpDevmode->dm.dmPaperSize,
									lpDM->paperStrs);

					/************************************************\
					 * A change in printer may enable or disable the
					 * selection of dmDefaultSource--make sure the
					 * DEVMODE struct is correct.  NOTE: very similar
					 * code exists in environ.c, if you update this
					 * you may need to update that also
					\************************************************/

					if ((lpDevmode->prtCaps &
					    (AUTOSELECT|LOTRAY|ANYENVFEED|NOMAN)) != NOMAN)
			    			lpDevmode->dm.dmFields |= DM_DEFAULTSOURCE;
					else
			    		lpDevmode->dm.dmFields &= ~DM_DEFAULTSOURCE;

					/*****************************************************\
					 * Update cartridge listbox to reflect printer change
					\*****************************************************/

					UpdateNumCarts(hDB, lpPI->numcart);

					if (lpPI->numcart > 0)
					    lpDM->cartsVisible =
							UpdateCartridges(hDB,GetDlgItem(hDB,CARTBOX),
						 					 lpDM,lpPI->numcart);
					else
						{
						if (lpDM->cartsVisible)
							SendDlgItemMessage(hDB,CARTBOX,LB_RESETCONTENT, 0,0L);

					    lpDM->cartsVisible = FALSE;
					    lpDevmode->numCartridges = 0;
			    		lmemset((LPSTR)lpDevmode->cartIndex, 0, DEVMODE_MAXCART*2);
						lmemset((LPSTR)lpDevmode->cartind,   0, DEVMODE_MAXCART*2);
						lmemset((LPSTR)lpDevmode->cartcount, 0, DEVMODE_MAXCART*2);
						}


#ifdef SUPPORT_OPTIONS_MENU

					/***********************************\
					 * enable or disable the Options...
					 * button as necessary:
					\***********************************/

					EnableWindow(GetDlgItem(hDB, IDOPTION),
					    		(lpDevmode->prtCaps & ANYDUPLEX) ||
					      		lpDM->LaserPortOn);
#endif

					if ((lpDevmode->prtCaps & NOSOFT) || !lpDM->fontsOK)
                            EnableWindow(GetDlgItem(hDB,IDSOFTFONT),FALSE);
                        else
                            EnableWindow(GetDlgItem(hDB,IDSOFTFONT),TRUE);
					}
				}
				break;

			case TRAYBOX:

				/**********************************************\
				 * Pick up selected paper source from combobox
				\**********************************************/

			    temp = (short)SendDlgItemMessage(hDB, TRAYBOX, CB_GETCURSEL, 0, 0L);

			    DBGpaper(("TRAYBOX: Current paper source = %d, ",temp));

			    if (temp == CB_ERR)
					{
					SendDlgItemMessage(hDB,TRAYBOX,CB_SETCURSEL,0,0L);
					temp = 0;
			    	}

			    lpDevmode->dm.dmDefaultSource = lpDM->sourceStrs[temp];

		    	break;


			case SIZEBOX:

				/****************************************************\
				 * Pick up the selected paper size from the combobox
				\****************************************************/

			    temp = (short)SendDlgItemMessage(hDB, SIZEBOX, CB_GETCURSEL, 0, 0L);

			    DBGpaper(("SIZEBOX: Current paper size = %d, ",temp));

			    if (temp == CB_ERR)
					{
					SendDlgItemMessage(hDB,SIZEBOX,CB_SETCURSEL,0,0L);
					temp = 0;
		    		}

			    lpDevmode->dm.dmPaperSize = lpDM->paperStrs[temp];

			    break;


			case CARTBOX:

				if (lpDM->cartsVisible)
					lpDM->cartsVisible =
						UpdateCartridges(hDB,GetDlgItem(hDB,CARTBOX), lpDM,
					     lpPI->numcart);
				break;

#ifdef SUPPORT_COPIES
			case COPYBOX:

                    {
					BOOL flag;
					int value;

					value = GetDlgItemInt(hDB,COPYBOX,(BOOL FAR *)&flag,FALSE);

					if (flag)
						lpDevmode->dm.dmCopies = value;
					}
                    break;
#endif
			case IDOK:
			case IDCANCEL:

closeprogram:	/************************\
				 * come here if SC_CLOSE
				\************************/

				if (lpDM->cartsVisible && lpPI->numcart > 0)
					UpdateCartridges(hDB, GetDlgItem(hDB,CARTBOX),
						lpDM,lpPI->numcart);

				if (HelpWasCalled)
					WinHelp(hDB, (LPSTR) "deskjet.hlp",
							(WORD) HELP_QUIT,
							(DWORD) NULL);
				EndDialog(hDB, wParam);
				GlobalUnlock(hDMdata);

				return TRUE;


			case IDSOFTFONT:

		    	DBGDlg(("DevMode...DialogFn(): CALLING FONT INSTALLER\n"));

				{
				int fsvers, printClass;
				HANDLE hFIlib;
				int (FAR * PASCAL lpFIns)(HWND,LPSTR,LPSTR,BOOL,int,int);

				if ((hFIlib = LoadLibrary(FontInstallerStr)) < 32 ||
					!(lpFIns = GetProcAddress(hFIlib,"InstallSoftFont")))
					{
					if (hFIlib >= 32)
						{
				    	FreeLibrary(hFIlib);
				    	DLLErrorMsg();
						}
					DBGerr(("Can't load FINSTALL library or find entry point!\n"));
					break;
		    		}

				/********************************************************\
				 * Determine which printer we are dealing with & pass to
				 * the font installer.
				\********************************************************/

				switch (lpDevmode->prtIndex)
					{
					case DESKJET_None:
					case DESKJET_128K:
					case DESKJET_256K:
						printClass = 1;      /* DeskJet */
						break;
					case DESKJET_PLUS_None:
					case DESKJET_PLUS_128K:
					case DESKJET_PLUS_256K:
					case DESKJET_PLUS_384K:
					case DESKJET_PLUS_512K:
						printClass = 2;      /* DeskJet PLUS */
						break;
					default:
						printClass = 1;      /* Default to DeskJet */
						break;
					}

			    fsvers = (*lpFIns)(hDB, ModuleNameStr, lpDM->portName,
							      (GetKeyState(VK_SHIFT) < 0 &&
					    		   GetKeyState(VK_CONTROL) < 0),
								   lpDevmode->fsvers,
								   (lpDevmode->prtCaps & NOSOFT) ? 256 : printClass);

			    FreeLibrary(hFIlib);

				/****************************************************\
				 * InstallSoftFont() returns positive non-zero value
				 * when it does something good.
				 * This value is 1 or the version number.
				\****************************************************/

			    if (fsvers>0)
					{
            		EnableWindow(GetDlgItem(hDB,IDCANCEL),FALSE);
					lpDevmode->fsvers = fsvers;

					/*********************************************\
					 * Installed cartridges may have been changed
					\*********************************************/

					GetCartList(hDB, lpDM);

            		/********************************\
					 * Display or disable cartridges
					\********************************/

					SendDlgItemMessage(hDB, CARTBOX, LB_RESETCONTENT,0,0L);

					lpDM->cartsVisible = FALSE;
					UpdateNumCarts(hDB, lpPI->numcart);

					if (lpPI->numcart > 0)
			    		lpDM->cartsVisible =
							UpdateCartridges(hDB,GetDlgItem(hDB,CARTBOX),
						 					 lpDM,lpPI->numcart);
					}

				/*************************************************\
				 * SetFocus seems to be needed in protect mode ?!
				\*************************************************/

			    SetFocus(GetDlgItem(hDB, PRTBOX));
				}
				break;

#ifdef SUPPORT_OPTIONS_MENU

			case IDOPTION:

				DBGDlg(("DevMode...DialogFn(): CALLING OPTIONS DIALOG\n"));

				OptionsDlg(hLibInst, hDB, lpDevmode);

				if (lpDevmode->options & OPTIONS_FORCESOFT)
					lpDevmode->prtCaps &= ~(NOSOFT);
				break;
#endif
			case IDABOUT:
				{
				FARPROC lpDlgFunc;

				lpDlgFunc =
					MakeProcInstance(GenericWndProc, hLibInst);
				DialogBox(hLibInst,MAKEINTRESOURCE(SFABOUT), hDB, lpDlgFunc);
				FreeProcInstance(lpDlgFunc);
				}
				SetFocus(GetDlgItem(hDB, PRTBOX));	// ???
				break;

			case IDHELP:

				/***********************************************\
				 * We must call WinHelp(.... HELP_QUIT...) when
				 * we exit from the dialog now..
				\***********************************************/

				HelpWasCalled = WinHelp(hDB, (LPSTR) "deskjet.hlp",
										(WORD) HELP_INDEX,
										(DWORD) 0L);
				break;

			default:

				/*****************************\
				 * A message we don't process
				\*****************************/

				GlobalUnlock(hDMdata);
				return FALSE;
			}
            break;
		}

    GlobalUnlock(hDMdata);
    return FALSE;
}


/****************************************************************************\
 *
 *  name: GetFillPrtList
 *
 *	 description:
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL WORD GetFillPrtList(hDB, printers)
    HWND hDB;
    PRTINFO FAR *printers;
    {
    BOOL infoLoaded;
    PRTINFO FAR *p, FAR *top = printers;
    short numPrinters, ind, i, numlisted;

    for (ind = 0, numlisted = 0, numPrinters = 0, infoLoaded=TRUE;
        (ind < MAX_PRINTERS) && infoLoaded;
        ++ind, ++printers)
        {
	if (infoLoaded = GetPrtItem(printers, ind, hLibInst))
            {
	    ++numPrinters;

            for (i = 0, p = top; i < ind &&
                lstrcmp(p->devname, printers->devname); ++i, ++p)
                ;

            if (i < ind)
                {
                /*  This is a true kludge:  it comes from a history of
                 *  handling the same printer with different memory options.
                 *  Enough excuses, when we encounter a printer listed in
                 *  the resource file which matches a printer we have
                 *  already displayed in the printer list box, then we 
                 *  assume (actually, depend) it matches exactly but only
                 *  differs by the available memory.  We do not display
                 *  the printer again, and we remember the index to what
                 *  was already displayed -- this index will be used in
                 *  DialogFn() to derive the correct memory options and
                 *  correct printer.
                 */
                printers->indlistbox = p->indlistbox;
                }
            else
                {
                /*  Add unique printer to list box
                 */
		SendDlgItemMessage(hDB,PRTBOX,CB_INSERTSTRING,(WORD)-1,
                    (LONG)(LPSTR)printers->devname);

                printers->indlistbox = numlisted++;
                }
#ifdef LOCAL_DEBUG
            /*dumpPRTINFO(printers);*/
#endif
            }
	}
    return numPrinters;
    }


/*******************************************\
 *
 *  name: UpdateCartridges
 *
 *	 description:
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\*******************************************/

LOCAL BOOL UpdateCartridges(hDB, hLB, lpDM, limit)
	HWND     hDB;
	HWND     hLB;
	LPDMDATA lpDM;
	WORD     limit;
	{
	WORD          ind, j;
	BOOL          bNone;
	LPDJDEVMODE   lpDevmode = &lpDM->CurEnv;
	CARTINFO FAR *lpCarts = lpDM->CartStuff;

#ifdef DBGdump
	dumpDevMode(lpDevmode);
#endif

	DBGupdatecart(("UpdateCartridges(%d,%d,%lp,%lp,%d) vis=%ls, numcart=%d\n",
		(HWND)hDB, (HWND)hLB, lpDevmode, lpCarts, limit,
		(lpDM->cartsVisible) ? (LPSTR)"TRUE" : (LPSTR)"FALSE",
		lpDevmode->numCartridges));

	if (lpDevmode->numCartridges > DEVMODE_MAXCART)
		{
		DBGupdatecart(
			("sanity check: numCartridges=%d, bigger than max (%d)!\n",
			lpDevmode->numCartridges, DEVMODE_MAXCART));
			lpDevmode->numCartridges = DEVMODE_MAXCART;
		}

	if (!lpDM->cartsVisible)
		{
		WORD lastCart = 0;

		DBGupdatecart(("UC(): %d selected out of %d\n",
			lpDevmode->numCartridges,lpDM->totalCarts));

		/*  Disable drawing of listbox while we fill it in.
		 */
		SendMessage(hLB, WM_SETREDRAW, FALSE, 0L);

		/*  The cartridge listbox is empty, fill it in.
		 */
		for (ind = 0; ind < lpDM->totalCarts; ++ind, ++lpCarts)
			{
			SendDlgItemMessage(hDB, CARTBOX, LB_INSERTSTRING, (WORD)(-1),
				(LONG)(LPSTR)lpCarts->cartname);
			}

		SendDlgItemMessage(hDB, CARTBOX, LB_SETSEL, FALSE, (long)(-1));

		/*  Highlight the cartridges listed in CurEnv.
		 */
		for (ind = 0; ind < lpDevmode->numCartridges; )
			{
			short iT;

			if (((iT=LBCartIndex(lpDM,ind)) == 0) &&
				(lpDevmode->numCartridges > 1))
				{
				DBGupdatecart(
					("suppressing highlight of 'none' because other cartridges selected\n"));
				shiftCarts(lpDevmode, ind, lpDevmode->numCartridges--);
				}
			else if (iT>=0)
				{
				DBGupdatecart(("highlighting cartridge %d\n",iT));
				SendDlgItemMessage(hDB, CARTBOX, LB_SETSEL, TRUE, (long)iT);
				lastCart = iT;
				++ind;
				}
			else
				{
				DBGupdatecart(("no cartridge %d\n",iT));
				shiftCarts(lpDevmode, ind, lpDevmode->numCartridges--);
				}
			}

		/*  Enable drawing of listbox and invalidate it so
		 *  it will be drawn immediately.
		 */
		SendMessage(hLB, WM_SETREDRAW, TRUE, 0L);
		InvalidateRect(hLB, (LPRECT)0L, FALSE);
		}
	else
		{
		/*  see if None (first item) has been selected.
		 */
		bNone = (BOOL)SendDlgItemMessage(hDB, CARTBOX, LB_GETSEL, 0, 0L);

		#ifdef DEBUG
			DBGupdatecart(("'None' has been selected\n"));
		#endif

		/*  For each currently selected cartridge.
		 */
		for (ind = 0; ind < lpDevmode->numCartridges; )
			{
			int iT=LBCartIndex(lpDM,ind);

			/*  Verify that the cartridge is still selected.
			 */
			DBGupdatecart(("verify cartridge %d\n",iT));

			if (!SendDlgItemMessage(hDB, CARTBOX, LB_GETSEL,iT,0L))
				{
				/*  Cartridge is not selected, remove it from the list.
				 */
				DBGupdatecart(("...not selected anymore\n"));
				shiftCarts(lpDevmode, ind, lpDevmode->numCartridges--);
				}
			else if (bNone && (iT > 0))
				{
				/*  Cartridge IS selected, but 'None' was selected, too
				 */
				DBGupdatecart(("'None' selected, deselect %d\n", iT));
				shiftCarts(lpDevmode, ind, lpDevmode->numCartridges--);
				SendDlgItemMessage(hDB, CARTBOX, LB_SETSEL, FALSE, (long)iT);
				}
			else
				++ind;
			}

		bNone = FALSE;

		/*  For each cartridge in the listbox.
		 */
		for (ind = 0; ind < lpDM->totalCarts; ++ind)
			{
			/*  Continue if we already know cartridge is selected.
			*/
			for (j = 0; j < lpDevmode->numCartridges; ++j)
				{
				if (LBCartIndex(lpDM,j) == ind)
					break;
				}
			if (j < lpDevmode->numCartridges)
				continue;

			/*  Check to see if cartridge is selected.
			 */
			if (SendDlgItemMessage(hDB, CARTBOX, LB_GETSEL, ind, 0L))
				{
				/*  Cartridge IS selected.
				 */
				DBGupdatecart(("%d NOW selected\n", ind));

				/*  Don't allow the user to select 'none' if there
				 *  is more than one cartridge selected.
				 */
				if ((ind == 0) && (lpDevmode->numCartridges > 1))
					{
					DBGupdatecart(
						("(1)...0 unselected because other cartridges are selected"));
					DBGupdatecart((", numCartridges = %d\n",
						lpDevmode->numCartridges));
					SendDlgItemMessage(hDB, CARTBOX, LB_SETSEL, FALSE, 0L);
					continue;
					}

				/*  Make room for cartridge if necessary.
				 */
				if (lpDevmode->numCartridges >= DEVMODE_MAXCART)
					{
					short iT;

					/*  Overflow, knock out the first cartridge or 'none'.
					 */
					for (j = 0; j < DEVMODE_MAXCART; ++j)
						{
						if (lpDevmode->cartIndex[j] == 0)
							break;
						}
					if (j == DEVMODE_MAXCART)
						j = 0;

					iT=LBCartIndex(lpDM,j);

					DBGupdatecart(("...overflow, remove %d\n",iT));
					SendDlgItemMessage(hDB, CARTBOX, LB_SETSEL, FALSE, (long)iT);

					shiftCarts(lpDevmode, j, DEVMODE_MAXCART);
					j = lpDevmode->numCartridges - 1;
					}
				else
					{
					j = lpDevmode->numCartridges++;
					}

				/*  Add to list of cartridges.
				 */
				lpDevmode->cartIndex[j] = lpCarts[ind].iPCM;
				lpDevmode->cartind[j] = lpCarts[ind].cartind;
				lpDevmode->cartcount[j] = lpCarts[ind].cartcount;
				}
			}
		}

	/*  No cartridges selected -- select "none" (first item).
	 */
	if (!lpDevmode->numCartridges)
		{
		DBGupdatecart(("no cartridges, selecting 'None'\n"));

		lpDevmode->numCartridges = 1;
		lpDevmode->cartIndex[0] = 0;
		lpDevmode->cartind[0] = lpCarts[0].cartind;
		lpDevmode->cartcount[0] = lpCarts[0].cartcount;
		SendDlgItemMessage(hDB, CARTBOX, LB_SETSEL, TRUE, 0L);
		}

	/*  More than one cartridge selected, look for 'none'
	 *  (first item) and unselect it.
	 */
	if (lpDevmode->numCartridges > 1)
		{
		for (ind = 0; ind < lpDevmode->numCartridges; )
			{
			if (lpDevmode->cartIndex[ind] == 0)
				{
				DBGupdatecart(
					("(2)...0 unselected because other cartridges are selected"));
				DBGupdatecart((", numCartridges = %d\n",
					lpDevmode->numCartridges));
				SendDlgItemMessage(hDB, CARTBOX, LB_SETSEL, FALSE, 0L);
				shiftCarts(lpDevmode, ind, lpDevmode->numCartridges--);
				}
			else
				++ind;
			}
		}

	/*  Deselect some cartridges if the user has selected more than
	 *  is allowed for this printer.
	 */
	while (lpDevmode->numCartridges > limit)
		{
		int iT=LBCartIndex(lpDM,0);
		DBGupdatecart(("deselecting %d\n", iT));

		SendDlgItemMessage(hDB, CARTBOX, LB_SETSEL, FALSE, (long)iT);
		shiftCarts(lpDevmode, 0, lpDevmode->numCartridges--);
		}


	#ifdef LOCAL_DEBUG
	DBGupdatecart(("numCartridges=%d\n", lpDevmode->numCartridges));

	for (ind = 0; ind < DEVMODE_MAXCART; ++ind)
		{
		DBGupdatecart(("%d:  Index=%d, cartind=%d, cartcount=%d\n",
			ind, lpDevmode->cartIndex[ind], lpDevmode->cartind[ind],
			lpDevmode->cartcount[ind]));
		}
	#endif

	return TRUE;
	}

/****************************************************************************\
 *
 *  name: GetCartList
 *
 *	 description:
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL void GetCartList(HWND hDB, LPDMDATA lpDM)
	{
	int      ind;
	BOOL     infoLoaded;
	HANDLE   hWinCart;
	char     szBuf[64];
	CARTINFO FAR *carts = lpDM->CartStuff;
	HANDLE   hRes;
	LPINT    lpResList;

	/* define the "None" cartridge (index 0) */

	carts->iPCM = carts->cartind = carts->cartcount = 0;
	if (!LoadString(hLibInst,NULL_CART,carts->cartname,sizeof(carts->cartname)))
		lstrcpy(carts->cartname,"None");
	lpDM->totalCarts = 1;
	carts++;

	if ((hRes = FindResource(hLibInst,"CLIST",MAKEINTRESOURCE(PCMFILE)))
		&& (hRes = LoadResource(hLibInst,hRes)))
		{
		for (lpResList = (LPINT)LockResource(hRes);*lpResList;lpResList++)
			{
			if (!GetCartName(MAKEINTRESOURCE(*lpResList),
				carts->cartname,sizeof(carts->cartname)))
				continue;

			carts->iPCM = -*lpResList;
			carts->cartind = 1;
			carts->cartcount = 0;
			++carts;
			++lpDM->totalCarts;
			}

		UnlockResource(hRes);
		FreeResource(hRes);
		}

    /* access win.ini looking for cartridge info */

	MakeAppName30(ModuleNameStr,lpDM->portName,szBuf,sizeof(szBuf));

	if (!(hWinCart=InitWinSF(szBuf)))
		return;

	while ((ind=NextWinCart(hWinCart,szBuf,sizeof(szBuf)))>0)
		{
		if (!GetCartName(szBuf,carts->cartname,sizeof(carts->cartname)))
			continue;
		carts->iPCM=-ind;
		carts->cartind=1;
		carts->cartcount=0;
		++carts;
		++lpDM->totalCarts;
		}

	EndWinSF(hWinCart);

#ifdef DBGdumpcartinfo

	DBMSG(("GetCartList(): totalCarts = %d\n", lpDM->totalCarts));
	for (ind=0,carts=lpDM->CartStuff; ind < lpDM->totalCarts; ++ind, ++carts)
		{
		DBMSG(("GetCartList():  cartname = %ls\n", carts->cartname));
		DBMSG(("GetCartList():      iPCM = %d\n", carts->iPCM));
		DBMSG(("GetCartList():   cartind = %d\n", carts->cartind));
		DBMSG(("GetCartList(): cartcount = %d\n", carts->cartcount));
		}

#endif

	}

/****************************************************************************\
 *
 *  name: DisplayMemoryOptions
 *
 *	 description:
 *
 *	Update the memory options list box -- this happens at startup
 *	and at a printer change.  Note that the array of prtinfo contains
 *	multiple copies of the printer where only the available memory
 *	is different, they are tied together by sharing the same devname
 *	and the same indlistbox.
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

#ifdef LASERJET

LOCAL VOID DisplayMemoryOptions(hDB, printers, ind, availmem)
	HWND hDB;
	PRTINFO FAR *printers;
	short ind;
	short availmem;
	{
	short currentind, selectind, numlisted;
	PRTINFO FAR *p;

	DBGdispmemop(("DisplayMemoryOptions(%d,%lp,%d,%d): totalPrinters=%d\n",
		(HWND)hDB, printers, ind, availmem, totalPrinters));

	/*	Erase contents of listbox.
	 */
	SendDlgItemMessage(hDB, MEMBOX, LB_RESETCONTENT, 0, 0L);

	/*	Display all the available memory options.
	 */
	for (p = &printers[ind], currentind = p->indlistbox, numlisted = 0;
		ind < totalPrinters && p->indlistbox == currentind;
		++ind, ++p, ++numlisted)
		{
		DBGdispmemop(("...ind=%d, indlistbox=%d, currentind=%d, numlisted=%d\n",
			ind, p[ind].indlistbox, currentind, numlisted));
		DBGdispmemop(("   availmem=%d, realmem=%ls, refmem=%d\n",
			p->availmem, (LPSTR)p->realmem, availmem));

		SendDlgItemMessage(hDB,MEMBOX,LB_INSERTSTRING,(WORD)-1,
			(LONG)(LPSTR)p->realmem);

		if (p->availmem == availmem)
			selectind = numlisted;
		}

	DBGdispmemop(("END...ind=%d, indlistbox=%d, currentind=%d, numlisted=%d\n",
		ind, p[ind].indlistbox, currentind, numlisted));
	DBGdispmemop(("   availmem=%d, realmem=%ls, refmem=%d\n",
		p->availmem, (LPSTR)p->realmem, availmem));

	/*	Highlight item with matching availmem.
	 */
	SendDlgItemMessage(hDB, MEMBOX, LB_SETCURSEL, selectind, 0L);
	}

#endif


/****************************************************************************\
 *
 *  name:
 *
 *	 description:
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL VOID DisplayMemoryOptions(hDB, printers, ind, availmem, numPrinters)
HWND hDB;
PRTINFO FAR *printers;
short ind;
short availmem;
WORD  numPrinters;
{
    short currentind, selectind, numlisted;
    PRTINFO FAR *p;

    DBGdispmemop(("DisplayMemoryOptions(%d,%lp,%d,%d): numPrinters=%d\n",
		 (HWND)hDB, printers, ind, availmem, numPrinters));

    /*	Erase contents of combobox.
     */
    SendDlgItemMessage(hDB, MEMBOX, CB_RESETCONTENT, 0, 0L);

    /*  Display all the available memory options.
     */
    for (p = &printers[ind], currentind = p->indlistbox, numlisted = 0;
	ind < numPrinters && p->indlistbox == currentind;
	++ind, ++p, ++numlisted) {

        DBGdispmemop(("...ind=%d, indlistbox=%d, currentind=%d, numlisted=%d\n",
		     ind, p[ind].indlistbox, currentind, numlisted));
        DBGdispmemop(("   availmem=%d, realmem=%ls, refmem=%d\n",
		     p->availmem, (LPSTR)p->realmem, availmem));

	SendDlgItemMessage(hDB,MEMBOX,CB_INSERTSTRING,(WORD)-1,
			  (LONG)(LPSTR)p->realmem);

        if (p->availmem == availmem)
            selectind = numlisted;
    }

    DBGdispmemop(("END...ind=%d, indlistbox=%d, currentind=%d, numlisted=%d\n",
		  ind, p[ind].indlistbox, currentind, numlisted));
    DBGdispmemop(("   availmem=%d, realmem=%ls, refmem=%d\n",
		  p->availmem, (LPSTR)p->realmem, availmem));

    /*	Select item with matching availmem.
     */
    SendDlgItemMessage(hDB, MEMBOX, CB_SETCURSEL, selectind, 0L);
}


/****************************************************************************\
 *
 *  name: shiftCarts
 *
 *	 description: Remove the cartridge entry at ind and shift 
 *               all cartridge entries
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL void shiftCarts(lpDevmode, ind, last)
	LPDJDEVMODE lpDevmode;
	WORD ind;
	WORD last;
	{
	DBGupdatecart(("shiftCarts(%lp,%d,%d)\n", lpDevmode, ind, last));

	for (++ind; ind < last; ++ind)
		lpDevmode->cartIndex[ind-1] = lpDevmode->cartIndex[ind];
	lpDevmode->cartIndex[--last] = 0;
	lpDevmode->cartind[last] = 0;
	lpDevmode->cartcount[last] = 0;
	}


/****************************************************************************\
 *
 *  name: UpdateNumCarts
 *
 *	 description: Update number of cartridges in string above listbox.
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL void UpdateNumCarts(hDB, limit)
	HWND hDB;
	WORD limit;
	{
	char numcarts[64];

	if (limit > 0)
		{
		/*	Load resource string, parse for the '%' sign and replace
		 *	it with the maximum allowable cartridges.
		 */
		if (LoadString(hLibInst,IDS_NUMCARTS,numcarts,sizeof(numcarts)))
			{
			LPSTR s;

			for (s = numcarts; *s && *s != '%'; s++)
				;

			if (lstrlen(numcarts) < sizeof(numcarts) - 20)
				{
				char temp[10];
				lmemcpy(temp, &s[1], sizeof(temp));
				s += itoa(limit, s);
				lstrcpy(s, temp);
				}

			SetDlgItemText(hDB, NUMCARTS, numcarts);
			}
		}
	else
		{
		/*	No cartridges may be selected.
		 */
		if (LoadString(hLibInst,IDS_NOCARTS,numcarts,sizeof(numcarts)))
			SetDlgItemText(hDB, NUMCARTS, numcarts);
		}
	}



/****************************************************************************\
 *
 *  name: WriteWinIniEnv
 *
 *	 description: Write the environment information to the win.ini file.
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL void WriteWinIniEnv(lpDevmode, lpOldDevmode, lpPortName, lpProfile)
    LPDJDEVMODE lpDevmode;
    LPDJDEVMODE lpOldDevmode;
    LPSTR lpPortName;
    LPSTR lpProfile;
    {
    char appName[64];
    char name[16];
    char str_data[16];
    short ind, data, oldData, tmp;

#ifndef NO_PRIVATE_HACK     /************ delete me someday *********/
    HANDLE hKernel;
    FARPROC GetPint, WritePstr;

    if ((hKernel = LoadLibrary("KERNEL.EXE")) >= 32) {
	GetPint = GetProcAddress(hKernel,MAKEINTRESOURCE(127));
	WritePstr = GetProcAddress(hKernel,MAKEINTRESOURCE(129));
    }
#endif			    /************ delete me someday *********/

    MakeAppName30(ModuleNameStr,lpPortName,appName,sizeof(appName));

    DBMSG(("WriteWinIniEnv(%lp,%lp), appName=%ls\n",
	  lpDevmode, lpPortName, (LPSTR)appName));

    /*  For each dialog item.
     */
    for (ind = WININI_BASE; ind < WININI_LAST; ++ind)
        {
        tmp = ind;

        /*  Pick up the data
         */
        switch (ind)
            {
            case WININI_PAPER:
		oldData = lpOldDevmode->dm.dmPaperSize;
		data = lpDevmode->dm.dmPaperSize;
                break;

            case WININI_COPIES:
		oldData = lpOldDevmode->dm.dmCopies;

                /* ALWAYS SAY ONE COPY
		 * data = lpDevmode->dm.dmCopies;
                 */
                data = 1;
                break;

            case WININI_ORIENT:
		oldData = lpOldDevmode->dm.dmOrientation;
		data = lpDevmode->dm.dmOrientation;
                break;
                
            case WININI_PRTRESFAC:
                oldData = lpOldDevmode->prtResFac;
                data = lpDevmode->prtResFac;
                break;

            case WININI_TRAY:
		oldData = lpOldDevmode->dm.dmDefaultSource;

                /*  Do not write manual or envelope feed.
                 */
		if (lpDevmode->dm.dmDefaultSource == DMBIN_MANUAL ||
		    lpDevmode->dm.dmDefaultSource == DMBIN_ENVELOPE)

		    lpDevmode->dm.dmDefaultSource =
					  (lpDevmode->prtCaps & AUTOSELECT) ?
					   DMBIN_AUTO  :  DMBIN_UPPER;

		data = lpDevmode->dm.dmDefaultSource;
                break;

            case WININI_PRTINDEX:
                oldData = lpOldDevmode->prtIndex;
                data = lpDevmode->prtIndex;
                break;

            case WININI_NUMCART:
                oldData = lpOldDevmode->numCartridges;
                data = lpDevmode->numCartridges;
                break;

            case WININI_DUPLEX:
		oldData = lpOldDevmode->dm.dmDuplex;
		data = lpDevmode->dm.dmDuplex;
                break;

            case WININI_CARTINDEX:
            case WININI_CARTINDEX1:
            case WININI_CARTINDEX2:
            case WININI_CARTINDEX3:
            case WININI_CARTINDEX4:
            case WININI_CARTINDEX5:
            case WININI_CARTINDEX6:
            case WININI_CARTINDEX7:
                tmp -= WININI_CARTINDEX;

                if (tmp < lpDevmode->numCartridges)
                    {
                    oldData = lpOldDevmode->cartIndex[tmp];
                    data = lpDevmode->cartIndex[tmp];
                    if (data<0)
                        data=-data;
                    }
                else
                    {
                    /*  If entry exists, erase it.
                     */
                    name[0] = '\0';
                    if (tmp < lpOldDevmode->numCartridges &&
			LoadString(hLibInst,ind,(LPSTR)name,sizeof(name)))

#ifndef NO_PRIVATE_HACK
			if (lpProfile && GetPint && WritePstr) {
			    if ((int)(*GetPint)((LPSTR)appName,
				    (LPSTR)name,(int)-1,
				    (LPSTR)lpProfile) > 0)
				(*WritePstr)((LPSTR)appName,
					    (LPSTR)name,(LPSTR)NullStr,
					    lpProfile);
#else
			if (lpProfile) {
			    if (GetPrivateProfileInt(
					appName,name,-1,lpProfile) > 0)
				WritePrivateProfileString(appName,
					name,NullStr,lpProfile);
#endif
			} else
			    if (GetProfileInt(appName,name,-1) > 0)
				WriteProfileString(appName,name,NullStr);

                    data = oldData = 0;
                    }
                break;

            case WININI_TXWHITE:
                oldData = lpOldDevmode->txwhite;
                data = lpDevmode->txwhite;
                break;

            case WININI_OPTIONS:
                oldData = lpOldDevmode->options;
                data = lpDevmode->options;
                break;

            case WININI_FSVERS:
                oldData = lpOldDevmode->fsvers;
                data = lpDevmode->fsvers;
                break;

            case WININI_PRTCAPS:
                /*  The driver does not rely on getting this information
                 *  from the win.ini file.  It uses the prtCaps field for
                 *  the printer from the resource file.  This field is
                 *  written to the win.ini file so other apps can use it.
                 */
                oldData = lpOldDevmode->prtCaps;
                data = lpDevmode->prtCaps;
                break;

            case WININI_PAPERIND:
                oldData = lpOldDevmode->paperInd;
                data = lpDevmode->paperInd;
                break;

            default:
                oldData = 0;
                data = 0;
                break;
            }

        /*  Write data to win.ini
         */
        if (data != oldData)
            {
            name[0] = '\0';
            str_data[0] = '\0';
	    if (LoadString(hLibInst, ind, (LPSTR)name, sizeof(name)) &&
                itoa(data, (LPSTR)str_data))
		{
#ifndef NO_PRIVATE_HACK
		if (lpProfile && WritePstr)
		    (*WritePstr)((LPSTR)appName,(LPSTR)name,(LPSTR)str_data,
				 (LPSTR)lpProfile);
#else
		if (lpProfile)
		    WritePrivateProfileString(appName,name,str_data,lpProfile);
#endif
		else
		    WriteProfileString(appName,name,str_data);
                }
            }
	}

#ifndef NO_PRIVATE_HACK
    if (hKernel >= 32)
	FreeLibrary(hKernel);
#endif
    }

/****************************************************************************\
 *
 *  name:  ExtDeviceMode
 *
 *	 description:
 *
 * NOTE: be very careful of any static data used/set by this function
 * (and the functions it calls) because this routine may be reentered
 * by different applications.	For example, one app may have caused the
 * device mode dialog to appear (DM_PROMPT), and another app might
 * request a copy of the current DEVMODE settings (DM_COPY).  Multiple
 * calls for DM_PROMPT and/or DM_UPDATE processing are not allowed.
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

short FAR PASCAL ExtDeviceMode(
    HWND hWnd,
	 HANDLE hInst,
	 LPDJDEVMODE lpdmOutput,
	 LPSTR lpDeviceName,
	 LPSTR lpPort,
	 LPDJDEVMODE lpdmInput,
	 LPSTR lpProfile,
	 WORD Mode)
{
    LPDMDATA lpDM;
    HANDLE hDynData;
    short rc, exclusive;

    DBGDevMode(("ExtDeviceMode(%d,%d,%lp,%lp,%lp,%lp,%lp,%d)\n",
		hWnd,hInst,lpdmOutput,lpDeviceName,lpPort,lpdmInput,
		lpProfile,Mode));
    DBGDevMode(("     DeviceName = ->%ls<-   Port = ->%ls<-\n",
		lpDeviceName ? lpDeviceName : (LPSTR) "NULL",
		lpPort ? lpPort : (LPSTR) "NULL"));
    DBGDevMode(("     Profile    = ->%ls<-\n",
		lpProfile ? lpProfile : (LPSTR) "NULL"));
    DBGDevMode(("     Mode = %s %s %s %s\n",Mode & DM_UPDATE ? "UPDATE" : "",
		Mode & DM_COPY ? "COPY" : "", Mode & DM_PROMPT ? "PROMPT" :
		"", Mode & DM_MODIFY ? "MODIFY" : ""));


    /* Mode == 0 is a request for the full size of the DEVMODE structure */

    if (!Mode) {
	DBGDevMode(("ExtDeviceMode returning size: %d\n",sizeof(DJDEVMODE)));
	return sizeof(DJDEVMODE);
    }


    /* Okay, there is some real work to do.  Make sure we haven't been
       (re)entered more than once to UPDATE or PROMPT (possibly by two or
       more applications), then allocate and lock down our data areas */

    exclusive = Mode & (DM_UPDATE | DM_PROMPT);

    if (DevModeBusy) {
	if (exclusive)
	    return(SP_ERROR);
    } else
	DevModeBusy = exclusive;

    LockSegment(-1);		/* lock our own data segment */

    rc = SP_OUTOFMEMORY;

    if (hDynData = GlobalAlloc(GMEM_MOVEABLE,(DWORD)sizeof(struct tagDMData))) {
	if (!(lpDM = (LPDMDATA) GlobalLock(hDynData)))
	    goto ExtFree;
    } else
	goto ExtExit;


    /* Initialize a few items in the DevMode data area */

    lpDM->fontsOK = (Mode & DM_UPDATE);
    lpDM->totalCarts = lpDM->totalPrinters = 0;
    lmemcpy(lpDM->portName, lpPort, sizeof(lpDM->portName));


    /* Get a copy of the environment--build one if the user gave us a
       private .INI file, or there is no current environment, or it doesn't
       match our device */

    lstrcpy(lpDM->CurEnv.dm.dmDeviceName, lpDeviceName);

    if (lpProfile ||
	!GetEnvironment(lpPort,(LPSTR)&lpDM->CurEnv,sizeof(DJDEVMODE)) ||
	lstrcmp(lpDeviceName, lpDM->CurEnv.dm.dmDeviceName))

	MakeEnvironment(&lpDM->CurEnv, lpDeviceName, lpPort, lpProfile);
        

    /* Keep a copy of the current environment, changes may get written to
       a .INI file before we're finished. */

    lmemcpy((LPSTR)&lpDM->OldEnv, (LPSTR)&lpDM->CurEnv, sizeof(DJDEVMODE));


    /* If the user passed in a DEVMODE structure, merge it with the current
       environment before going futher */

    if ((Mode & DM_MODIFY) && lpdmInput)
	MergeEnvironment(lpDM,&lpDM->CurEnv,lpdmInput);


    /* Throw-up the device mode dialog box if the caller wants us to
       prompt the user for any changes */

    if (Mode & DM_PROMPT) {

	GlobalUnlock(hDynData);  /* let the data area move around if needed */

	hDMdata = hDynData;	 /* static for DialogFn() */

	rc = DialogBox(hInst,MAKEINTRESOURCE(DTMODE),hWnd,(FARPROC)DialogFn);

	if (!(lpDM = (LPDMDATA) GlobalLock(hDynData))) {
	    rc = SP_OUTOFMEMORY;
	    goto ExtFree;
	}

    } else

	rc = IDOK;	/* didn't prompt, but we still give the okay return */


    /* If the caller wants a copy of the resulting environment,
       give it to 'em */

    if ((Mode & DM_COPY) && lpdmOutput)
	lmemcpy((LPSTR)lpdmOutput, (LPSTR)&lpDM->CurEnv, sizeof(DJDEVMODE));


#ifdef LOCAL_DEBUG
    dumpDevMode(&lpDM->CurEnv);
#endif


    /* Finally, update the default environment if everything is okay so far
       (and the user didn't Cancel the dialog box), and the caller wants us
       to do so */

    if ((Mode & DM_UPDATE) && rc == IDOK) {

	SetEnvironment(lpPort, (LPSTR) &lpDM->CurEnv, sizeof(DJDEVMODE));
	WriteWinIniEnv(&lpDM->CurEnv,&lpDM->OldEnv, lpPort, lpProfile);
	SendMessage(0xffff, WM_DEVMODECHANGE, 0, (LONG)(LPSTR)lpDeviceName);
    }

    GlobalUnlock(hDynData);

ExtFree:
    GlobalFree(hDynData);

ExtExit:
    UnlockSegment(-1);

    if (exclusive)		/* since there can only be 1 exclusive	   */
	DevModeBusy = FALSE;	/* invocation, no longer "busy" if this it */

    DBGDevMode(("ExtDeviceMode() returning %d\n",rc));

    return (rc);
}

/****************************************************************************\
 *
 *  name: DeviceMode
 *
 *	 description:
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

int FAR PASCAL
DeviceMode(HANDLE hWnd, HANDLE hInst, LPSTR lpDevice, LPSTR lpPort) {

    return (ExtDeviceMode(hWnd,hInst,NULL,lpDevice,lpPort,NULL,NULL,
			  DM_PROMPT | DM_UPDATE) == IDOK);
}

/****************************************************************************\
 *
 *  name: MergeEnvironment
 *
 *	 description:
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL void
MergeEnvironment(LPDMDATA lpDM, LPDJDEVMODE lpDest, LPDJDEVMODE lpSrc)
{
    short pcap, value, res;
    long Fields = lpSrc->dm.dmFields;

    /* All the Laserjets and compatibiles allow portrait/landscape */

    if (Fields & DM_ORIENTATION)
	if ((value = lpSrc->dm.dmOrientation) == DMORIENT_PORTRAIT ||
	    value == DMORIENT_LANDSCAPE)
	    lpDest->dm.dmOrientation = value;

    /* Copies?	We can do that! */

    if (Fields & DM_COPIES)
	lpDest->dm.dmCopies = lpSrc->dm.dmCopies;

    /* PrintQuality?  No problem! */

    if (Fields & DM_PRINTQUALITY) {

	/* map dots per inch values to low/med/high */

	if ((value = lpSrc->dm.dmPrintQuality) >= 0) {
	    if (value <= 75)
		value = DMRES_LOW;
	    else if (value <= 150)
		value = DMRES_MEDIUM;
	    else
		value = DMRES_HIGH;
	}

	/* map low/med/high to resolution shift factor */

	switch (value) {
	    case DMRES_HIGH:	res = 0;		    break;
	    case DMRES_MEDIUM:	res = 1;		    break;
	    case DMRES_LOW:	res = 2;		    break;
	    case DMRES_DRAFT:	res = lpDest->prtResFac;    break;
	    default:		res = -1;		    break;
	}

	if (res != -1) {		/* assign values if valid */
	    lpDest->dm.dmPrintQuality = value;
	    lpDest->prtResFac = res;
	}
    }

    /* Duplex depends on the type of printer */

    if ((Fields & DM_DUPLEX) && (lpDest->dm.dmFields & DM_DUPLEX))
	if ((value = lpSrc->dm.dmDuplex) == DMDUP_SIMPLEX ||
	    value == DMDUP_VERTICAL || value == DMDUP_HORIZONTAL)
	    lpDest->dm.dmDuplex = value;

    /* The allowed range of paper sizes also depends of printer type */

    if (Fields & DM_PAPERSIZE) {
	value = lpSrc->dm.dmPaperSize;
	if (lpDM->paperbits[lpDest->paperInd] /* must look into & Paper2Bit(value)*/)
	    lpDest->dm.dmPaperSize = value;
    }

    /* Last, but not least, the source/tray/bin depends on the printer --
       BTW, the following code is similar to code in DeviceCapabilities() */

    if ((Fields & DM_DEFAULTSOURCE)&&(lpDest->dm.dmFields & DM_DEFAULTSOURCE)) {
	pcap = lpDest->prtCaps;
	value = lpSrc->dm.dmDefaultSource;
	if (value == DMBIN_UPPER ||
	    ((value == DMBIN_LOWER) && (pcap & LOTRAY))    ||
	    ((value == DMBIN_MANUAL) && !(pcap & NOMAN))   ||
	    ((value == DMBIN_AUTO) && (pcap & AUTOSELECT)) ||
	    ((value == DMBIN_ENVELOPE) && (pcap & ANYENVFEED)))
	    lpDest->dm.dmDefaultSource = value;
    }

#ifdef LOCAL_DEBUG
    DBMSG(("MergeEnvironment: merged DJDEVMODE follows:\n"));
    dumpDevMode(lpDest);
#endif

}


/****************************************************************************\
 *
 *  name: CheckDuplex
 *
 *	 description:
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL void CheckDuplex(LPDJDEVMODE lpDevmode) {

    if (lpDevmode->prtCaps & ANYDUPLEX) {
	if (!(lpDevmode->dm.dmFields & DM_DUPLEX)) {
	    lpDevmode->dm.dmFields |= DM_DUPLEX;
	    lpDevmode->dm.dmDuplex = DMDUP_SIMPLEX;
	}
    } else {
	lpDevmode->dm.dmFields &= ~(DM_DUPLEX);
	lpDevmode->dm.dmDuplex = 0;
    }
}


/****************************************************************************\
 *
 *  name:
 *
 *	 description:  Update the TRAYBOX combobox with paper sources
 *                supported by this printer.
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL short
UpdatePaperSource(HWND hDB, WORD prtCaps, short source, BOOL prevWasAuto,
		  WORD FAR *indList) {

    char buf[64];
    short i, comboInd, selectInd, strid, autoind, upperind;

    DBGpaper(("UpdatePaperSource(%d,%2x)\n",hDB,prtCaps));

    /*	Erase contents of combobox. */

    SendDlgItemMessage(hDB, TRAYBOX, CB_RESETCONTENT, 0, 0L);


    comboInd = 0;
    selectInd = -1;

    for (i = DMBIN_FIRST; i <= DMBIN_LAST; i++) {

	strid = 0;

	/* Map DMBIN_* value to string ID if printer supports it */

	switch (i) {
	    case DMBIN_UPPER:
		strid = IDS_UPPER;
		upperind = comboInd;
		break;

	    case DMBIN_LOWER:
		if (prtCaps & LOTRAY)
		    strid = IDS_LOWER;
		break;

	    case DMBIN_MANUAL:
		if (!(prtCaps & NOMAN))
		    strid = IDS_MANUAL;
		break;

	    case DMBIN_ENVELOPE:
		if (prtCaps & ANYENVFEED)
		    strid = IDS_ENVELOPE;
		break;

	    case DMBIN_AUTO:
		if (prtCaps & AUTOSELECT) {
		    strid = IDS_AUTO;
		    autoind = comboInd;
		}
		break;
	}

	if (strid && comboInd < MAX_PAPERSOURCES &&
	    LoadString(hLibInst,strid,buf,sizeof(buf))) {

	    /* keep list of paper sources sent to combobox */

	    indList[comboInd] = i;
	    if (i == source)		/* was this one already selected? */
		selectInd = comboInd;
	    comboInd++;

	    DBGpaper(("  adding %ls, comboInd=%d, i=%d\n",(LPSTR)buf,
		      comboInd,i));

	    SendDlgItemMessage(hDB, TRAYBOX, CB_INSERTSTRING,(WORD)-1,
			       (LONG)(LPSTR)buf);
	}
    }

    /* Pick a new bin if the last one selected is no longer supported */

    if (selectInd < 0)
	if (prtCaps & AUTOSELECT) {
	    source = DMBIN_AUTO;
	    selectInd = autoind;
	} else {
	    source = DMBIN_UPPER;
	    selectInd = upperind;
	}

    /* Pick autofeed if this printer supports if and last printer didn't and
       we would be using the upper tray (default) */

    if (!prevWasAuto && source == DMBIN_UPPER && (prtCaps & AUTOSELECT)) {
	source = DMBIN_AUTO;
	selectInd = autoind;
    }

    /* select desired paper size in combobox */

    SendDlgItemMessage(hDB, TRAYBOX, CB_SETCURSEL, selectInd, 0L);

    DBGpaper(("UpdatePaperSource: returning %d\n",source));

    return(source);
}



/****************************************************************************\
 *
 *  name: UpdatePaperSize
 *
 *	 description: Update the combobox with the paper sizes supported
 *				  by this printer.  Also, select LETTER by default if
 *                the currently selected paper isn't supported.
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL short UpdatePaperSize(HWND hDB, WORD bits, WORD paper, WORD FAR *indList) {

    char buf[64];
    WORD i, chkbit, comboInd, selectInd;

    DBGpaper(("UpdatePaperSize(%2x,%2x,%d,%lp)\n",hDB,bits,paper,indList));

    /*	Erase contents of combobox. */

    SendDlgItemMessage(hDB, SIZEBOX, CB_RESETCONTENT, 0, 0L);


    /*	Add paper size strings */

    comboInd = selectInd = 0;

    for (i = DMPAPER_FIRST; i <= DMPAPER_LAST; i++) {

	if (!(chkbit = Paper2Bit(i)))	    /* 0 if driver doesn't support */
	    continue;			    /*	 this paper size at all    */

	/* add to combobox if printer supports this size */

	if ((bits & chkbit) && comboInd < MAX_PAPERSIZES &&
	    LoadString(hLibInst,PaperBit2Str(chkbit),buf,sizeof(buf))) {

	    /* keep list of paper sizes sent to combobox */

	    indList[comboInd] = i;
	    if (i == paper)		/* was this one already selected? */
		selectInd = comboInd;
	    comboInd++;

	    DBGpaper(("   adding %ls, comboInd=%d, i=%d\n",(LPSTR)buf,
		      comboInd,i));

	    SendDlgItemMessage(hDB, SIZEBOX, CB_INSERTSTRING,(WORD)-1,
			       (LONG)(LPSTR)buf);

	} else	    /* assumes all printers support letter & letter is first */

	    if (paper == i)
		paper = DMPAPER_LETTER;
    }


    /*	Select item with matching size */

    SendDlgItemMessage(hDB, SIZEBOX, CB_SETCURSEL, selectInd, 0L);

    DBGpaper(("UpdatePaperSize: returning %d\n",paper));

    return (paper);
}



/****************************************************************************\
 *
 *  name: PaperBit2Str
 *
 *	 description: Map paper bits to name string.
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL short PaperBit2Str(short paper) {

    switch(paper) {

	case PAPERID_LETTER:	return IDS_LETTER;
	case PAPERID_LEGAL:	    return IDS_LEGAL;
	case PAPERID_LEDGER:	return IDS_LEDGER;
	case PAPERID_EXEC:	    return IDS_EXEC;
	case PAPERID_A3:	    return IDS_A3;
	case PAPERID_A4:	    return IDS_A4;
	case PAPERID_B5:	    return IDS_B5;
	case PAPERID_ENV:	    return IDS_ENVELOPE;
    }

    return IDS_LETTER;
}

/****************************************************************************\
 *
 *  name:
 *
 *	 description: Given an index of a cartridge from the lpDevmode, returns its position
 *  in the list box...
 *
 *	 return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

LOCAL short LBCartIndex(LPDMDATA lpDM, short ind)
    {
    short i;

    for (i=0; i < lpDM->totalCarts; i++)
	if (lpDM->CartStuff[i].iPCM==lpDM->CurEnv.cartIndex[ind])
            return i;
    return -1;
    }




/****************************************************************************\
 *
 *  name: SetOrientIcon
 *
 *	description: This function selects and displays the icon for 
 *               the orientation groupbox.
 *
 *	return value:
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

void NEAR PASCAL SetOrientIcon(HWND hDB, LPDJDEVMODE lpDevmode)
{
    LPSTR lpIconName;
    extern HANDLE hLibInst;

    // select the icon resource name
    lpIconName = (lpDevmode->dm.dmOrientation == DMORIENT_PORTRAIT) ?
	(LPSTR) "ICO_PORTRAIT": (LPSTR) "ICO_LANDSCAPE";

    // load the icon and display it in the dialog
    SetDlgItemText(hDB, IDPORTLAND,
	MAKEINTRESOURCE(LoadIcon(hLibInst, lpIconName)));

}	// SetOrientIcon()


/****************************************************************************\
 *
 *  name: DLLErrorMsg
 *
 *	description: Dump out 'wrong version of FINSTALL' error message to the user.
 *
 *	return value: None
 *
 *  globals:
 *
 *  called by:
 *
 *  history:
 *
\****************************************************************************/

#define BUF_LEN 64

static void DLLErrorMsg()
    {
    char	capbuf[BUF_LEN];
    char	textbuf[BUF_LEN];
    extern	HANDLE hLibInst;

    if (LoadString(hLibInst, ERROR_BASE+3, (LPSTR) capbuf, BUF_LEN))
	if(LoadString(hLibInst, ERROR_BASE+2, (LPSTR) textbuf, BUF_LEN))
	    MessageBox(NULL,textbuf,capbuf,MB_OK);
    }




