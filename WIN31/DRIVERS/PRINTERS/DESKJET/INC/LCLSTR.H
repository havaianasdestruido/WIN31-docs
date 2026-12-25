/*
 *  lclstr.h
 *
 *  Copyright (C) 1988,1989 Aldus Corporation, Microsoft Corporation,
 *  Hewlett-Packard Company.  All rights reserved.  Company confidential.
 *
 *
 * $Revision:   1.1  $
 *
 *     $Date:   12 Aug 1989  9:42:26  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/lclstr.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/lclstr.h_v  $
 * 
 *    Rev 1.1   12 Aug 1989  9:42:26   steved
 * 
 * 	Added PVCS keywords and reformatted.
 * 
 *  Common, multiple use strings.
 *
 *  Fri 13-Jan-1989  09:30:12	 -by-	Jim Mathews   [jimmat]
 *
 *	Initial version.  Created to reduce the number of redundant strings
 *	in the local data segment.  Now there will only be one copy of
 *	the version # string, the module name string, etc. whereas before
 *	there were multiple copies.
 *
 *   1-25-89	jimmat	Removed FINSTALL specific strings.
 *   1-30-89	jimmat	Added FontInstaller string.
 *   2-20-89	jimmat	Added ModuleNameStr.
 */

extern char VNumStr[];          /* driver version # */
extern char NullStr[];          /* "" */
extern char PclStr[];           /* "DJ"   */
extern char ModuleNameStr[];    /* "HPPCL" */
extern char FontInstallerStr[]; /* name of Font Installer DLL */
