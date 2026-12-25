/*************************************************************************
 *
 * DSUTEXT2.C  -  Panel definitions for Win Setup (2 of 2)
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

TEXTLINE Welcome[] = {

/*
 * Note to developer: We need to be sure that the F1 connection is made
 * to the new Help screens (end of this file) on Setup methods.
 */

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

#ifndef WINBALL
    LEFTINFOMARG,4,"^Welcome to Setup.",
    LEFTINFOMARG,6,".The Setup program for %0 prepares Windows",
    LEFTINFOMARG,7,"to run on your computer.",
    LEFTINFOMARG,9,"   To learn more about Windows Setup before continuing, press F1.",
    LEFTINFOMARG,11,"   To set up Windows now, press ENTER.",
    LEFTINFOMARG,13,"   To quit Setup without installing Windows, press F3.",
#else
    LEFTINFOMARG,4,"^Welcome to Winball Setup.",
    LEFTINFOMARG,6,".The Setup program for %0 prepares Winball",
    LEFTINFOMARG,7,"to run on your computer.",
    LEFTINFOMARG,9,"   To learn more about Winball Setup before continuing, press F1.",
    LEFTINFOMARG,11,"   To set up Winball now, press ENTER.",
    LEFTINFOMARG,13,"   To quit Setup without installing Winball, press F3.",
#endif
    0,0,NULL
};


TEXTLINE NetAdminWelcome[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"^Welcome to Setup.",
    LEFTINFOMARG,6,".The Setup program for %0 will copy Windows files to your",
    LEFTINFOMARG,7,"network. Individual workstations can then set up personalized versions",
    LEFTINFOMARG,8,"of Windows. If you want additional information and instructions about",
    LEFTINFOMARG,9,"a screen or option, press the Help key, F1.",
    LEFTINFOMARG,11,"   To learn more about Windows Setup before continuing, press F1.",
    LEFTINFOMARG,13,"   To copy Windows files to your network, press ENTER.",
    LEFTINFOMARG,15,"   To quit Setup without copying Windows files, press F3.",
    0,0,NULL
};

TEXTLINE DoWeOverWriteMaint[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,".This driver for %0 is already installed on your system.",
    LEFTINFOMARG,5,"You can continue to use the existing driver or you can replace",
    LEFTINFOMARG,6,"it with the driver you have chosen.",
    LEFTINFOMARG,8,"Currently installed driver:",
    LEFTINFOMARG,9,".Driver        : %3",
    LEFTINFOMARG,10,".File name     : %2",
    LEFTINFOMARG,11,".File version  : %1",
    LEFTINFOMARG,12,".File size     : %4",
    LEFTINFOMARG,13,".File date     : %5",
    LEFTINFOMARG,14,"   To keep your currently installed driver, press ENTER.",
    LEFTINFOMARG,15,"   To replace the currently installed driver, press ESC.",

    0,0,NULL
};

TEXTLINE DoWeOverWriteUpgrade[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"Setup has detected the following conflict(s) between the version of",
    LEFTINFOMARG,5,".%0 currently on your system and the version that Setup is",
    LEFTINFOMARG,6,"attempting to copy. You can choose to use the currently installed",
    LEFTINFOMARG,7,"file or replace it with the file Setup is trying to copy:",
    LEFTINFOMARG,8," ",
    LEFTINFOMARG,9,".%1",
    LEFTINFOMARG,10,".%2",
    LEFTINFOMARG,11,".%3",
    LEFTINFOMARG,12,".%4",
    LEFTINFOMARG,13,"",
    LEFTINFOMARG,14,".%5",
    LEFTINFOMARG,15,".%6",
    LEFTINFOMARG,16,".%7",
    LEFTINFOMARG,17,".%8",
    LEFTINFOMARG,18,".%9",
    LEFTINFOMARG,19," ",
    LEFTINFOMARG,20," ",
    LEFTINFOMARG,21,"  To keep your currently installed driver file, press ENTER.",
    LEFTINFOMARG,22,"  To replace the currently installed driver file, press ESC.",
    0,0,NULL
};

TEXTLINE GetNetDirectory[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"Type the full path of the network directory you want the Windows files",
    LEFTINFOMARG,5,"copied to. If this directory does not exist, Setup will attempt to",
    LEFTINFOMARG,6,"create it. If the directory exists, be sure permissions are set to",
    LEFTINFOMARG,7,"allow Setup access to the directory (remove any read-only attributes).",
    LEFTINFOMARG,9,"$  [                                                              ]",
    LEFTINFOMARG,11,"   When the directory is correctly named, press ENTER to continue",
    LEFTINFOMARG,12,"    Setup.",
    0,0,NULL
};

TEXTLINE NetUserInfo1[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"Please type your full name (or your group name) and the name of your",
    LEFTINFOMARG,5,"company. These names are used by Windows to identify your data files.",
    LEFTINFOMARG,7,"$User (or Group) Name: [                             ]",
    LEFTINFOMARG,11,"   After typing the names, press ENTER to continue Setup.",
    0,0,NULL
};

TEXTLINE NetUserInfo2[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,9,"$        Company Name: [                             ]",
    0,0,NULL
};


TEXTLINE UserInfoVerify1[] = {
/*
                     0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG, 4,"Please verify your full name (or your group name) and the name of your",
    LEFTINFOMARG, 5,"company. Once you verify these names and move to the next screen,",
    LEFTINFOMARG, 6,"the names cannot be changed",
    LEFTINFOMARG, 8,"   To change one or both, press ESC, and then type the new name(s).",
    LEFTINFOMARG,10,"User (or Group) Name:",
    LEFTINFOMARG,12,"        Company Name:",
    LEFTINFOMARG,14,"   When both names are correct, press ENTER to continue Setup.",
    0,0,NULL
};


TEXTLINE UserInfoVerify2[] = {

  LEFTINFOMARG,10, ".                      %0",
  LEFTINFOMARG,12, ".                      %1",
  0,0,NULL
};

TEXTLINE NetCopyingFiles[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"^Network Administrator Setup",
    LEFTINFOMARG,6,"Setup is copying files from your Windows 3.1 disks to your specified",
    LEFTINFOMARG,7,"network Windows directory.",
    LEFTINFOMARG,9,".Currently copying files from '%0'",
    LEFTINFOMARG,10,"",
    LEFTINFOMARG,11,"   To quit Setup at any time, press F3.",
  0,0,NULL
};

TEXTLINE NetVerifyingDisk[] = {

/* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

  LEFTINFOMARG,
  DISKVERIFYLINE, ".Verifying: '%0' ...",
  0,0,NULL
};

TEXTLINE NetAdminComplete[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"^Network Administrator Setup",
    LEFTINFOMARG,6,"Windows 3.1 files have been copied to the network directory. Your",
    LEFTINFOMARG,7,"network now contains all the files necessary to set up Windows on",
    LEFTINFOMARG,8,"network workstations.  To set up Windows on a workstation, connect",
    LEFTINFOMARG,9,"to the network shared directory, and then type setup or setup /n.",
    LEFTINFOMARG,11,"   Press any key to return to the MS-DOS command prompt.",
    0,0,NULL
};

TEXTLINE WaitPersonalization[] = {
  /* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

  LEFTINFOMARG, 4, "^Network Administrator Setup",
  LEFTINFOMARG, 6, "Please wait while Setup personalizes your Windows files...",
  0,0,NULL
};

TEXTLINE WaitForCopy[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
    LEFTINFOMARG,4,"Please wait while Setup copies files to your hard disk.",
    LEFTINFOMARG,6,"   To quit Setup without installing Windows, press F3.",
    LEFTINFOMARG,8,"For more information on setting up and using Windows version 3.1,",
    LEFTINFOMARG,9,"see your Windows documentation.",
    0,0,NULL
};


TEXTLINE WaitForDetect[] = {

/* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"Please wait while Setup checks your system for configuration",
    LEFTINFOMARG,5,"information.",
    0,0,NULL
};

TEXTLINE WaitForSearch[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
    LEFTINFOMARG,4,"Please wait while Setup checks your hard disk for a previous version",
    LEFTINFOMARG,5,"of Windows.",
    0,0,NULL
};

TEXTLINE WaitForMaint[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"Please wait while Setup makes the requested changes to your Windows",
    LEFTINFOMARG,5,"system configuration.",
    LEFTINFOMARG,7,"   To quit Setup without completing these changes, press F3.",
    0,0,NULL
};

TEXTLINE SystemInformation[] = {

/* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

  LEFTINFOMARG, 4, "Setup has determined that your system includes the following hardware",
  LEFTINFOMARG, 5, "and software components. If your computer or network appears on the",
  LEFTINFOMARG, 6, "Hardware Compatibility List with an asterisk, press F1 for Help.",
  LEFTINFOMARG, 8, "~    Computer:        @",
  LEFTINFOMARG, 9, "~    Display:         @",
  LEFTINFOMARG,10, "~    Mouse:           @",
  LEFTINFOMARG,11, "~    Keyboard:        @",
  LEFTINFOMARG,12, "~    Keyboard Layout: @",
  LEFTINFOMARG,13, "~    Language:        @",
  LEFTINFOMARG,14, "~    Network:         @",
  LEFTINFOMARG,16, "~    No Changes:      @",
  LEFTINFOMARG,18, "If all the items in the list are correct, press ENTER to indicate",
  LEFTINFOMARG,19, "\"No Changes.\" If you want to change any item in the list, press the",
  LEFTINFOMARG,20, "UP or DOWN ARROW key to move the highlight to the item you want to",
  LEFTINFOMARG,21, "change. Then press ENTER to see alternatives for that item.",
  0,0,NULL

};

TEXTLINE Install_Type_Choice[] = {

/* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

  LEFTINFOMARG, 4, "Windows provides two Setup methods:",
  LEFTINFOMARG, 6, "^Express Setup (Recommended)",
  LEFTINFOMARG, 7, "Express Setup relies on Setup to make decisions,",
  LEFTINFOMARG, 8, "so setting up Windows is quick and easy.",
  LEFTINFOMARG,10, "   To use Express Setup, press ENTER.",
  LEFTINFOMARG,13, "^Custom Setup",
  LEFTINFOMARG,14, "Custom Setup is for experienced computer users who",
  LEFTINFOMARG,15, "want to control how Windows is set up. To use this Setup method,",
  LEFTINFOMARG,16, "you should know how to use a mouse with Windows.",
  LEFTINFOMARG,18, "   To use Custom Setup, press C.",
  LEFTINFOMARG,20, "For details about both Setup methods, press F1.",
  0,0,NULL
};

TEXTLINE Device_Choice[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,".You have asked to change the type of %0 to be installed.",
    LEFTINFOMARG,6,".  To select a %0 from the following list",
    LEFTINFOMARG,8,"    1) Press the UP or DOWN ARROW key to move the highlight to the",
    LEFTINFOMARG,9,"       item.",
    LEFTINFOMARG,10,"    2) Press ENTER.",
    LEFTINFOMARG,12,"  To return to the System Information screen without changing your",
    LEFTINFOMARG,13,".    %0 type, press ESC.",
    LEFTINFOMARG,15,"ÚÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ¿",
    LEFTINFOMARG,16,"~³ @³",
    LEFTINFOMARG,17,"~³ @³",
    LEFTINFOMARG,18,"~³ @³",
    LEFTINFOMARG,19,"~³ @³",
    LEFTINFOMARG,20,"~³ @³",
    LEFTINFOMARG,21,"~³ @³",
    LEFTINFOMARG,22,"ÀÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÙ",
    0,0,NULL
};



TEXTLINE Net_Computer_Choice[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,".You have asked to change the type of %0 to be installed. The",
    LEFTINFOMARG,5,".following list also includes %1 that require special handling.",
    LEFTINFOMARG,6,"(They appear on the Hardware Compatibility List with an asterisk,",
    LEFTINFOMARG,7,"because they are not 100% compatible with Windows version 3.1.). If",
    LEFTINFOMARG,8,".your %0 is not listed, accept Setup's original selection.",
    LEFTINFOMARG,10,".  To select the %0 you want from the following list",
    LEFTINFOMARG,11,"    1) Press UP or DOWN ARROW key to move the highlight to the item.",
    LEFTINFOMARG,12,"    2) Press ENTER.",
    LEFTINFOMARG,13,"  To return to the System Information screen without",
    LEFTINFOMARG,14,".    changing your %0 type, press ESC.",
    LEFTINFOMARG,16,"ÚÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ¿",
    LEFTINFOMARG,17,"~³ @³",
    LEFTINFOMARG,18,"~³ @³",
    LEFTINFOMARG,19,"~³ @³",
    LEFTINFOMARG,20,"~³ @³",
    LEFTINFOMARG,21,"~³ @³",
    LEFTINFOMARG,22,"ÀÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÙ",
    0,0,NULL
};

TEXTLINE OEMDriverChoice[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,".You have chosen to install a %0 provided by a hardware",
    LEFTINFOMARG,5,"manufacturer.",
    LEFTINFOMARG,7,".   To select the %0 you want from the following list",
    LEFTINFOMARG,8,"    1) Press the UP or DOWN ARROW key to move the highlight",
    LEFTINFOMARG,9,"       to the item.",
    LEFTINFOMARG,10,"    2) Press ENTER.",
    LEFTINFOMARG,12,"   To return to the System Information screen without changing",
    LEFTINFOMARG,13,".    your %0 type, press ESC.",
    LEFTINFOMARG,15,"ÚÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ¿",
    LEFTINFOMARG,16,"~³ @³",
    LEFTINFOMARG,17,"~³ @³",
    LEFTINFOMARG,18,"~³ @³",
    LEFTINFOMARG,19,"~³ @³",
    LEFTINFOMARG,20,"~³ @³",
    LEFTINFOMARG,21,"~³ @³",
    LEFTINFOMARG,22,"ÀÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÙ",
  0,0,NULL
};


TEXTLINE MaintScreen[] = {

  /* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

  LEFTINFOMARG, 3, "If your computer or network appears on the Hardware Compatibility List",
  LEFTINFOMARG, 4, "with an asterisk next to it, press F1 before continuing.",
  LEFTINFOMARG, 6, "^System Information",
  LEFTINFOMARG, 7, "~   Computer:         @",
  LEFTINFOMARG, 8, "~   Display:          @",
  LEFTINFOMARG, 9, "~   Mouse:            @",
  LEFTINFOMARG,10, "~   Keyboard:         @",
  LEFTINFOMARG,11, "~   Keyboard Layout:  @",
  LEFTINFOMARG,12, "~   Language:         @",
  LEFTINFOMARG,13, "~   Codepage:         @",
  LEFTINFOMARG,14, "~   Network:          @",
  LEFTINFOMARG,16, "~   Complete Changes: @",
  LEFTINFOMARG,18, "To change a system setting, press the UP or DOWN ARROW key to",
  LEFTINFOMARG,19, "move the highlight to the setting you want to change. Then press",
  LEFTINFOMARG,20, "ENTER to see alternatives for that item. When you have finished",
  LEFTINFOMARG,21, "changing your settings, select the \"Complete Changes\" option",
  LEFTINFOMARG,22, "to quit Setup.",
  0,0,NULL
};


TEXTLINE UpdInstallationPath[] = {

  /* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
   LEFTINFOMARG,4,"Setup has found a previous version of Microsoft Windows on your hard",
   LEFTINFOMARG,5,"disk in the path shown below. It is recommended that you upgrade this",
   LEFTINFOMARG,6,"previous version to Windows version 3.1.",
   LEFTINFOMARG,8,"    To upgrade, press ENTER.",
   LEFTINFOMARG,10,"If necessary, you can keep your older version of Windows and add",
   LEFTINFOMARG,11,"Windows version 3.1 to your system. Press the BACKSPACE key to erase",
   LEFTINFOMARG,12,"the path shown, and then type a new path for version 3.1.",
   LEFTINFOMARG,14,"   When the correct path for Windows 3.1 is shown below, press ENTER.",
   LEFTINFOMARG,16,"$ [                                                         ]",
   LEFTINFOMARG,18,"Note: if you set up Windows version 3.1 in a new directory instead of",
   LEFTINFOMARG,19,"upgrading, you will not maintain any of your desktop settings or any",
   LEFTINFOMARG,20,"Program Manager groups and icons you set up. Also, you must make sure",
   LEFTINFOMARG,21,"that only version 3.1 is listed in PATH in your AUTOEXEC.BAT file.",
   0,0,NULL
};


TEXTLINE OldWinDest[] = {
   /*
                   0123456789012345678901234567890123456789012345678901234567890123456789 */
   LEFTINFOMARG,4,"You have told Setup to upgrade your previous version of Windows to",
   LEFTINFOMARG,5,"Windows version 3.1. Please verify this is what you want to do.",
   LEFTINFOMARG,7,"   To have Setup perform an upgrade (recommended), press ENTER. (For",
   LEFTINFOMARG,8,"    information about the benefits/effects of upgrading, press F1.)",
   LEFTINFOMARG,10,"   To keep your previous version of Windows and add Windows",
   LEFTINFOMARG,11,"    version 3.1 to your system, press ESC.",
   LEFTINFOMARG,13,"Note: If keeping both versions, PATH in your AUTOEXEC.BAT file should",
   LEFTINFOMARG,14,"list only version 3.1, to avoid running older Windows system files",
   LEFTINFOMARG,15,"with 3.1. Also, any applications already set up for use with Windows",
   LEFTINFOMARG,16,"must be set up again from version 3.1.",
   0,0,NULL
};


TEXTLINE DiffLanguage[] = {
   /*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
   LEFTINFOMARG, 4,"Setup has found a previous version of Windows in the directory where",
   LEFTINFOMARG, 5,"you planned to set up Windows version 3.1. This version of Windows is",
   LEFTINFOMARG, 6,"in a different language.",
   LEFTINFOMARG, 8,"   To upgrade your previous version of Windows to version 3.1",
   LEFTINFOMARG, 9,"    (recommended), press ENTER to continue Setup. Because the ",
   LEFTINFOMARG,10,"     previous version is in another language, some information, such ",
   LEFTINFOMARG,11,"     as third party device driver selections, may not be preserved.",
   LEFTINFOMARG,13,"    To keep your previous version of Windows and add Windows ",
   LEFTINFOMARG,14,"     version 3.1 to your system (not recommended), press ESC.",
   LEFTINFOMARG,16,"Note: if you set up Windows version 3.1 in a new directory instead of",
   LEFTINFOMARG,17,"upgrading, you will not maintain any of your desktop settings or any",
   LEFTINFOMARG,18,"Program Manager groups and icons you set up. Also, you must make sure",
   LEFTINFOMARG,19,"that only version 3.1 is listed in PATH in your AUTOEXEC.BAT file.",
   0,0,NULL
   };


TEXTLINE GetInstallationPath[] = {
   /*
                   0123456789012345678901234567890123456789012345678901234567890123456789 */

   LEFTINFOMARG,4,"Setup is ready to set up Windows version 3.1 in the following",
   LEFTINFOMARG,5,"directory, which it will create on your hard disk:",
   LEFTINFOMARG,7,"$  [                                                              ]",
   LEFTINFOMARG,9,"   If this is where you want to set up Windows 3.1, press ENTER to",
   LEFTINFOMARG,10,"    continue Setup.",
   LEFTINFOMARG,12,"   To set up Windows in a different directory and/or drive",
   LEFTINFOMARG,14,"    1) Use the BACKSPACE key to delete the path shown above.",
   LEFTINFOMARG,15,"    2) Type a new path for the directory where you want Windows files",
   LEFTINFOMARG,16,"       to be stored.",
   LEFTINFOMARG,17,"    3) Press ENTER to continue Setup.",
   0,0,NULL
   };

TEXTLINE WriteConfig[] = {
/* ??????? This is weird - verify */
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,"The new display driver you have chosen will require changes to your",
    LEFTINFOMARG,5,"CONFIG.SYS file. You can choose whether or not you want Setup to make",
    LEFTINFOMARG,6,"these changes for you. If you choose not to have Setup change your",
    LEFTINFOMARG,7,"CONFIG.SYS, you will need to make the changes later in order to",
    LEFTINFOMARG,8,"install the driver.",
    LEFTINFOMARG,10,"~1.) @",
    LEFTINFOMARG,11,"~2.) @",
    LEFTINFOMARG,12,"~3.) @",
    LEFTINFOMARG,14,"   Press the UP or DOWN ARROW key to move the highlight to the option",
    LEFTINFOMARG,15,"    you want. Then press ENTER.",
    0,0,NULL
};

TEXTLINE PromptDisk[] = {

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,".Please insert the %0.",
    LEFTINFOMARG,6,"If the files from this disk are located on a different drive and/or",
    LEFTINFOMARG,7,"directory, type the path where the files can be found.",
    LEFTINFOMARG,9,"$  [                                                              ]",
    0,0,NULL
};

TEXTLINE PromptDiskExpress[] = {

/*                   1         2         3         4         5         6
           0123456789012345678901234567890123456789012345678901234567890123456789 */

    -1, 7,"Please insert the disk labeled",
    -1, 9,".^%0",
    -1,11,".into Drive %1:",
    -1,14,"   Press Enter when ready.",
    0,0,NULL
};

TEXTLINE PromptOEMDisk[] = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTINFOMARG,4,".Please insert the %0 disk provided by the",
    LEFTINFOMARG,5,"hardware manufacturer.",
    LEFTINFOMARG,7,"If the files from this disk are located on a different drive and/or",
    LEFTINFOMARG,8,"directory, type the path where the files can be found.",
    LEFTINFOMARG,10,"$ [                                                              ]",
    0,0,NULL
};


TEXTLINE FailedToOpenBootLog[] = {
   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
              "0123456789012345678901234567890123456789012345" */
  EL, ETOP+1, "Setup is unable to open BOOTLOG.TXT to",
  EL, ETOP+2, "determine why the previous setup of Microsoft",
  EL, ETOP+3, "Windows version 3.1 failed.",
  EL, ETOP+4, "",
  EL, ETOP+5, "   Press ENTER to continue Setup.",
  0,  0,      NULL
};

TEXTLINE CorruptBootLog[] = {
   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
              "0123456789012345678901234567890123456789012345" */
  EL, ETOP+1, "The BOOTLOG.TXT file is corrupt. Setup is",
  EL, ETOP+2, "unable to determine why the previous setup of",
  EL, ETOP+3, "Microsoft Windows version 3.1 failed.",
  EL, ETOP+4, "",
  EL, ETOP+5, "   Press ENTER to continue Setup.",
  0,  0,      NULL
};

TEXTLINE StoppedDuringWinSetup[] = {
   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
              "0123456789012345678901234567890123456789012345" */

  EL, ETOP+1, "The previous setup failed to successfully",
  EL, ETOP+2, "finish setting up Microsoft Windows",
  EL, ETOP+3, "version 3.1 because Setup did not finish",
  EL, ETOP+4, "copying all of the necessary files.",
  EL, ETOP+5, "",
  EL, ETOP+6, "   Press ENTER to continue Setup.",
  0,  0,      NULL
};

TEXTLINE LoadFailure[] = {
   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
              "0123456789012345678901234567890123456789012345" */
  EL, ETOP+1, "The previous setup failed to successfully",
  EL, ETOP+2, "finish setting up Microsoft Windows",
  EL, ETOP+3, "version 3.1. It appears that Windows could",
  EL, ETOP+4, "not start because it could not load the",
  EL, ETOP+5, ".file %0.",
  EL, ETOP+6, "",
  EL, ETOP+7, "It is recommended that you continue Setup. If",
  EL, ETOP+8, "this problem persists, your system may have a",
  EL, ETOP+9, "hardware or system configuration problem.",
  EL, ETOP+10, "",
  EL, ETOP+11, "   Press ENTER to continue Setup.",
  0,  0,      NULL
};

TEXTLINE InitFailure[] = {
   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
              "0123456789012345678901234567890123456789012345" */
  EL, ETOP+1, "The previous setup failed to successfully",
  EL, ETOP+2, "finish setting up Microsoft Windows",
  EL, ETOP+3, "version 3.1. It appears that Windows could",
  EL, ETOP+4, "not start because a necessary component did",
  EL, ETOP+5, "not finish initializing properly. Please make",
  EL, ETOP+6, "sure your system is compatible with this",
  EL, ETOP+7, ".component: %0.",
  EL, ETOP+8, "",
  EL, ETOP+9, "   Press ENTER to continue Setup.",
  0,  0,      NULL
};


TEXTLINE CorruptInfVer[] = {
   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
               0123456789012345678901234567890123456789012345 */
  EL, ETOP+1, "The version of the SETUP.INF file on your",
  EL, ETOP+2, "system is not valid for use with this version",
  EL, ETOP+3, "of SETUP.EXE. If you continue, Windows may",
  EL, ETOP+4, "not run properly. It is recommended that you",
  EL, ETOP+5, "quit Setup and then copy SETUP.INF from",
  EL, ETOP+6, "Windows 3.1 disk #1 to your Windows",
  EL, ETOP+7, "SYSTEM directory.",
  EL, ETOP+8, "",
  EL, ETOP+9, "   Press ENTER to continue Setup",
  EL, ETOP+10, "",
  EL, ETOP+11, "   Press F3 to quit setup now.",
  0,0,NULL
};

TEXTLINE CorruptOEMInf[] = {
   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
               0123456789012345678901234567890123456789012345 */
  EL, ETOP+1, "OEMSETUP.INF file is corrupt. SETUP is unable",
  EL, ETOP+2, "to locate necessary information for installing",
  EL, ETOP+3, "the driver type you have selected.",
  0,0,NULL
};

TEXTLINE EmptyOEMInf[] = {
   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
               0123456789012345678901234567890123456789012345 */
  EL, ETOP+1, "SETUP can not locate any files for the driver",
  EL, ETOP+2, "type you have selected.",
  EL, ETOP+3, "",
  EL, ETOP+4, "Select another driver type or use another disk",
  EL, ETOP+5, "provided by hardware manufacturer.",
  0,0,NULL
};

TEXTLINE ChangeDirFailed[] = {
   /* Error screen, Maximum Error text width is 46 characters
    x,     y, "string"
               0123456789012345678901234567890123456789012345 */
  EL, ETOP+1, "Setup is unable to change to the directory of",
  EL, ETOP+2, "the failed Windows installation.",
  EL, ETOP+3, "",
  EL, ETOP+4, "   Press F3 to quit setup now.",
  0,0,NULL
};

TEXTLINE ZombiePrompt[] = {
/* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
 *            x,  y, "string"
 *                   "0123456789012345678901234567890123456789012345678901234567890123456789"
 */
   LEFTINFOMARG,  4, "Setup has detected a failed Microsoft Windows 3.1 installation in the",
   LEFTINFOMARG,  5, ".%0 directory.",

   LEFTINFOMARG,  7, "It is recommended that you try to recover this Microsoft Windows 3.1",
   LEFTINFOMARG,  8, "installation now in order to retain previous settings.",

   LEFTINFOMARG, 10, "To have Setup try to recover this Microsoft Windows 3.1 installation",
   LEFTINFOMARG, 11, "now, press ENTER.",

   LEFTINFOMARG, 13, "To continue Setup without trying to recover this Microsoft Windows 3.1",
   LEFTINFOMARG, 14, "installation, press N.",
              0,  0, NULL
};

TEXTLINE OEMInfOpenFailure[] = {
/* Error screen, Maximum Error text width is 46 characters
   x,      y,  "string"
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, ".Setup is having trouble opening %0,",
    EL,ETOP+2, "which is a copy of an OEMSETUP.INF file.",
    EL,ETOP+3, "Setup uses this file to set up a driver",
    EL,ETOP+4, "driver provided by your hardware manufacturer.",
    EL,ETOP+5, "",
    EL,ETOP+6, "You can quit Setup and delete the file, and",
    EL,ETOP+7, "then run Setup again. Or you can continue",
    EL,ETOP+8, "Setup and choose OTHER when changing your",
    EL,ETOP+9, "system configuration to install a new copy",
    EL,ETOP+10,"of the driver file.",
    EL,ETOP+11,"",
    EL,ETOP+12,"   Press ENTER to continue Setup.",
    EL,ETOP+13,"",
    EL,ETOP+14,"   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE NoMatchingDesc[] = {
/* Error screen, Maximum Error text width is 46 characters
   x,      y,  "string"
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup cannot locate the display information",
    EL,ETOP+2, "in SETUP.INF or OEMSETUP.INF that it needs to",
    EL,ETOP+3, "determine which fonts to install. You may",
    EL,ETOP+4, "fix this problem by reinstalling your",
    EL,ETOP+5, "display driver.",
    EL,ETOP+6, "",
    EL,ETOP+7, "If you continue now instead, Setup will",
    EL,ETOP+8, "replace the fonts on your system with the",
    EL,ETOP+9, "fonts supplied with Windows.",
    EL,ETOP+10,"",
    EL,ETOP+11,"   Press ENTER to continue Setup.",
    EL,ETOP+12,"",
    EL,ETOP+13,"   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE CodepageMismatch[] = {
  /* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

  LEFTINFOMARG, 4, "The codepage in use by MS-DOS and the codepage selected for Windows",
  LEFTINFOMARG, 5, "do not match:",
  LEFTINFOMARG, 6, "",
  LEFTINFOMARG, 7, ".     MS-DOS codepage:   %0",
  LEFTINFOMARG, 8, ".     Windows codepage:  %1",
  LEFTINFOMARG, 9, "",
  LEFTINFOMARG,10, "If the codepages remain mismatched, some characters will be",
  LEFTINFOMARG,11, "displayed incorrectly and sorting operations may not work.",
  LEFTINFOMARG,12, "",
  LEFTINFOMARG,13, "   Press ENTER to return to the previous screen and make changes.",
  LEFTINFOMARG,14, "",
  LEFTINFOMARG,15, "   Press F3 to finish making the selected changes and quit Setup.",
  LEFTINFOMARG,16, "",
  LEFTINFOMARG,17, "   Press F1 for help.",
  0,0,NULL
};

TEXTLINE Codepage_Choice_Screen[] = {
  /* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                     0123456789012345678901234567890123456789012345678901234567890123456789 */

  LEFTINFOMARG, 4, ".You have asked to change the %0 that will be used when",
  LEFTINFOMARG, 5, "running a non-Windows application in a window. For more information,",
  LEFTINFOMARG, 6, "press F1.",
  LEFTINFOMARG, 7, ".Select a %0 from the following list:",
  LEFTINFOMARG, 8, "ÚÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ¿",
  LEFTINFOMARG, 9, "~³ @³",
  LEFTINFOMARG,10, "~³ @³",
  LEFTINFOMARG,11, "~³ @³",
  LEFTINFOMARG,12, "~³ @³",
  LEFTINFOMARG,13, "~³ @³",
  LEFTINFOMARG,14, "ÀÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÙ",
  LEFTINFOMARG,17, ".To select a %0 from the list, press the UP or DOWN ARROW key to",
  LEFTINFOMARG,18, "move the highlight to the item you want to select. Then press ENTER.",
  LEFTINFOMARG,20, "If you want to return to the System Information screen without",
  LEFTINFOMARG,21, ".changing your %0 type, press ESC.",
  0,0,NULL
};

TEXTLINE NetworkIncompatible[] = {

   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
               0123456789012345678901234567890123456789012345 */
  EL, ETOP+1, "The network software on your system is not",
  EL, ETOP+2, "fully compatible with Windows version 3.1.",
  EL, ETOP+3, "Windows will install, but some Windows",
  EL, ETOP+4, "features will not work correctly.",
  EL, ETOP+5, "",
  EL, ETOP+6, "After completing Setup, see NETWORKS.WRI for",
  EL, ETOP+7, "important information about using Windows with",
  EL, ETOP+8, "your network. (Use Windows Write to view",
  EL, ETOP+9,"NETWORKS.WRI.)",
  EL, ETOP+10,"",
  EL, ETOP+11,"  Press ENTER to continue Setup.",
  0,0,NULL
};

TEXTLINE NetworkUpgrade[] = {
/*
		     0123456789012345678901234567890123456789012345678901234567890123456789 */
    LEFTINFOMARG, 4,"The network software on your system will work correctly with Windows",
    LEFTINFOMARG, 5,"version 3.1. However, your network vendor has new software available",
    LEFTINFOMARG, 6,"that contains Windows 3.1 enhancements and additional network",
    LEFTINFOMARG, 7,"functionality.",
    LEFTINFOMARG, 8,"",
    LEFTINFOMARG, 9,"After completing Setup, see NETWORKS.WRI for instructions on how to",
    LEFTINFOMARG,10,"obtain and install the new software, and for other information about",
    LEFTINFOMARG,11,"using Windows with your network. (Use Windows Write to view",
    LEFTINFOMARG,12,"NETWORKS.WRI.)",
    LEFTINFOMARG,13,"",
    LEFTINFOMARG,14,"   Press ENTER to continue Setup.",
    0,0,NULL
};

TEXTLINE WinNetUpgrade[] = {
/*
		     0123456789012345678901234567890123456789012345678901234567890123456789 */
    LEFTINFOMARG, 4,"The version of network software on your system will work with",
    LEFTINFOMARG, 5,"Windows version 3.1; however, there are known problems which you",
    LEFTINFOMARG, 6,"might encounter. Your network vendor may have an upgraded version",
    LEFTINFOMARG, 7,"of network software, designed to correct these problems and",
    LEFTINFOMARG, 8,"take full advantage of Windows 3.1 features.",
    LEFTINFOMARG, 9,"",
    LEFTINFOMARG,10,"If you have network setup disks containing these enhancements, you",
    LEFTINFOMARG,11,"can install them by choosing Windows Custom Setup. In the System",
    LEFTINFOMARG,12,"Information screen, choose Network, and then choose Other from",
    LEFTINFOMARG,13,"the end of the list.",
    LEFTINFOMARG,14,"",
    LEFTINFOMARG,15,"After completing Setup, see NETWORKS.WRI for important information",
    LEFTINFOMARG,16,"about using Windows with your network. (Use Windows Write to view",
    LEFTINFOMARG,17,"NETWORKS.WRI.)",
    LEFTINFOMARG,18,"",
    LEFTINFOMARG,19,"   Press ENTER to continue Setup.",
    0,0,NULL
};

TEXTLINE IncompatibleXMS[] = {

   /* Error screen, Maximum Error text width is 46 characters
    x,     y, "string"
               0123456789012345678901234567890123456789012345 */
  EL, ETOP+1, "The XMS driver you have on your system is not",
  EL, ETOP+2, "compatible with Windows.  You must remove it",
  EL, ETOP+3, "before Setup can successfully install Windows.",
  EL, ETOP+4, "",
  EL, ETOP+5, "The XMS driver is usually loaded in the",
  EL, ETOP+6, "CONFIG.SYS file.  To remove the XMS driver,",
  EL, ETOP+7, "edit your CONFIG.SYS file to remove the",
  EL, ETOP+8, "line referring to the XMS driver",
  EL, ETOP+9, "(e.g device=HIMEM.SYS).  Then restart your",
  EL, ETOP+10, "system and run Setup again.",
  EL, ETOP+11, "",
  EL, ETOP+12, "   Press F3 to quit Setup.",
  0,0,NULL
};

TEXTLINE HimemExecFailed[] = {

   /* Error screen, Maximum Error text width is 46 characters
    x,     y, "string"
               0123456789012345678901234567890123456789012345 */
  EL, ETOP+1, "Setup could not install its XMS memory",
  EL, ETOP+2, "manager.  Setup cannot successfully install",
  EL, ETOP+3, "Microsft Windows 3.1 without a compatible XMS",
  EL, ETOP+4, "memory manager. See your hardware",
  EL, ETOP+5, "manufacturer for a replacement.",
  EL, ETOP+6, "",
  EL, ETOP+7, "   Press F3 to quit Setup.",
  0,0,NULL
};

TEXTLINE CommandLineTooLong[] = {

   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
               0123456789012345678901234567890123456789012345 */
  EL, ETOP+1, "Setup cannot continue.  Its command line is",
  EL, ETOP+2, "too long.",
  EL, ETOP+3, "",
  EL, ETOP+4, "   Press F3 to quit Setup.",
  0,0,NULL
};

TEXTLINE PromptNetAdminVfy[] = {

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
    LEFTINFOMARG,4,"Setup has found a previous version of Windows in the directory where",
    LEFTINFOMARG,5,"you planned to copy the files for Windows version 3.1.  Before Setup",
    LEFTINFOMARG,6,"can upgrade the files, you must verify that no users will access",
    LEFTINFOMARG,7,"the directory while Setup is running.",
    LEFTINFOMARG,7,"",
    LEFTINFOMARG,9,"Also, all users who have been using this directory can no longer use",
    LEFTINFOMARG,10,"it until they run Setup on their machines to upgrade their local",
    LEFTINFOMARG,11,"Windows files.",
    LEFTINFOMARG,12,"",
    LEFTINFOMARG,13,"   After verifying that nobody is accessing the directory you",
    LEFTINFOMARG,14,"    have specified, press ENTER to continue Setup.",
    LEFTINFOMARG,15,"",
    LEFTINFOMARG,16,"   To keep your previous version of Windows intact press ESC.",
    0,0,NULL
};

TEXTLINE ModifyConfigErr[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup has encountered a problem with your",
    EL,ETOP+2, "CONFIG.SYS file, and cannot continue.",
    EL,ETOP+3, "",
    EL,ETOP+4, "When you quit Setup you will need to add the",
    EL,ETOP+5, "\"device=\" line to your CONFIG.SYS file to list",
    EL,ETOP+6, "the path for your EGA.SYS device driver.",
    EL,ETOP+7, "",
    EL,ETOP+8, "For more information, see your",
    EL,ETOP+9, "Windows documentation.",
    EL,ETOP+10, "",
    EL,ETOP+11, "   Press F3 to quit Setup.",
    0,0,NULL
};

TEXTLINE ModifyConfigROErr[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Setup was unable to modify your CONFIG.SYS",
    EL,ETOP+2, "file.  The proposed changes to your",
    EL,ETOP+3, "CONFIG.SYS file have been saved as:",
    EL,ETOP+4, "",
    EL,ETOP+5, ".  %0",
    EL,ETOP+6, "",
    EL,ETOP+7, "After Setup completes, it is recommended",
    EL,ETOP+8, "that you make the proposed changes to your",
    EL,ETOP+9, "CONFIG.SYS file.",
    EL,ETOP+10, "",
    EL,ETOP+11, "   Press ENTER to continue Setup.",
    0,0,NULL
};

TEXTLINE ModifyConfigOK[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Your CONFIG.SYS file has been modified. The",
    EL,ETOP+2, "old version of your CONFIG.SYS file has been",
    EL,ETOP+3, "saved as:",
    EL,ETOP+4, "",
    EL,ETOP+5, ".  %0",
    EL,ETOP+6, "",
    EL,ETOP+7, "",
    EL,ETOP+8, "   Press ENTER to continue Setup.",
    0,0,NULL
};

TEXTLINE ModifyConfigAltOK[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "The proposed changes to your CONFIG.SYS file",
    EL,ETOP+2, "have been saved as:",
    EL,ETOP+3, "",
    EL,ETOP+4, ".  %0",
    EL,ETOP+5, "",
    EL,ETOP+6, "After Setup completes, it is recommended",
    EL,ETOP+7, "that you make the proposed changes to your",
    EL,ETOP+8, "CONFIG.SYS file.",
    EL,ETOP+9, "",
    EL,ETOP+10,"   Press ENTER to continue Setup.",
    0,0,NULL
};


TEXTLINE CGAFreshInstall[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Your system has a CGA monitor. You can either",
    EL,ETOP+2, "upgrade from a previous Windows version,",
    EL,ETOP+3, "or do the following:",
    EL,ETOP+4, "",
    EL,ETOP+5, " 1 Quit Setup and obtain a new CGA driver from",
    EL,ETOP+6, "   the Windows Driver Library. (See the setup",
    EL,ETOP+7, "   information in your Windows documentation.)",
    EL,ETOP+8, "",
    EL,ETOP+9, " 2 Run Setup again. In the System Information",
    EL,ETOP+10,"  Screen, for Display Type, select Other, and",
    EL,ETOP+11,"  insert the driver disk obtained in step 1.",
    EL,ETOP+12,"",
    EL,ETOP+13,"   Press ENTER to continue Setup.",
    EL,ETOP+14,"   Press F3 to quit Setup now.",
    EL,ETOP+15,"",
    0,0,NULL
};

TEXTLINE CGAFreshQuick[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Your system has a CGA monitor. You must quit",
    EL,ETOP+2, "Setup and either upgrade from a previous",
    EL,ETOP+3, "Windows version (use Custom Setup),",
    EL,ETOP+4, "or do the following:",
    EL,ETOP+5, "",
    EL,ETOP+6, " 1 Quit Setup and obtain a new CGA driver from",
    EL,ETOP+7, "   the Windows Driver Library. (See the setup",
    EL,ETOP+8, "   information in your Windows documentation.)",
    EL,ETOP+9, "",
    EL,ETOP+10," 2 Run Setup again, and choose Custom",
    EL,ETOP+11,"  Setup. In the System Information Screen",
    EL,ETOP+12,"  for Display Type, select Other, and",
    EL,ETOP+13,"  insert the driver disk obtained in step 1.",
    EL,ETOP+14,"",
    EL,ETOP+15,"   Press F3 to quit Setup now.",
    0,0,NULL
};


/* Font for current code page not found in SETUP.INF.  */
TEXTLINE CPNotUpdatedErr[] = {
/*
                0123456789012345678901234567890123456789012345 */

    EL,ETOP+1, "Fonts for your display driver cannot be",
    EL,ETOP+2, "updated at this time.",
    EL,ETOP+3, "",
    EL,ETOP+4, "To ensure that the correct Windows",
    EL,ETOP+5, "fonts are installed, you will need to",
    EL,ETOP+6, "reinstall your current display driver",
    EL,ETOP+7, "after Windows is set up.",
    EL,ETOP+8, "",
    EL,ETOP+9, "   Press ENTER to continue Setup.",
    EL,ETOP+10,"",
    0,0,NULL
};


/* Font for GetTSR detection failure.  */
/* TEXTLINE GetTSRErr[] = {            */

/*
                0123456789012345678901234567890123456789012345 */
/*
    EL,ETOP+1, "Non-fatal error detected: error #4D53",
    EL,ETOP+2, "(Please contact Windows 3.1 beta support.)",
    EL,ETOP+3, "",
    EL,ETOP+4, "   Press ENTER to continue.",
    EL,ETOP+5, "",
    0,0,NULL
};

*/

TEXTLINE OldNovellIPX[] = {

   /* Error screen, Maximum Error text width is 46 characters
   x,      y, "string"
               0123456789012345678901234567890123456789012345 */
  EL, ETOP+1, "You are running an older version of the Novell",
  EL, ETOP+2, "NetWare IPX utility which is not fully",
  EL, ETOP+3, "compatible with Windows 386 enhanced mode. You",
  EL, ETOP+4, "should do one of the following:",
  EL, ETOP+5, "",
  EL, ETOP+6, "  Contact your network administrator for help",
  EL, ETOP+7, "  updating your version of IPX.",
  EL, ETOP+8, "",
  EL, ETOP+9, "  See NETWORKS.WRI for information about",
  EL, ETOP+10,"  updating your version of IPX.",
  EL, ETOP+11,"",
  EL, ETOP+12,"Until you have updated your version of IPX,",
  EL, ETOP+13,"you should run Windows in Standard mode by",
  EL, ETOP+14,"using WIN /S.",
  EL, ETOP+15,"",
  EL, ETOP+16,"   Press ENTER to continue Setup.",
  0,0,NULL
};
