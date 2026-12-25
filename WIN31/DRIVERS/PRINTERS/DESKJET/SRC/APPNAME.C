/*
 *      File:   appname.c
 *
 *              MakeAppName
 *
 *              Build the application name that heads up the section for the printer
 *              driver in the win.ini file.  This proc is in its own file so it may
 *              be duplicated in modules that use it (prevents swapping in files just
 *              to get a simple utility).
 *
 *              lpAppName should be atleast 64 chars long.
 *
 * $Revision:   1.3  $
 *
 *     $Date:   07 Nov 1989 10:49:28  $
 *
 *   $Author:   robinm  $
 *
 *  $Logfile:   V:/deskjet/src/vcs/appname.c_v  $
 *
 *      $Log:   V:/deskjet/src/vcs/appname.c_v  $
 * 
 *    Rev 1.3   07 Nov 1989 10:49:28   robinm
 * 
 * 	Code no longer exist in this file
 * 
 *    Rev 1.2   05 Sep 1989 16:45:12   robinm
 * 
 * 	Deleted all source code from compilation
 * 
 *    Rev 1.1   17 Jul 1989  7:56:26   robinm
 * 
 * 	Added #ifdef's to be used later
 * 
 *    Rev 1.0   18 Feb 1989 17:48:16   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

