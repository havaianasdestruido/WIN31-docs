/*
 *      File:   message.c
 *
 *              Dump out an error message to the user.
 *
 * $Revision:   1.1  $
 *
 *     $Date:   06 Nov 1989 17:09:42  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/message.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/message.c_v  $
 * 
 *    Rev 1.1   06 Nov 1989 17:09:42   steved
 * 
 * 	Changed references to lpDevice->ephMd to hLibInst.
 * 
 *    Rev 1.0   18 Feb 1989 18:19:14   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */


#define BUF_LEN 64

static void ErrorMsg(LPDEVICE, WORD);
static void ErrorMsg(lpDevice, wID)
	LPDEVICE lpDevice;
	WORD wID;
	{
	char	capbuf[BUF_LEN];
	char 	textbuf[BUF_LEN];
	extern	HANDLE hLibInst;

	LoadString(hLibInst, ERROR_BASE, (LPSTR) capbuf, BUF_LEN);
	LoadString(hLibInst, wID, (LPSTR) textbuf, BUF_LEN); 
	MessageBox(NULL,textbuf,capbuf,MB_OK);
	}


/*	WarningMsg
 *
 *	Dump out a warning message.
 */
static void WarningMsg(LPDEVICE, WORD);
static void WarningMsg(lpDevice, wID)
	LPDEVICE lpDevice;
	WORD wID;
	{
	char	capbuf[BUF_LEN];
	char 	textbuf[BUF_LEN];
	extern	HANDLE hLibInst;

	LoadString(hLibInst, WARNING_BASE, (LPSTR) capbuf, BUF_LEN);
	LoadString(hLibInst, wID, (LPSTR) textbuf, BUF_LEN); 
	MessageBox(NULL,textbuf,capbuf,MB_OK);
	}


