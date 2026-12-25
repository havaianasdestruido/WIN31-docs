/*************************************************************************
 *
 * DSUTEXT1.C  -  Panel definitions for Win Setup (1 of 2)
 * Mike Colee
 * Copyright (C) Microsoft, 1989-1990
 * March 9, 1989
 *
 * Major rework by User Ed 9/25/91
 * Major rework by User Ed January, 1992
 *
 * text definitions
 *
 * information: (if these rules are not followed this will have no
 * chance of working)
 *
 * WARNING: each table must have at least one 0,0,NULL, this is the
 * terminator
 *
 * Translation Suggestion:
 *
 * All that is needed to translate this program is to modify the
 * existing text tables unless more text must be added which overflows
 * lines. In this case lines can easily be added as long as the total
 * does not exceed the table size values noted in setup.h. When
 * adding a line just update the x,y coordinates and insert the line.
 * Since parent windows are always maximized they do not have to be
 * sized.
 *
 * Menu items and edit lines are not treated as normal text lines
 * as a result when updating these lines do not create more lines.
 * The menu items and edit lines both have room for growth so this
 * should not be a problem. Also, these lines can be placed in any x,y
 * coordinate so if other text grows these lines can be move down
 *
 * There is at least 30% of space available in all of these tables
 * for Internationalization.
 *
 * Read all the comments in this file
 *
 * Every character used in this program appears here in a
 * changeable form including the special markers, %, ., and $
 * described above
 *
 *************************************************************************/

/* WARNING: each table must end with 0,0,NULL. This is the terminator. */

#include <stdio.h>   /* for null def etc. */
#include "dsu_hdr.h" // standard header for DOS portion of setup

/* Now, define text that will appear in setup ...  */

#ifdef DEBUG

TEXTLINE AssertFailure[] = {

   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
               0123456789012345678901234567890123456789012345 */
  EL, ETOP+1, " Dossetup Assertion Failure !!",
  EL, ETOP+2, ".    %0",
  0,0,NULL
};

#endif

TEXTLINE VersionFailed[] = {

    EL,ETOP+1, "Windows does not run with the version of",
    EL,ETOP+2, "MS-DOS you have on your computer. Windows",
    EL,ETOP+3, "requires MS-DOS version 3.1 or later.",
    EL,ETOP+4, "",
    EL,ETOP+5, "You must quit Setup and upgrade the version",
    EL,ETOP+6, "of MS-DOS on your computer before setting up",
    EL,ETOP+7, "Windows.",
    EL,ETOP+8, "",
    EL,ETOP+9, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE Win286Only[] = {

    EL,ETOP+1, "386 enhanced mode does not support the display",
    EL,ETOP+2, "adapter installed in your computer. You can",
    EL,ETOP+3, "still run Windows in standard mode.",
    EL,ETOP+4, "",
    EL,ETOP+5, "   Press ENTER to continue Setup.",
    EL,ETOP+6, "   Press F3 to quit Setup.",
    0,0,NULL
};

//
// Clean install is impossible on some machines.
//

/*
                0123456789012345678901234567890123456789012345 */
TEXTLINE NoCleanInstall[] = {

    EL,ETOP+1, "Windows cannot be installed on this type",
    EL,ETOP+2, "of computer. You can only upgrade from",
    EL,ETOP+3, "version 3.0.",
    EL,ETOP+4, "",
    EL,ETOP+5, "",
    EL,ETOP+6, "Quit Setup, contact your hardware",
    EL,ETOP+7, "manufacturer for a copy of Windows 3.0",
    EL,ETOP+8, "and install it on your system. Then run ",
    EL,ETOP+9, "Setup for Windows 3.1 to update.",
    EL,ETOP+10, "",
    EL,ETOP+11, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE InfOpenfailure[] = {
// ???? error #.
//  PSS
/*
                0123456789012345678901234567890123456789012345 */
    EL,ETOP+1, ".Setup Error #%0",
    EL,ETOP+2, "",
    EL,ETOP+3, "Setup cannot open the file SETUP.INF. The",
    EL,ETOP+4, "file may be missing. Setup cannot continue.",
    EL,ETOP+5, "If you are installing Windows, write down",
    EL,ETOP+6, "the number of this message, and then call",
    EL,ETOP+7, "product support for assistance.",
    EL,ETOP+8 , "",
    EL,ETOP+9 , "If you are performing system maintenance,",
    EL,ETOP+10, "you can get a copy of the file from",
    EL,ETOP+11, "the Microsoft Windows 3.1 disk #1.",
    EL,ETOP+12, "",
    EL,ETOP+13, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE InfLoadFailure[] = {
// ???? error #.
//  PSS
/*
                0123456789012345678901234567890123456789012345 */
    EL,ETOP+1, ".Setup Error #%0",
    EL,ETOP+2, "",
    EL,ETOP+3, "Setup cannot continue because it cannot load",
    EL,ETOP+4, "the file SETUP.INF. Your system may have",
    EL,ETOP+5, "insufficent memory for Setup to continue.",
    EL,ETOP+6 ,"",
    EL,ETOP+7, "If you are installing Windows, write down",
    EL,ETOP+8, "the number of this message, and then call",
    EL,ETOP+9, "product support for assistance.",
    EL,ETOP+10,"",
    EL,ETOP+11,"If you are performing system maintenance,",
    EL,ETOP+12,"quit Setup, free some memory and then",
    EL,ETOP+13,"run Setup again.",
    EL,ETOP+14,"",
    EL,ETOP+15,"   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE OEMInfCopyFailed[] = {
/* Error screen, Maximum Error text width is 46 characters
   x,      y,  "string"
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup cannot copy the new OEMSETUP.INF file.",
    EL,ETOP+2, "This file must be copied for Setup to finish",
    EL,ETOP+3, "installing the new driver successfully. See",
    EL,ETOP+4, "your equipment manufacturer for a new copy of",
    EL,ETOP+5, "the driver file.",
    EL,ETOP+5, "",
    EL,ETOP+6, "You can continue Setup without installing",
    EL,ETOP+7, "the driver at this time and install the",
    EL,ETOP+8, "driver later by running the Setup from",
    EL,ETOP+9, "Windows.",
    EL,ETOP+10, "",
    EL,ETOP+11, "Or you can quit Setup, obtain the new driver",
    EL,ETOP+12, "file, and then run Setup again.",
    EL,ETOP+13, "  ",
    EL,ETOP+14, "   Press ENTER to continue Setup.",
    EL,ETOP+15, "   Press F3 to quit Setup.",
    0,0,NULL
};


TEXTLINE CopyNotComplete[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup has not finished copying Windows files",
    EL,ETOP+2, "to your network. If you quit Setup now, you",
    EL,ETOP+3, "will need to run it again later to place",
    EL,ETOP+4, "Windows files on the network.",
    EL,ETOP+5, "",
    EL,ETOP+6, "   Press ENTER to continue Setup.",
    EL,ETOP+7, "   Press F3 to quit Setup.",
    0,0,NULL
};

// Error screen, Maximum Error text width is 46 characters
//              0123456789012345678901234567890123456789012345
//
TEXTLINE SetupIniWriteProtect[] = {
// ???? error #
//  PSS
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup Error #SERR_003",
    EL,ETOP+2, "Setup is unable to make changes to the file",
    EL,ETOP+3, "SETUP.INI. Setup cannot continue.",
    EL,ETOP+4, "",
    EL,ETOP+5, "Check to see if the Microsoft Windows 3.1",
    EL,ETOP+6, "disk is write protected.",
    EL,ETOP+7, "",
    EL,ETOP+8, "   If so, remove write protection. Then ",
    EL,ETOP+9, "    press ENTER to continue Setup.",
    EL,ETOP+10, "",
    EL,ETOP+11, "If the disk is not write-protected, some other",
    EL,ETOP+12, "problem exists. Write down the number of this",
    EL,ETOP+13, "message, and then call product support",
    EL,ETOP+14, "for assistance.",
    EL,ETOP+15, "",
    EL,ETOP+16, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE CantModifyShellDll[] = {

/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup is unable to personalize your files.",
    EL,ETOP+2, "Your user name and company name will not be",
    EL,ETOP+3, "recorded on your Windows system if you",
    EL,ETOP+4, "continue Setup now. To record this",
    EL,ETOP+5, "information, quit Setup, delete the files in",
    EL,ETOP+6, "your personal Windows directory, and then run",
    EL,ETOP+7, "Setup again.",
    EL,ETOP+8, "",
    EL,ETOP+9, "   Press ENTER to continue Setup.",
    EL,ETOP+10, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE CorruptInf[] = {
// ???? error #
//  PSS
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, ".Setup Error #%0",
    EL,ETOP+2, "",
    EL,ETOP+3, "The file SETUP.INF is damaged and Setup",
    EL,ETOP+4, "cannot locate information needed to",
    EL,ETOP+5, "complete this procedure.",
    EL,ETOP+6, "",
    EL,ETOP+7, "If you are installing Windows, write down the",
    EL,ETOP+8, "number of this message, and then call",
    EL,ETOP+9, "product support for assistance.",
    EL,ETOP+10, "",
    EL,ETOP+11, "If you are performing system maintenance, you",
    EL,ETOP+12, "can get a copy of the file from the Microsoft",
    EL,ETOP+13, "Windows 3.1 disk #1.",
    EL,ETOP+14, "",
    EL,ETOP+15, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE DiskError[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, ".Problem with disk drive %0:",
    EL,ETOP+2, "",
    EL,ETOP+3, "Please check to see that the disk is",
    EL,ETOP+4, "properly inserted in the drive and that",
    EL,ETOP+5, "the drive door is closed.",
    EL,ETOP+6, "",
    EL,ETOP+7, "   Press ENTER to continue Setup.",
    0,0,NULL
};

TEXTLINE WDCtrlFatalError[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup has encountered a serious problem while",
    EL,ETOP+2, "identifying the type of disk on your machine.",
    EL,ETOP+3, "To correct this problem, you need to restart",
    EL,ETOP+4, "your computer.",
    EL,ETOP+5, "",
    EL,ETOP+6, "After restarting, run Setup again by typing",
    EL,ETOP+7, "setup /i, to skip automatic hardware",
    EL,ETOP+8, "detection. Note that you will need to choose",
    EL,ETOP+9, "Custom Setup so you can specify your",
    EL,ETOP+10, "hardware.",
    EL,ETOP+11, "",
    EL,ETOP+12, "   Press CTRL+ALT+DEL now to restart",
    EL,ETOP+13, "    your computer.",
    0,0,NULL
};

TEXTLINE WDCtrlBadSoftwareError[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup has encountered incompatible software",
    EL,ETOP+2, "while identifying the type of disk on your",
    EL,ETOP+3, "system. To correct this problem, you need to",
    EL,ETOP+4, "restart your computer.",
    EL,ETOP+5, "",
    EL,ETOP+6, "After restarting, run Setup again by typing",
    EL,ETOP+7, "setup /i, to skip automatic hardware",
    EL,ETOP+8, "detection. Note that you will need to choose",
    EL,ETOP+9, "Custom Setup so you can specify your",
    EL,ETOP+10, "hardware.",
    EL,ETOP+11, "",
    EL,ETOP+12, "   Press CTRL+ALT+DEL now to restart",
    EL,ETOP+13, "    your computer.",
    0,0,NULL
};


TEXTLINE NetError[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, ".Network error reading drive %1:",
    EL,ETOP+2, "",
    EL,ETOP+3, "Your connection to this network drive has",
    EL,ETOP+4, "failed, or the network server is busy.",
    EL,ETOP+5, "",
    EL,ETOP+6, "   Press ENTER to try copying the file again.",
    EL,ETOP+7, "   Press F3 to quit Setup now. Then try to",
    EL,ETOP+8, "    connect later.",
    0,0,NULL
};

TEXTLINE StrallocFailed[] = {
/* Error screen, Maximum Error text width is 46 characters
   x,      y,  "string"
                0123456789012345678901234567890123456789012345 */
    EL,ETOP+1, "Your system does not have sufficient memory",
    EL,ETOP+2, "available to complete Setup.",
    EL,ETOP+3, "",
    EL,ETOP+4, "You need to quit Setup, quit unnecessary",
    EL,ETOP+5, "programs to free some memory, and then run",
    EL,ETOP+6, "Setup again. (Be sure to remove any",
    EL,ETOP+7, "memory-resident programs from memory.)",
    EL,ETOP+8, "",
    EL,ETOP+9, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE DiskWriteError[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, ".Setup is unable to write to drive %0",
    EL,ETOP+2, "and cannot finish setting up Windows.",
    EL,ETOP+3, "",
    EL,ETOP+4, "See your hardware service representative for",
    EL,ETOP+5, "assistance with your disk drive.",
    EL,ETOP+6, "",
    EL,ETOP+7, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE OldQEMMWarning[] = {
/* Error screen, Maximum Error text width is 46 characters
    x,     y,  "string"
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "The version of QEMM.SYS that you are running",
    EL,ETOP+2, "is incompatible with enhanced mode Windows.",
    EL,ETOP+3, "You will need to upgrade QEMM.SYS to run",
    EL,ETOP+4, "enhanced mode Windows.",
    EL,ETOP+5, "",
    EL,ETOP+6, "   Press ENTER to continue Setup.",
    EL,ETOP+7, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE OldQMAXWarning[] = {
/* Error screen, Maximum Error text width is 46 characters
    x,     y,  "string"
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "The version of 386MAX.SYS/BLUEMAX.SYS that",
    EL,ETOP+2, "you are running is incompatible with enhanced",
    EL,ETOP+3, "mode Windows.  You will need to upgrade",
    EL,ETOP+4, "386MAX.SYS/BLUEMAX.SYS in order to run",
    EL,ETOP+5, "enhanced mode Windows.",
    EL,ETOP+6, "",
    EL,ETOP+7, "   Press ENTER to continue Setup.",
    EL,ETOP+8, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE InvalidWinMatic[] = {
/* Error screen, Maximum Error text width is 46 characters
    x,     y,  "string"
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "The system settings file you have specified",
    EL,ETOP+2, "for Automated Setup is empty or invalid.",
    EL,ETOP+3, "To continue, you must use interactive Setup.",
    EL,ETOP+4, "Do you want to continue Setup?",
    EL,ETOP+5, "",
    EL,ETOP+6, "   Press ENTER to continue Setup.",
    EL,ETOP+7, "   Press F3 to quit Setup.",
    0,0,NULL
};


TEXTLINE InvalidResurrection[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "You are trying to use Setup to do system",
    EL,ETOP+2, "maintenance, however, Windows is not set",
    EL,ETOP+3, "up on your system.",
    EL,ETOP+4, "",
    EL,ETOP+5, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE InvalidDest[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "",
    EL,ETOP+2, "You cannot install Windows 3.1 in the same",
    EL,ETOP+3, "directory as the one from which you are",
    EL,ETOP+4, "running the Setup program.",
    EL,ETOP+5, "",
    EL,ETOP+6, "You need to specify another directory or",
    EL,ETOP+7, "quit Setup and then run Setup from a",
    EL,ETOP+8, "different directory.",
    EL,ETOP+9, "",
    EL,ETOP+10, "   Press ENTER to specify another directory",
    EL,ETOP+11, "    and continue Setup.",
    EL,ETOP+12, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE WindowsRunning[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "You are attempting to run Setup from within",
    EL,ETOP+2, "Windows. You need to quit Windows, and then",
    EL,ETOP+3, "run Setup from the MS-DOS command prompt.",
    EL,ETOP+4, "",
    EL,ETOP+5, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE OS2Running[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "You are attempting to set up Windows 3.1 from",
    EL,ETOP+2, "an OS/2 DOS session; however, Windows cannot",
    EL,ETOP+3, "be set up from within OS/2. Before setting",
    EL,ETOP+4, "up Windows, you need to start MS-DOS. Then",
    EL,ETOP+5, "run Windows Setup from the MS-DOS",
    EL,ETOP+6, "command prompt.",
    EL,ETOP+7, "",
    EL,ETOP+8, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE FreeSpaceFailure[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Your system does not have enough available",
    EL,ETOP+2, "disk space to set up Windows. Windows requires",
    EL,ETOP+3, ".a minimum of %0 bytes of disk space.",
    EL,ETOP+4, "",
    EL,ETOP+5, "You can specify a directory on another drive",
    EL,ETOP+6, "if you have one with the required space.",
    EL,ETOP+7, "",
    EL,ETOP+8, "Or you can quit Setup, delete files from the",
    EL,ETOP+9, "current drive, and then run Setup again.",
    EL,ETOP+10, "",
    EL,ETOP+11, "   Press ENTER to specify a drive or",
    EL,ETOP+12, "    directory.",
    EL,ETOP+13, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE CopyErrMsg[] = {
// ???? error #
//  PSS
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup Error #S000",
    EL,ETOP+2, "",
    EL,ETOP+3, ".Setup could not find the file %0,",
    EL,ETOP+4, "which is needed to set up Windows.",
    EL,ETOP+5, "Setup cannot continue.",
    EL,ETOP+6, "",
    EL,ETOP+7, "For assistance, write down the number of",
    EL,ETOP+8, "this message, and then call product support.",
    EL,ETOP+9, "",
    EL,ETOP+10, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE WinComErr[] = {
// ???? error #
//  PSS
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, ".Setup Error #%0",
    EL,ETOP+2, "",
    EL,ETOP+3, "Setup cannot create the file WIN.COM, which",
    EL,ETOP+4, "it needs to set up Windows. Setup cannot",
    EL,ETOP+5, "continue.",
    EL,ETOP+6, "",
    EL,ETOP+7, "For assistance, write down the number of",
    EL,ETOP+8, "this message, and then call product support.",
    EL,ETOP+9, "",
    EL,ETOP+10, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE WinComReadOnlyErr[] = {
// ???? error #
//  PSS
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup needs to create a new version of the",
    EL,ETOP+2, "file WIN.COM, but a read-only version of this",
    EL,ETOP+3, "file already exists in your Windows directory.",
    EL,ETOP+4, "",
    EL,ETOP+5, "You will need to quit Setup and remove the",
    EL,ETOP+6, "read-only attribute from WIN.COM.",
    EL,ETOP+7, "Then run Setup again.",
    EL,ETOP+8, "",
    EL,ETOP+9,"   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE WriteErrMsg[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Your system has run out of disk space while",
    EL,ETOP+2, "copying the file or can not write to file",
    EL,ETOP+3, ". %1",
    EL,ETOP+4, "",
    EL,ETOP+5, "Quit Setup and delete files from the current",
    EL,ETOP+6, "drive. Then run Setup again.",
    EL,ETOP+7, "",
    EL,ETOP+8, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE ErrAccessDenied[] = {
// ???? error #
//  PSS
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, ".Setup Error #%0",
    EL,ETOP+2, "",
    EL,ETOP+3, "Setup either cannot open or cannot create the",
    EL,ETOP+4, ".file %1, which is needed to",
    EL,ETOP+5, "set up Windows. Setup cannot continue.",
    EL,ETOP+6, "",
    EL,ETOP+7, "The file may be in use by another application.",
    EL,ETOP+8, "",
    EL,ETOP+9, "You need to quit Setup, and then quit the",
    EL,ETOP+10, "application that is using the file. Then run",
    EL,ETOP+11, "Setup again. If the problem persists, write",
    EL,ETOP+12, "down the number of this message, and then call",
    EL,ETOP+13, "product support for assistance.",
    EL,ETOP+14, "",
    EL,ETOP+15, "   Press F3 to quit Setup.",
    0,0,NULL
};

/*
 * 8/27/91 -- Message on hold pending changes in Setup. -- per MarcW
 */

TEXTLINE UnknownErrMsg[] = {
/*?????? This needs another string insertion point for the error # */

    EL,ETOP+1, ".Setup Error #%0",
    EL,ETOP+2, "",
    EL,ETOP+3, "Setup is unable to copy the file",
    EL,ETOP+4, ".%1.",
    EL,ETOP+5, "",
    EL,ETOP+6, "For assistance, write down the number of",
    EL,ETOP+7, "this message, and then call product support.",
    EL,ETOP+8, "",
    EL,ETOP+9, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE ErrDestReadOnly[] = {
/*
                0123456789012345678901234567890123456789012345 */
    EL,ETOP+1, "Setup is unable to copy the file",
    EL,ETOP+2, ". %1 ",
    EL,ETOP+3, "This file already exists in the destination",
    EL,ETOP+4, "directory and is marked as read-only.",
    EL,ETOP+5, "",
    EL,ETOP+6, "You must remove the read-only attributes from",
    EL,ETOP+7, "all the files in your Windows directory in",
    EL,ETOP+8, "order to successfully complete Windows Setup.",
    EL,ETOP+9, "",
    EL,ETOP+10, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE MakeDirFailed[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup is unable to create the specified",
    EL,ETOP+2, "directory on the specified drive.",
    EL,ETOP+3, "",
    EL,ETOP+4, "   Press ENTER to type a different path and",
    EL,ETOP+5, "    continue Setup.",
    0,0,NULL
};

TEXTLINE UpgradeFailed[] = {
// ???????? Andy - Pls check "Note"
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup is unable to upgrade your previous",
    EL,ETOP+2, "version of Windows. To set up Windows version",
    EL,ETOP+3, "3.1, you will need to specify a different",
    EL,ETOP+4, "directory. Setup will leave your previous",
    EL,ETOP+5, "version of Windows on your system.",
    EL,ETOP+6, "",
    EL,ETOP+7, "   Press ENTER to type a new path and",
    EL,ETOP+8, "    continue Setup.",
    EL,ETOP+9, "",
    EL,ETOP+10, "Note: If you keep both Windows versions, make",
    EL,ETOP+11, "sure that only version 3.1 is listed in the",
    EL,ETOP+12, "PATH in your AUTOEXEC.BAT file. Running old",
    EL,ETOP+13, "Windows system files from version 3.1 can",
    EL,ETOP+14, "cause problems.",
    0,0,NULL
};
TEXTLINE No2xUpgrade[] = {
/*
                0123456789012345678901234567890123456789012345 */
    EL,ETOP+1, "Setup is unable to upgrade Windows version 2.X",
    EL,ETOP+2, "To set up Windows version 3.1, you will need",
    EL,ETOP+3, "to specify a different directory. Setup will",
    EL,ETOP+4, "leave your previous version of Windows on your",
    EL,ETOP+5, "system.",
    EL,ETOP+6, "",
    EL,ETOP+7, "   Press ENTER to type a new path and",
    EL,ETOP+8, "    continue Setup.",
    EL,ETOP+9, "",
    EL,ETOP+10, "Note: If you keep both Windows versions, make",
    EL,ETOP+11, "sure only version 3.1 is in the PATH in your",
    EL,ETOP+12, "AUTOEXEC.BAT file. Running Windows system",
    EL,ETOP+13, "files from old versions can cause problems.",
    EL,ETOP+14, "Also, you will need to set up your",
    EL,ETOP+15, "applications again from version 3.1.",
    0,0,NULL
};


TEXTLINE UpdProblems[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Your system does not have enough memory",
    EL,ETOP+2, "available to upgrade your previous version",
    EL,ETOP+3, "of Windows.",
    EL,ETOP+4, "",
    EL,ETOP+5, "You need to quit Setup, quit unnecessary",
    EL,ETOP+6, "programs, and then run Setup again. (Be sure",
    EL,ETOP+7, "to remove any memory-resident programs from",
    EL,ETOP+8, "memory.)",
    EL,ETOP+9, "",
    EL,ETOP+10, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE WindowsNotInstalled[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Windows version 3.1 is not completely set up",
    EL,ETOP+2, "on your system. If you quit Setup now, you",
    EL,ETOP+3, "will need to run Setup again to set up",
    EL,ETOP+4, "Windows.",
    EL,ETOP+5, "",
    EL,ETOP+6, "   Press ENTER to continue Setup.",
    EL,ETOP+7, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE OemInfNotFound[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup cannot find the file OEMSETUP.INF at",
    EL,ETOP+2, "the location specified.",
    EL,ETOP+3, "",
    EL,ETOP+4, "   Press ENTER to specify a different",
    EL,ETOP+5, "    location and continue Setup.",
    EL,ETOP+6, "",
    EL,ETOP+7, "   If you need to locate OEMSETUP.INF,",
    EL,ETOP+8, "    press F3 to quit Setup. After you have",
    EL,ETOP+9, "    found the file, run Setup again.",
    0,0,NULL
};

TEXTLINE MaintExit[] = {

/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "You have not completed the changes to your",
    EL,ETOP+2, "Windows system configuration. If you quit",
    EL,ETOP+3, "Setup now, the changes you have made to your",
    EL,ETOP+4, "system configuration will be lost.",
    EL,ETOP+5, "",
    EL,ETOP+6, "   Press ENTER to continue Setup.",
    EL,ETOP+7, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE SysIniErr[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1,  ".Setup Error #%0",
    EL,ETOP+2,  "Your system does not have enough memory",
    EL,ETOP+3,  "available to make changes to the Windows",
    EL,ETOP+4,  "configuration file, SYSTEM.INI. This may be",
    EL,ETOP+5,  "due to one or both of the following reasons:",
    EL,ETOP+6,  "",
    EL,ETOP+7,  "  Your system does not have the minimum",
    EL,ETOP+8,  "   conventional memory required to set up",
    EL,ETOP+9,  "   Windows. (See your Setup documentation for",
    EL,ETOP+10, "   memory requirements.)",
    EL,ETOP+11, "",
    EL,ETOP+12, "  Your SYSTEM.INI file is unusually large",
    EL,ETOP+13, "   (above 32K).",
    EL,ETOP+14, "",
    EL,ETOP+15, "Setup cannot continue. You must quit Setup,",
    EL,ETOP+16, "free up some memory, then run Setup again.",
    0,0,NULL
};


TEXTLINE SysIniReadOnlyErr[] = {
// ???? error #
//  PSS
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup is unable to make changes to the Windows",
    EL,ETOP+2, ".configuration file %0 because this",
    EL,ETOP+3, "file is marked with the read-only attribute.",
    EL,ETOP+4, "",
    EL,ETOP+5, "You must remove the read-only attribute from",
    EL,ETOP+6, ".%0 in order to successfully complete",
    EL,ETOP+7, "Windows Setup or Windows Setup maintenance",
    EL,ETOP+8, "changes.",
    EL,ETOP+9, "",
    EL,ETOP+10,"   Press F3 to quit Setup.",
    0,0,NULL
};


TEXTLINE ReadSetupInfFail[] = {
// ???? error #
//  PSS
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup Error #S000",
    EL,ETOP+2, "",
    EL,ETOP+3, "Setup cannot read the file SETUP.INF, and",
    EL,ETOP+4, "cannot continue.",
    EL,ETOP+5, "",
    EL,ETOP+6, "For assistance, write down the number of this",
    EL,ETOP+7, "message, and then call product support.",
    EL,ETOP+8, "",
    EL,ETOP+9, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE LowDiskMemory[] = {

/* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"There is not enough available space on your hard disk(s) to set up all",
    LEFTINFOMARG,5,".Windows components. Windows requires %0 bytes on one drive",
    LEFTINFOMARG,6,"for full Setup. You can quit Setup, free space on a hard disk, and",
    LEFTINFOMARG,7,"then run Setup again.",
    LEFTINFOMARG,9,"Or you can have Setup perform a partial setup of Windows, since",
    LEFTINFOMARG,10,".drive %1 does have space for the minimum Windows components.",
    LEFTINFOMARG,11,"After completing partial setup, you can use Windows, but the following",
    LEFTINFOMARG,12,"optional components will not be set up:",
    LEFTINFOMARG,14,". %2",
    LEFTINFOMARG,15,". %3",
    LEFTINFOMARG,16,". %4",
    LEFTINFOMARG,17,". %5",
    LEFTINFOMARG,18,". %6",
    LEFTINFOMARG,19,"   To continue with this partial setup, press C.",
    LEFTINFOMARG,20,"   Press ENTER to quit Setup.",
    0,0,NULL
};

TEXTLINE LowDiskMemoryShort[] = {

  /* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"There is not enough available space on your hard disk(s) to set up all",
    LEFTINFOMARG,5,".Windows components. Windows requires %0 bytes on one drive",
    LEFTINFOMARG,6,"for full Setup. You can quit Setup, free space on a hard disk, and",
    LEFTINFOMARG,7,"then run Setup again.",
    LEFTINFOMARG,9,"Or you can have Setup perform a partial setup of Windows, since",
    LEFTINFOMARG,10,".drive %1 does have space for the minimum Windows components.",
    LEFTINFOMARG,11,"After completing partial setup, you can use Windows, but without",
    LEFTINFOMARG,12,"certain optional components. (During partial setup, you can select",
    LEFTINFOMARG,13,"the components you don't want to set up.)",
    LEFTINFOMARG,15,"   To continue with this partial setup, press C.",
    LEFTINFOMARG,16,"   Press ENTER to quit Setup.",
    0,0,NULL
};

TEXTLINE DoDeadTSR[] = {
// ?????? Andy verify
/*
 * 8/9/91 -- These two "tsr" screens have been rewritten per NolaD. I made
 * a couple of minor wording changes to correct grammar and punctuation, and
 * to tell the user to "restart your system."
 */

  /* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"   1         2         3         4         5         6         7
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"Setup has found the programs listed below on your system. When Setup",
    LEFTINFOMARG,5,"or Windows runs with some versions of these programs, your system may",
    LEFTINFOMARG,6,"fail. It is recommended that you quit Setup now and look in the",
    LEFTINFOMARG,7,"file SETUP.TXT for information about using these programs with Setup",
    LEFTINFOMARG,8,"or Windows. Then run Setup again.",
    LEFTINFOMARG,9,"",
    LEFTINFOMARG,10,"Note: SETUP.TXT is a text file located on disk 1 of your Windows",
    LEFTINFOMARG,11,"disk set. If you need information about accessing SETUP.TXT, see",
    LEFTINFOMARG,12,"Troubleshooting in your Windows documentation.",
    LEFTINFOMARG,13,"",
    LEFTINFOMARG,14,".%0",
    LEFTINFOMARG,15,".%1",
    LEFTINFOMARG,16,".%2",
    LEFTINFOMARG,17,".%3",
    LEFTINFOMARG,18,".%4",
    LEFTINFOMARG,19,".%5",
    LEFTINFOMARG,20,".%6",
    LEFTINFOMARG,21,".%7",
    LEFTINFOMARG,22,"   Press ENTER or F3 to quit Setup.",
    LEFTINFOMARG,23,"   Press C to continue Setup.",
    0,0,NULL
};

TEXTLINE DoDangerTSR[] = {
// ?????? Andy verify
  /* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"Setup has found the programs listed below on your system. When Setup",
    LEFTINFOMARG,5,"or Windows runs with some versions of these programs, your system may",
    LEFTINFOMARG,6,"encounter problems. It is recommended that you quit Setup now and",
    LEFTINFOMARG,7,"look in the file SETUP.TXT for information about using these",
    LEFTINFOMARG,8,"programs with Setup or Windows. Then run Setup again.",
    LEFTINFOMARG,9,"",
    LEFTINFOMARG,10,"Note: SETUP.TXT is a text file located on disk 1 of your Windows",
    LEFTINFOMARG,11,"disk set. If you need information about accessing SETUP.TXT, see",
    LEFTINFOMARG,12,"Troubleshooting in your Windows documentation.",
    LEFTINFOMARG,13,"",
    LEFTINFOMARG,14,".%0",
    LEFTINFOMARG,15,".%1",
    LEFTINFOMARG,16,".%2",
    LEFTINFOMARG,17,".%3",
    LEFTINFOMARG,18,".%4",
    LEFTINFOMARG,19,".%5",
    LEFTINFOMARG,20,".%6",
    LEFTINFOMARG,21,".%7",
    LEFTINFOMARG,22,"   Press ENTER or F3 to quit Setup.",
    LEFTINFOMARG,23,"   Press C to continue Setup.",
    0,0,NULL
};


TEXTLINE BootingWin[] = {
  /* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"Please wait while Setup loads Windows. When Windows appears,",
    LEFTINFOMARG,5,"you can continue setting up your system.",
    LEFTINFOMARG,6,"",
    LEFTINFOMARG,7,"If Windows does not start, see Troubleshooting in your Windows",
    LEFTINFOMARG,8,"documentation, and then run Setup again.",
    LEFTINFOMARG,9,"",
    0,0,NULL
};
