/*************************************************************************
 *
 * DSUHTXT.C  -  Help Panel definitions for Win Setup
 * Mike Colee
 * Copyright (C) Microsoft, 1989-1990
 * March 9, 1989
 *
 * Major rework by User Ed 9/25/91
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

/* Now, define help text that will appear in setup ...  */

HELPSCREENS OldWinHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
/*
 * Note: New Help Screen -- This information will go into a new Help
 * screen to explain the effects of upgrading.
 */
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTHELPMARG,4,"If you want, Setup can upgrade your old version of Windows. Upgrading",
    LEFTHELPMARG,5,"will preserve your WIN.INI file, along with any applications, fonts,",
    LEFTHELPMARG,6,"or drivers you may have. Only the Windows system files and accessories",
    LEFTHELPMARG,7,"will be replaced.",
    LEFTHELPMARG,8,"",
    LEFTHELPMARG,9,"Specifically, upgrading will do the following:",
    LEFTHELPMARG,10,"",
    LEFTHELPMARG,11,"* Maintain existing Program Manager groups -- If you have created",
    LEFTHELPMARG,12,"  new groups in Program Manager, or added applications to existing",
    LEFTHELPMARG,13,"  groups, Setup will preserve those new groups or additions.",
    LEFTHELPMARG,14,"",
    LEFTHELPMARG,15,"* Preserve existing System Information settings -- Current selections",
    LEFTHELPMARG,16,"  for your computer, display, mouse, keyboard, keyboard layout,",
    LEFTHELPMARG,17,"  language, network, and the associated drivers will be preserved.",
    0,0,NULL
},

// Page 2.
{
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
    LEFTHELPMARG,4,"* Automatically update existing Windows 3.0 drivers -- If you have a",
    LEFTHELPMARG,5,"  3.0 driver installed for which there is an updated 3.1 version,",
    LEFTHELPMARG,6,"  Setup will set up the updated driver for you.",
    LEFTHELPMARG,7,"",
    LEFTHELPMARG,8,"* Maintain all installed drivers that were not supplied with",
    LEFTHELPMARG,9,"  Windows -- If you have a driver installed that was supplied by",
    LEFTHELPMARG,10,"  another manufacturer, Setup will leave the driver unchanged.",
    LEFTHELPMARG,11,"",
    LEFTHELPMARG,12,"* Preserve settings relating to the use of your system's upper-memory",
    LEFTHELPMARG,13,"  area -- The order in which drivers are loaded in CONFIG.SYS is",
    LEFTHELPMARG,14,"  critical in optimizing use of the upper-memory area. Setup will",
    LEFTHELPMARG,15,"  preserve the DEVICEHIGH= line and order existing in your",
    LEFTHELPMARG,16,"  CONFIG.SYS file.",
    0,0,NULL
},
    { NULLCHAR },   // Terminate the list of screens.
};


                      /*  HELP SCREENS START HERE */

HELPSCREENS WelcomeHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"^Microsoft Windows Setup version 3.1",
    LEFTHELPMARG,5,"",
    LEFTHELPMARG,6,"The Windows Setup program makes it easy for you to set up Windows on",
    LEFTHELPMARG,7,"your computer. Setup determines what kind of computer system you are",
    LEFTHELPMARG,8,"using and presents appropriate options for you to choose from during",
    LEFTHELPMARG,9,"setup.",
    LEFTHELPMARG,10,"",
    LEFTHELPMARG,11,"If you want to change a recommended setting, select the item you want",
    LEFTHELPMARG,12,"to change, and then choose a different setting. If you need more",
    LEFTHELPMARG,13,"information before deciding on a certain option, you can always get",
    LEFTHELPMARG,14,"Help by pressing F1.",
    LEFTHELPMARG,15,"",
    LEFTHELPMARG,16,"   To return to Setup, press ESC.",
    0,0,NULL
},

// Page 2.

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

{
    LEFTHELPMARG,4,"^The Setup Program",
    LEFTHELPMARG,5,"",
    LEFTHELPMARG,6,"The Setup program has two parts: an MS-DOS portion and a Windows",
    LEFTHELPMARG,7,"portion. You are now in the MS-DOS portion of Setup. In this portion,",
    LEFTHELPMARG,8,"Setup accomplishes three things:",
    LEFTHELPMARG,9,"",
    LEFTHELPMARG,10," * It identifies the type of computer, display, mouse,",
    LEFTHELPMARG,11,"   keyboard, keyboard layout, language, and network you have.",
    LEFTHELPMARG,12," * It confirms the directory where you will store the Windows files.",
    LEFTHELPMARG,13," * It copies essential files to your hard disk so it can start",
    LEFTHELPMARG,14,"   Windows.",
    LEFTHELPMARG,15,"",
    LEFTHELPMARG,16,"Setup gives you a chance to verify this information and change",
    LEFTHELPMARG,17,"specific settings before moving on to the next screen. After",
    LEFTHELPMARG,18,"completing the MS-DOS portion, Setup starts Windows in order to set",
    LEFTHELPMARG,19,"up additional options and complete the setup process.",
    0,0,NULL
},

// Page 3.
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

{
    LEFTHELPMARG,4,"^What You Need to Know for Custom Setup",
    LEFTHELPMARG,5,"",
    LEFTHELPMARG,6,"Setup attempts to select appropriate settings for you during setup,",
    LEFTHELPMARG,7,"but it helps if you know the following things about your system:",
    LEFTHELPMARG,8,"",
    LEFTHELPMARG,9," * What kind of computer (IBM or compatible) you have",
    LEFTHELPMARG,10," * What kind of display (EGA or VGA) you have",
    LEFTHELPMARG,11," * What kind of mouse (Microsoft or other) you have",
    LEFTHELPMARG,12," * What kind of printer(s) you will be using",
    LEFTHELPMARG,13," * Which port your printer is connected to",
    LEFTHELPMARG,14," * What kind of keyboard you have",
    LEFTHELPMARG,15," * What kind of network your computer is connected to",
    LEFTHELPMARG,16,"",
    LEFTHELPMARG,17,"If you are not sure about any of these items, it is recommended that",
    LEFTHELPMARG,18,"you accept Setup's recommendations. Exception: If you do not have a",
    LEFTHELPMARG,19,"printer, select Printer, press ENTER, and then select No Printer.",
    0,0,NULL
},

// Page 4.
/*
                     0123456789012345678901234567890123456789012345678901234567890123456789 */

{
    LEFTHELPMARG,4,"^Setup Keys",
    LEFTHELPMARG,5,"",
    LEFTHELPMARG,6,"While running Setup, you may need to use various keys to move from",
    LEFTHELPMARG,7,"screen to screen and to select options. A summary of the keys",
    LEFTHELPMARG,8,"you will use during setup appears below.",
    LEFTHELPMARG,9,"",
    LEFTHELPMARG,10,"^Press this key   To do this",
    LEFTHELPMARG,11,"UP/DOWN ARROW    Move the highlight to select the next item in a list.",
    LEFTHELPMARG,12,"ENTER            Choose a selected option or continue to the next",
    LEFTHELPMARG,13,"                 Setup screen.",
    LEFTHELPMARG,14,"(For more keys, press ENTER)",
},

// Page 5.

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

{
    LEFTHELPMARG,4,"F1               Display Help for the current Setup screen.",
    LEFTHELPMARG,5,"F3               Quit Setup from anywhere in Setup.",
    LEFTHELPMARG,6,"ESC              Return from Help to the Setup screen, or cancel",
    LEFTHELPMARG,7,"                 an option.",
    LEFTHELPMARG,8,"TAB              Move from one area to another in a dialog box.",
    LEFTHELPMARG,9,"SPACEBAR         Select (highlight) a list item in a dialog box, or",
    LEFTHELPMARG,10,"                 cancel a selection. Also can be used to quit Setup",
    LEFTHELPMARG,11,"                 during a file-copy operation.",
    LEFTHELPMARG,12,"",
    LEFTHELPMARG,13,"The ENTER, ESC, F1, and F3 keys can be used whenever they appear at",
    LEFTHELPMARG,14,"the bottom of the screen (in the MS-DOS portion of Setup).",
    0,0,NULL
},

// Page 5.

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

{
    LEFTHELPMARG,4,"^Quitting Setup",
    LEFTHELPMARG,5,"",
    LEFTHELPMARG,6,"To set up Windows properly, you should complete both the MS-DOS and",
    LEFTHELPMARG,7,"Windows portions of the Setup program. Although it is not recommended,",
    LEFTHELPMARG,8,"you can quit Setup at any time by pressing F3. Please keep in mind,",
    LEFTHELPMARG,9,"however, that if you quit Setup early, Windows will not be set up",
    LEFTHELPMARG,10,"properly. You will have to run Setup again to set up Windows on your",
    LEFTHELPMARG,11,"computer.",
    LEFTHELPMARG,12,"",
    LEFTHELPMARG,13,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS PathHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"Setup needs to know where to put the Windows files it is about to copy",
    LEFTHELPMARG,5,"to your hard disk. The path in the edit box (for example,",
    LEFTHELPMARG,6,"\"C:\\WINDOWS\") means that Setup will put Windows on your hard disk",
    LEFTHELPMARG,7,"on the drive shown (\"C\"), in its own directory (\"Windows\"). The",
    LEFTHELPMARG,8,"drive letter and directory name together specify a location that",
    LEFTHELPMARG,9,"Windows will later use to find system files and programs.",
    LEFTHELPMARG,10,"",
    LEFTHELPMARG,11,"You can accept the directory name Setup suggests or type in one of",
    LEFTHELPMARG,12,"your own. If you specify a directory that is not on drive C or not a",
    LEFTHELPMARG,13,"subdirectory of the root directory, be sure to include a complete",
    LEFTHELPMARG,14,"path.",
    LEFTHELPMARG,15,"",
    LEFTHELPMARG,16,"   To return to Setup, press ESC.",
    0,0,NULL
},

    { NULLCHAR },   // Terminate the list of screens.
};

/*
 * The next two screens are all new text. Although the screen NetWelcomeHelp,
 * existed before, it is now two screensfull. I don't know how to handle that.
 * Please fix it.
 */

HELPSCREENS NetWelcomeHelp = {
{
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */

    LEFTHELPMARG,4,"^Setting Up Windows on a Network Server",
    LEFTHELPMARG,5,"",
    LEFTHELPMARG,6,"During network setup, the Windows Setup program automatically copies",
    LEFTHELPMARG,7,"and expands files from the Windows setup disks to the network server.",
    LEFTHELPMARG,8,"The files are renamed and marked as read-only.",
    LEFTHELPMARG,9,"",
    LEFTHELPMARG,10,"Once the Windows files are installed on the server, users may connect",
    LEFTHELPMARG,11,"to this directory and run the Setup program to set up Windows for",
    LEFTHELPMARG,12,"their own workstations.",
    LEFTHELPMARG,13,"",
    LEFTHELPMARG,14,"For more information about setting up a shared copy of Windows on a",
    LEFTHELPMARG,15,"server, see your Windows 3.1 documentation.",
    0,0,NULL
},

// Page 2.

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"Once you have placed the Windows files on a network server, users can",
    LEFTHELPMARG,5,"connect to this server and run Setup to set up Windows for their",
    LEFTHELPMARG,6,"workstations. Workstations can be set up to run a shared copy of",
    LEFTHELPMARG,7,"Windows from the network, or to run a non-shared copy from a local or",
    LEFTHELPMARG,8,"network drive.",
    LEFTHELPMARG,9,"",
    LEFTHELPMARG,10,"If there are many workstations to be set up, you may want to use the",
    LEFTHELPMARG,11,"automated setup option (setup /h). This option uses information you",
    LEFTHELPMARG,12,"specify in a file to install Windows with little user interaction.",
    LEFTHELPMARG,13,"",
    LEFTHELPMARG,14,"For information about automated setup for user workstations,",
    LEFTHELPMARG,15,"see the SYSADMIN.WRI file.",
    LEFTHELPMARG,16,"For information about setting up an individual user's shared copy of",
    LEFTHELPMARG,17,"Windows, see your Windows 3.1 user's documentation.",
    LEFTHELPMARG,18,"",
    LEFTHELPMARG,19,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS NetPathHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"Setup needs to know where to put the Windows files it is about to copy",
    LEFTHELPMARG,5,"to your network. The drive letter and directory name together specify",
    LEFTHELPMARG,6,"a location from which network users can set up Windows. Be sure to",
    LEFTHELPMARG,7,"include a complete path.",
    LEFTHELPMARG,8,"",
    LEFTHELPMARG,9,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS Net_Computer_Help = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,".To override Setup's selection, you must select a new type of %0",
    LEFTHELPMARG,5,".from the list. This list contains all of the %1 that appear",
    LEFTHELPMARG,6,"with an asterisk on the Hardware Compatibility List, which means they",
    LEFTHELPMARG,7,"have some incompatibility with Windows version 3.1. If you select one",
    LEFTHELPMARG,8,".of these %1, Setup will modify Windows so that it works",
    LEFTHELPMARG,9,".properly with your %0.",
    LEFTHELPMARG,10,"",
    LEFTHELPMARG,11,".If the type of %0 you want to select is not included",
    LEFTHELPMARG,12,".in this list of incompatible %1, your",
    LEFTHELPMARG,13,".%0 is probably 100% MS-DOS compatible and you",
    LEFTHELPMARG,14,"should accept Setup's original selection. If you change your",
    LEFTHELPMARG,15,"selection, Setup displays it on the appropriate line of the",
    LEFTHELPMARG,16,"System Information screen.",
    LEFTHELPMARG,17,"",
    LEFTHELPMARG,18,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS DeviceHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,".To override Setup's %0 selection, you must select a new",
    LEFTHELPMARG,5,".type of %0 from the list. This list contains all of the",
    LEFTHELPMARG,6,".%0 types that are compatible with Windows version 3.1.",
    LEFTHELPMARG,7,".If the %0 you want is not included in this list, you",
    LEFTHELPMARG,8,"should accept Setup's original selection.",
    LEFTHELPMARG,9,"",
    LEFTHELPMARG,10,".If you change your %0 selection, Setup displays it on",
    LEFTHELPMARG,11,"the appropriate line of the System Information screen.",
    LEFTHELPMARG,12,"",
    LEFTHELPMARG,13,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS FT_Mouse_Help = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"To override Setup's mouse selection, you must select a new type of",
    LEFTHELPMARG,5,"mouse from the list. This list contains all of the mouse types that",
    LEFTHELPMARG,6,"are compatible with Windows version 3.1. If the mouse you want is not",
    LEFTHELPMARG,7,"included in this list, you should accept Setup's original selection.",
    LEFTHELPMARG,8,"",
    LEFTHELPMARG,9,"If you change your mouse selection, Setup displays it on the",
    LEFTHELPMARG,10,"appropriate line of the System Information screen.",
    LEFTHELPMARG,11,"",
    LEFTHELPMARG,12,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS MaintDeviceHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,".To reconfigure your system for a new %0, you must",
    LEFTHELPMARG,5,".select a new type of %0 from the list. This list",
    LEFTHELPMARG,6,".contains all of the %0 types that are compatible",
    LEFTHELPMARG,7,"with Windows version 3.1.",
    LEFTHELPMARG,8,"",
    LEFTHELPMARG,9,".If you change your %0 selection, Setup displays it on the",
    LEFTHELPMARG,10,"appropriate line of the Windows Configuration screen.",
    LEFTHELPMARG,11,"",
    LEFTHELPMARG,12,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS MaintMouseHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"To reconfigure your system for a new mouse, you must",
    LEFTHELPMARG,5,"select a new type of mouse from the list. This list",
    LEFTHELPMARG,6,"contains all of the mouse types that are compatible",
    LEFTHELPMARG,7,"with Windows version 3.1.",
    LEFTHELPMARG,8,"",
    LEFTHELPMARG,9,"If you change your mouse selection, Setup displays it on the",
    LEFTHELPMARG,10,"appropriate line of the Windows Configuration screen.",
    LEFTHELPMARG,11,"",
    LEFTHELPMARG,12,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS MaintModeHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"Changing System Settings",
    LEFTHELPMARG,5,"",
    LEFTHELPMARG,6,"If you want to change to a system configuration that's different from",
    LEFTHELPMARG,7,"the one you had when you first set up Windows, you can use Setup to",
    LEFTHELPMARG,8,"change your software and hardware settings. For example, you might",
    LEFTHELPMARG,9,"want to change from an EGA display to a VGA display. (You must have",
    LEFTHELPMARG,10,"the appropriate hardware to support any changes you make, or Windows",
    LEFTHELPMARG,11,"may become unusable.)",
    LEFTHELPMARG,12,"",
    LEFTHELPMARG,13,"If your computer model or networking software appears on the Hardware",
    LEFTHELPMARG,14,"Compatibility List with an asterisk beside it, you should change the",
    LEFTHELPMARG,15,"information that Setup has displayed for that item.",
    LEFTHELPMARG,16,"",
    LEFTHELPMARG,17,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS OEMDeviceHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,".To install a %0 provided by a hardware manufacturer, select",
    LEFTHELPMARG,5,"a driver from the list. You may want to refer to the documentation",
    LEFTHELPMARG,6,"provided by the driver's hardware manufacturer.",
    LEFTHELPMARG,7,"",
    LEFTHELPMARG,8,".If you change your %0 selection, Setup displays it on the",
    LEFTHELPMARG,9,"appropriate line of the System Information screen.",
    LEFTHELPMARG,10,"",
    LEFTHELPMARG,11,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS OEM2XDeviceHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,".To install a Windows 2.0 or 2.1 %0 for your system, select",
    LEFTHELPMARG,5,"a driver from the list. You may want to refer to the documentation",
    LEFTHELPMARG,6,"provided by the driver's hardware manufacturer.",
    LEFTHELPMARG,7,"",
    LEFTHELPMARG,8,".If you change your %0 selection, Setup displays it on the",
    LEFTHELPMARG,9,"appropriate line of the System Information screen.",
    LEFTHELPMARG,10,"",
    LEFTHELPMARG,11,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS SystemInfHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"It is important that the system information presented on this Setup",
    LEFTHELPMARG,5,"screen be accurate so Windows can be set up correctly on your",
    LEFTHELPMARG,6,"computer. Setup attempts to select the appropriate settings for you.",
    LEFTHELPMARG,7,"In most cases, these settings are correct and should not be changed.",
    LEFTHELPMARG,8,"However, if any of the items are incorrect, or if your computer model",
    LEFTHELPMARG,9,"or networking software appears on the Hardware Compatibility List with",
    LEFTHELPMARG,10,"an asterisk beside it, you must change the information Setup has",
    LEFTHELPMARG,11,"displayed for that item.",
    LEFTHELPMARG,12,"If you elect to change an item, Setup displays a list of appropriate",
    LEFTHELPMARG,13,"settings for that item. Select a new setting, and then press ENTER.",
    LEFTHELPMARG,14,"Setup returns to the System Information screen, which displays your",
    LEFTHELPMARG,15,"new setting.",
    LEFTHELPMARG,16,"When you are satisfied that all the information on the System",
    LEFTHELPMARG,17,"Information screen is correct, press ENTER to continue with Setup.",
    LEFTHELPMARG,18,"",
    LEFTHELPMARG,19,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS WriteConfigHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"Setup needs to modify your CONFIG.SYS file so that the changes you",
    LEFTHELPMARG,5,"made can become permanent. You can let Setup make the necessary",
    LEFTHELPMARG,6,"changes to CONFIG.SYS by selecting option 1. Setup will save your",
    LEFTHELPMARG,7,"original CONFIG.SYS file as CONFIG.OLD (Subsequent backup copies",
    LEFTHELPMARG,8,"will have a 3 digit extension, for example, '.001'.)",
    LEFTHELPMARG,9,"",
    LEFTHELPMARG,10,"If you prefer to make the changes to CONFIG.SYS yourself, select",
    LEFTHELPMARG,11,"option 2. Setup will save a modified version of CONFIG.SYS as",
    LEFTHELPMARG,12,"CONFIG.WIN in the directory where you install Windows so you can",
    LEFTHELPMARG,13,"see the changes you should make to CONFIG.SYS.",
    LEFTHELPMARG,14,"",
    LEFTHELPMARG,15,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS PromptDiskHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"A file that Setup needs to copy to your system does not exist on the",
    LEFTHELPMARG,5,"disk in the disk drive. You can either insert the disk that Setup",
    LEFTHELPMARG,6,"needs, or you can type the directory and path where the file can be",
    LEFTHELPMARG,7,"found. The name of the file that Setup is trying to copy will appear",
    LEFTHELPMARG,8,"in the lower-right corner of your screen when you quit Help.",
    LEFTHELPMARG,9,"",
    LEFTHELPMARG,10,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS SysAdminPromptDiskHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"Setup needs to copy files from the named Windows disk. Insert the",
    LEFTHELPMARG,5,"requested disk or type the directory and path where the files",
    LEFTHELPMARG,6,"from that disk can be found.",
    LEFTHELPMARG,7,"",
    LEFTHELPMARG,8,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS SysAdminUserInfoHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"In this screen, you supply Windows with your name (or the name of",
    LEFTHELPMARG,5,"your group) and your company name, to identify the network Windows",
    LEFTHELPMARG,6,"files.",
    LEFTHELPMARG,7,"",
    LEFTHELPMARG,8,"After setting up Windows, the names you typed are used to identify",
    LEFTHELPMARG,9,"the copies of Windows set up by network users.",
    LEFTHELPMARG,10,"",
    LEFTHELPMARG,11,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

HELPSCREENS SysAdminUserInfoVerifyHelp = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"In this screen, you verify the name and company name that you typed",
    LEFTHELPMARG,5,"to identify your Windows files on the network.  If either name is",
    LEFTHELPMARG,6,"incorrect press ESC, and then edit to correct the information.  When",
    LEFTHELPMARG,7,"both names are correct, press ENTER to continue Setup.",
    LEFTHELPMARG,8,"",
    LEFTHELPMARG,9,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};

/*
 * New Help screens for the two Setup methods. This is currently
 * one long screen, which needs to be broken into several shorter ones.
 * I didn't do it because I'm not sure of the proper coding.
 */

HELPSCREENS Whatever2 = {
/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"^Two Methods of Windows Setup",
    LEFTHELPMARG,5,"",
    LEFTHELPMARG,6,"Windows version 3.1 provides two setup methods: Express Setup and",
    LEFTHELPMARG,7,"Custom Setup. Both are described in detail in the screens that follow.",
    LEFTHELPMARG,8,"",
    LEFTHELPMARG,9,"Express Setup",
    LEFTHELPMARG,10,"",
    LEFTHELPMARG,11,"With Express Setup, setting up Windows is simple and fast. You have",
    LEFTHELPMARG,12,"very few actions to perform, because Setup uses default settings and",
    LEFTHELPMARG,13,"does almost everything for you. Express Setup is recommended for",
    LEFTHELPMARG,14,"people who are less familiar with computers.",
    0,0,NULL
},

// Page 2.

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"Specifically, Express Setup does the following:",
    LEFTHELPMARG,5,"",
    LEFTHELPMARG,6,"* Automatically configures your system. It detects your hardware and",
    LEFTHELPMARG,7,"  sets it up for Windows (computer, display, mouse, keyboard, keyboard",
    LEFTHELPMARG,8,"  layout, language, and network if any). It makes necessary changes to",
    LEFTHELPMARG,9,"  your AUTOEXEC.BAT and CONFIG.SYS files, so Windows will have optimum",
    LEFTHELPMARG,10,"  performance.",
    LEFTHELPMARG,11,"",
    LEFTHELPMARG,12,"* Selects a directory in which to set up Windows. Setup suggests",
    LEFTHELPMARG,13,"  C:\\WINDOWS if it is available. If Setup detects an earlier version",
    LEFTHELPMARG,14,"  of Windows on your system, it will ask if you want to upgrade to",
    LEFTHELPMARG,15,"  version 3.1.",
    LEFTHELPMARG,16,"",
    LEFTHELPMARG,17,"* Searches for adequate space on other local (not network) drives if",
    LEFTHELPMARG,18,"  drive C is low on space.",
    LEFTHELPMARG,19,"",
    0,0,NULL
},

// Page 3.

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
    LEFTHELPMARG,4,"* Recommends a partial setup if disk space is too low to set up the",
    LEFTHELPMARG,5,"  full Windows system. Setup will propose setting up the most",
    LEFTHELPMARG,6,"  important Windows components, and include others if more space is",
    LEFTHELPMARG,7,"  available.",
    LEFTHELPMARG,8,"",
    LEFTHELPMARG,9,"* Helps you set up your printer, if you have one connected to your",
    LEFTHELPMARG,10,"  computer. Setup asks you for the name of your printer and the name",
    LEFTHELPMARG,11,"  of the port it is connected to.",
    LEFTHELPMARG,12,"",
    LEFTHELPMARG,13,"* Automatically sets up your currently installed printer, if you",
    LEFTHELPMARG,14,"  are upgrading from Windows 3.0.",
    LEFTHELPMARG,15,"",
    LEFTHELPMARG,16,"* Automatically sets up applications for use with Windows. Setup",
    LEFTHELPMARG,17,"  searches your path and hard drive(s) on your computer (but not",
    LEFTHELPMARG,18,"  network drives unless they are on your path.) It sets up Windows",
    LEFTHELPMARG,19,"  applications and many MS-DOS applications.",
    0,0,NULL
},

// Page 4.

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{

    LEFTHELPMARG,4,"* Offers a short tutorial on how to use the mouse, plus basic",
    LEFTHELPMARG,5,"  Windows techniques.",
    LEFTHELPMARG,6,"",
    LEFTHELPMARG,7,"Custom Setup",
    LEFTHELPMARG,8,"",
    LEFTHELPMARG,9,"Custom Setup is designed for users who want or need more control over",
    LEFTHELPMARG,10,"how Windows is set up on their computers. With Custom Setup, you can",
    LEFTHELPMARG,11,"override any of Windows' default setup values, and you can choose",
    LEFTHELPMARG,12,"which Windows components and files you want copied to your hard disk.",
    LEFTHELPMARG,13,"You can also see and edit any changes made to your AUTOEXEC.BAT and",
    LEFTHELPMARG,14,"CONFIG.SYS files.",
    LEFTHELPMARG,15,"",
    LEFTHELPMARG,16,"Custom Setup is recommended for users with more computer knowledge,",
    LEFTHELPMARG,17,"because it requires you to make several choices and to supply more",
    LEFTHELPMARG,18,"information than with Express Setup. If you choose Custom Setup,",
    LEFTHELPMARG,19,"you should already know how to use a mouse with Windows.",
    0,0,NULL
},

// Page 5.

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{

    LEFTHELPMARG,4,"Specifically, Custom Setup does the following:",
    LEFTHELPMARG,5,"",
    LEFTHELPMARG,6,"* Lists the hardware that Setup detects. You can choose to accept",
    LEFTHELPMARG,7,"  or change Setup's selections for computer, display, mouse, keyboard,",
    LEFTHELPMARG,8,"  keyboard layout, language, and network if any.",
    LEFTHELPMARG,9,"",
    LEFTHELPMARG,10,"* Proposes changes to your AUTOEXEC.BAT and CONFIG.SYS files,",
    LEFTHELPMARG,11,"  to give Windows optimum performance. You can have Setup modify your",
    LEFTHELPMARG,12,"  files for you, or you can edit them yourself later.",
    LEFTHELPMARG,13,"",
    LEFTHELPMARG,14,"* Proposes a directory in which to set up Windows. The default is",
    LEFTHELPMARG,15,"  C:\\WINDOWS if it is available. If Setup detects an earlier version",
    LEFTHELPMARG,16,"  of Windows on your system, it will ask if you want to upgrade to",
    LEFTHELPMARG,17,"  version 3.1 or to change the path, keeping the previous version and",
    LEFTHELPMARG,18,"  installing 3.1 in addition.",
    0,0,NULL
},

// Page 6.

/*
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{

    LEFTHELPMARG,4,"* Allows you to choose whether or not to set up optional Windows",
    LEFTHELPMARG,5,"  components if you want or need to conserve disk space.",
    LEFTHELPMARG,6,"",
    LEFTHELPMARG,7,"* Gives you full control over setting up your printer(s).",
    LEFTHELPMARG,8,"",
    LEFTHELPMARG,9,"* Gives you full control over setting up applications for use with",
    LEFTHELPMARG,10,"  Windows. Setup can search your path and hard drive(s) for",
    LEFTHELPMARG,11,"  applications to set up, or you can choose specific applications. You",
    LEFTHELPMARG,12,"  can use this feature to set up your Windows applications and many",
    LEFTHELPMARG,13,"  MS-DOS applications.",
    LEFTHELPMARG,14,"",
    LEFTHELPMARG,15,"* Offers a short tutorial on learning basic mouse and Windows",
    LEFTHELPMARG,16,"  techniques.",
    LEFTHELPMARG,17,"",
    LEFTHELPMARG,18,"   To return to Setup, press ESC.",
    0,0,NULL
},

  { NULLCHAR },   // Terminate the list of screens.
};


HELPSCREENS ZombieHelp =
{
  /* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
   *             x,  y, "string"
   *                    "0123456789012345678901234567890123456789012345678901234567890123456789"
   */
   {
      LEFTHELPMARG,  5, "If you choose to recover your previous setup, you automatically",
      LEFTHELPMARG,  6, "continue with the Setup method (Express or Custom) you used before.",
      LEFTHELPMARG,  7, "Setup recovers as much of the previous installation as possible.",
      LEFTHELPMARG,  8, "",
      LEFTHELPMARG,  9, "To return to Setup, press ESC.",
                 0,  0, NULL
   },

   {
      NULLCHAR          /* Terminate the list of screens. */
   },
};

HELPSCREENS CodepageHelp= {
  /* Info screen, Maximum Info Screen width is 80 - 10 = 70 characters.
             x, y, "string"
                    0123456789012345678901234567890123456789012345678901234567890123456789 */
{
  LEFTHELPMARG, 5, ".To reconfigure your system for a new %0, you must",
  LEFTHELPMARG, 6, ".select a new type of %0 from the list. This list",
  LEFTHELPMARG, 7, ".contains all of the %0 types that are compatible",
  LEFTHELPMARG, 8, "with Windows 3.1.",
  LEFTHELPMARG, 9, "",
  LEFTHELPMARG,10, ".If you change your %0 selection, Setup will display your",
  LEFTHELPMARG,11, "choice on the appropriate line of the Windows Configuration",
  LEFTHELPMARG,12, "screen.",
  LEFTHELPMARG,13, "",
  LEFTHELPMARG,14, "To return to Setup, press ESC.",
  0,0,NULL },

  { NULLCHAR },   // Terminate the list of screens.
};
