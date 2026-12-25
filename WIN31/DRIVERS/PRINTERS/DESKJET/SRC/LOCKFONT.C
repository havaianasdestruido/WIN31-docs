/*
 *      File:   lockfont.c
 *
 *              This module contains a short routine for locking down the fontSummary
 *              data structure -- it should be included in modules that need to use
 *              it.  Including it removes the chance that windows will thrash in a new
 *              module just to execute this (very small) utility.
 *
 *              lockFontSummary
 *
 *              Lock down the fontSummary data structure.
 *
 * $Revision:   1.1  $
 *
 *     $Date:   28 Sep 1989 11:05:28  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/lockfont.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/lockfont.c_v  $
 * 
 *    Rev 1.1   28 Sep 1989 11:05:28   steved
 * 
 * 	Cleaned up debug messages.
 * 
 *    Rev 1.0   18 Feb 1989 18:13:54   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

#ifdef DEBUG
	#undef LOCKFONT_DEBUG
#endif

#ifdef LOCKFONT_DEBUG
	#define DBGlockfont(msg)    DBMSG(msg)
#else
	#define DBGlockfont(msg)    /*null*/
#endif


static LPFONTSUMMARYHDR lockFontSummary(LPDEVICE);
static LPFONTSUMMARYHDR lockFontSummary(lpDevice)
	LPDEVICE lpDevice;
	{
	if (lpDevice->epLPFntSum)
		return ((LPFONTSUMMARYHDR)lpDevice->epLPFntSum);

	if (lpDevice->epHFntSum)
		{
		lpDevice->epLPFntSum = GlobalLock(lpDevice->epHFntSum);
		}

	#ifdef DEBUG
	if (!lpDevice->epLPFntSum)
		{
		DBGlockfont(("***FAILED TO LOCK FONTSUMMARY: epHFntSum=%d\n",
			(HANDLE)lpDevice->epHFntSum));
		}
	#endif

	return ((LPFONTSUMMARYHDR)lpDevice->epLPFntSum);
	}


/*	unlockFontSummary
 *
 *	Unlock the fontSummary struct.
 */
static void unlockFontSummary(LPDEVICE);
static void unlockFontSummary(lpDevice)
	LPDEVICE lpDevice;
	{
	if (lpDevice->epLPFntSum && lpDevice->epHFntSum)
		{
		GlobalUnlock(lpDevice->epHFntSum);
		lpDevice->epLPFntSum = 0L;
		}
	#ifdef DEBUG
	else
		{
		DBGlockfont(("   unlockFontSummary(): fontSummary already unlocked, lp=%lp, h=%d\n",
			lpDevice->epLPFntSum, (HANDLE)lpDevice->epHFntSum));
		}
	#endif
	}
