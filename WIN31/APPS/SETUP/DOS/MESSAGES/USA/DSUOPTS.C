// 
// Copyright warnings
//
// Error screen, Maximum Error text width is 46 characters
// "string"
//  0123456789012345678901234567890123456789012345
//

#define LIB          /* for DOS version of VER.H */
#include <ver.h>

#include "dsu_hdr.h" // standard header for DOS portion of setup

/* This is the text that will be inserted as the three config.sys save
   options in the above "WriteConfig" text panel. */

char *ConfigSys_choices[] = {
    "Setup will make the changes to your CONFIG.SYS file for you.",
    "Needed changes will be saved in CONFIG.WIN.",
    "Needed changes will be discarded.",
    NULL
};


VER_ERR_TAG
   VerErrTable[] = {  VIF_SRCOLD,"- The replacement file is an older version than your current file." ,
                      VIF_DIFFLANG,"- The files are in different languages.",
                      VIF_DIFFCODEPG,"- The files use different character sets.",
                      VIF_DIFFTYPE,"- The file types are not the same.",
                      0,NULL        
                   };

/* special characters used in screens defined in this file */

char varline    = '.';
char choiceItem = '~';  // tilde denotes a line that will become an option
char choicePtr  = '@';  // ampersand denotes x location of option in line
char editStart  = '$';
char Titleline  = '^';
char varText    = '%';
char StrIns     = 's';
char editLeft   = '[';
char editRight  = ']';
char OptPointer = '';          /* menu item enabled marker */
char SepChar    = 'ณ';          /* Separates footer from status */
char ContinueChar = 'C';
char CustomChar = 'C';          /* Custom install response char */

char *GPSZ_GENERIC_MACHINE = "MS-DOS System";

char *OptBrackets       = "( ) ";
char *HelpOpt           = "F1=Help";
char *EnterOpt          = "ENTER=Continue";
char *CtoContinue       = "C=Continue";
char *EnterToExit       = "ENTER=Exit";
char *EnterHelpOpt      = "ENTER=Continue Reading Help";
char *ExpressOpt        = "ENTER=Express Setup";
char *RecoverOpt        = "ENTER=Recover";
char *NoRecoverOpt      = "N=New Setup";
char *CustomOpt         = "C=Custom Setup";
char *EscOpt            = "ESC=Cancel";
char *HelpEscOpt        = "ESC=Cancel Help";
char *PrevHelpOpt       = "Backspace=Read Last Help";
char *ExitOpt           = "F3=Exit";
char *RebootOpt         = "Ctrl+Alt+Del=Reboot";
char *CngConfig         = "1=Choice 1.";
char *CngBak            = "2=Choice 2.";
char *ReplaceOpt        = "ESC=Replace Driver";
char *ExistingOpt       = "ENTER=Keep Driver";
char *HelpBanner        = "Setup Help";
char *Banner            = "Windows Setup";
char *Parsley           = "อออออออออออออออ";
char *No_Net_Installed  = "Network not installed";
char *szListMatches     = "The above list matches my computer.";
char *szAcceptconfig    = "Accept the configuration shown above.";
char *szStartupStatus   = "Reading SETUP.INF...";
char *szUpgradeStatus   = "Performing Upgrade ...";
char *szCopyingFiles    = "Setup is copying files...";
char *szMovePreamble    = "Moving : ";
char *szDeletePreamble  = "Deleting : ";
char *szCopyPreamble    = "Copying : ";
char *szDiskReadStatus  = "Reading Disk ...";
char *szPleaseWait      = "Please Wait ...";
char *szExecHimemStatus = "Installing XMS memory manager...";
char *szSearchTSRs      = "Analyzing running software...";
char *szUnknown         = "(Unknown)";
char *szUnknownSetts    ="(Unknown settings)";
char *OEM_Description      = "Other (Requires disk provided by a hardware manufacturer)";
char *OEM_Net_Description  = "Other (Requires disk provided by a network manufacturer)";
char *OEM_Lang_Description = "Other (Requires disk provided by a driver manufacturer)";
char *szMoreDown = "(To see more of the list, press the () arrow key)";
char *szMoreUp   = "(To see more of the list, press the () arrow key)";
char *szInAutoExec      ="in autoexec.bat";
char *szInConfigSys     ="in config.sys";
char *szRunning         ="running";
char *szBytes           = "Bytes";
char *szMultiple        = "Multiple";
char *szCurrent         ="Current ";
char *szProposed        ="Proposed ";

char *szFileVerFormat   = "file : Version: %-15s Language: %-15s";
char *szFileSizeTmFormat= "                %-ld  bytes             %02d/%02d/%02d  %d:%02d%s";


/* These strings are inserted into display screens depending on the function
   chosen by the user. */

char *OEM_DisplayDriver = "display driver";
char *OEM_MouseDriver   = "mouse driver";
char *OEM_KeybDriver    = "keyboard driver";
char *OEM_LangDriver    = "language driver";
char *OEM_NetDriver     = "network driver";
char *OEM_KeybDLL       = "keyboard layout DLL";
char *OEM_Machine       = "Computer OEM";

/* These strings are inserted into display screens depending on the function
   chosen by the user. */

char *Computer_choice[] = {
   "computer",
   "computers"
};

char *Mouse_choice[] = {
   "Mouse",
   "Mice"
};

char *Display_choice[] = {
   "Display",
   "Displays"
};

char *Keyb_choice[] = {
   "Keyboard",
   "Keyboards"
};

char *Lang_choice[] = {
   "Language",
   "Languages"
};

char *Codepage_choice[] = {
   "codepage",
   "codepages"
};

char *Net_choice[] = {
   "network",
   "networks"
};

char *Dll_choice[] = {
   "Keyboard Layout",
   "Keyboard Layouts"
};

char *InstallationChoice[] = {
   "option",
   "options"
};

char *InstallChoices[] = {
   " Quick Install",
   " Full Install ",
   NULL 
};

/* I thought it prudent to initialize these window parts at compile time.
** I want to optimize execution speed over executable size.
*/

char Modeless[] = {
"                                                                      "
};

char ErrWindowTop[] = {
"ษออออออออออออออออออออออออออออออออออออออออออออออออป"
}; 

char ErrWindowMiddle[] = {
"บ                                                บ"
};

char ErrWindowBottom[] = {
"ศออออออออออออออออออออออออออออออออออออออออออออออออผ"
};

char ErrFooterLine[]= {
"ฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤ"
};

char GG_Window[GG_WIN_HEIGHT][GG_WIN_LENGTH] = {
"ษออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออป",
"บ                                                                    บ",
"บ                                XXX%                                บ",
"บ       ฺฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฟ       บ",
"บ       ณ                                                    ณ       บ",
"บ       ภฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤฤู       บ",
"ศออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออผ",
};
