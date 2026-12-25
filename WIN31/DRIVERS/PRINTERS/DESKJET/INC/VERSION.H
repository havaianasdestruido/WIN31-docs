/*
 * $Revision:   1.13  $
 *
 *     $Date:   13 Jan 1990 18:05:56  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/version.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/version.h_v  $
 * 
 *    Rev 1.13   13 Jan 1990 18:05:56   steved
 * 
 * 	Changed to A.03.00.
 * 
 *    Rev 1.12   05 Dec 1989 16:22:54   steved
 * 
 * 	Changed version to QA.03.07.
 * 
 *    Rev 1.11   08 Nov 1989 15:02:08   steved
 * 
 * 	Changed version from X.03.05 to QA.03.06.
 * 
 *    Rev 1.10   06 Oct 1989  8:41:16   steved
 * 
 * 	New version X.03.05 to reflect change to DialogFn to update cartridge
 * 	box when softfont memory is changed.
 * 
 *    Rev 1.9   05 Oct 1989 14:41:00   robinm
 * 
 * 	Locked new version
 * 
 * 
 *    Rev 1.8   27 Sep 1989 10:06:34   robinm
 * 
 * 	New Revision
 * 
 *    Rev 1.7   19 Sep 1989 10:37:36   robinm
 * 
 * 	Made version X.03.02
 * 
 *    Rev 1.6   08 Sep 1989 10:06:16   steved
 * 
 * 	Changed version from X.03.00 to X.03.01.
 * 
 *    Rev 1.5   16 Aug 1989 16:46:18   steved
 * 
 * 	Changed version to X.03.00.
 * 
 *    Rev 1.4   29 Jul 1989 12:17:44   robinm
 * 
 * 	Added VNUMint definition
 * 
 *    Rev 1.3   07 Jul 1989  8:36:24   robinm
 * 
 * 	Corrected endif directive from last revision
 * 
 *    Rev 1.2   07 Jul 1989  8:12:02   robinm
 * 
 * 	Added windows 3.0 version control
 * 
 *    Rev 1.1   13 Jun 1989 10:04:18   steved
 * 
 * 	Updated version from QA.02.00 to A.02.00.
 * 
 *    Rev 1.0   18 Feb 1989 15:35:28   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

#define VERSION_ENABLED

#define VNUMint (0x330)
#ifdef DEBUG
	#define VNUM "DEBUG A.03.01"
#else
	#define VNUM "A.03.01"
#endif

