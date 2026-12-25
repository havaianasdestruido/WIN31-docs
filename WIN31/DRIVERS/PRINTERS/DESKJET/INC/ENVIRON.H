/*
 * $Revision:   1.4  $
 *
 *     $Date:   03 Oct 1989 16:46:24  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/environ.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/environ.h_v  $
 * 
 *    Rev 1.4   03 Oct 1989 16:46:24   steved
 * 
 * 	Changes to put cartridge fonts back in resource file as PCM files.
 * 
 *    Rev 1.3   29 Jul 1989 12:22:28   robinm
 * 
 * 	Changed definition of MakeEnvironmet to match new one
 * 
 *    Rev 1.2   17 Jul 1989  8:07:44   robinm
 * 
 * 	Added iPCM to CARTINFO structure and indpaperlist to PRTINFO structure
 * 
 *    Rev 1.1   07 Jul 1989  7:44:20   robinm
 * 
 * 	Changed DEVMODE to DJDEVMODE
 * 
 *    Rev 1.0   18 Feb 1989 15:04:04   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

void FAR PASCAL MakeEnvironment(LPDJDEVMODE, LPSTR, LPSTR, LPSTR);

#ifdef PRTCARTITEMS

#define DEV_NAME_LEN	42

typedef struct {			 
		char devname[DEV_NAME_LEN];
		short availmem;
		char realmem[20];
		short caps;
		short romind;
		short romcount;
		short maxpgsoft;
		short maxsoft;
		short numcart;
		short indlistbox;
		short indpaperlist;
	}PRTINFO;

typedef struct {			 
		char cartname[DEV_NAME_LEN];
		short iPCM;
		short cartind;
		short cartcount;
	}CARTINFO;

BOOL FAR PASCAL GetPrtItem(PRTINFO FAR *, short, HANDLE);

#if defined(CARTS_IN_RESOURCE)	/*--------------------------------------*/

BOOL FAR PASCAL GetCartItem(CARTINFO FAR *, short, HANDLE);

#endif	/*-- defined(CARTS_IN_RESOURCE) --------------------------------*/

#endif


