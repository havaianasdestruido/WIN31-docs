/*
 *  This file contains help context numbers. Each of the values refers to
 *  a dialog. The HELPCONTEXT dialog control defined below is used to place
 *  help context information into dialog templates.
 *
 */

#define HELPCONTEXT(n)            LTEXT "", n, 0, 0, 0, 0

/*
 *  These are the help context values for each of the dialogs that contain
 *  help context information.
 */


#define MAINTAIN_INDEX     0x0050
#define FIRSTTIME_INDEX    0x0051

#define HELP_WINSETUP             0x1000 // goes with dlg_options (printers, readme, ect.)
#define HELP_CONFIGSYS            0x1001 // config.sys editing options dlg. (radio buttons.)
#define HELP_SYSEDIT              0x1002 // Dialog that will allow editing of config/autoexec.
#define HELP_SYSBACKEDIT          0x1003 // proposed backup files for AUTOEXEC.BAT/CONFIG.SYS

// These HELP_PRINT# will probably go away.

#define HELP_PRINT                0x1004
#define HELP_PRINT1               0x1005
#define HELP_PRINT2               0x1006
#define HELP_PRINT3               0x1009
#define HELP_PRINT4               0x1007
#define HELP_PRINT5               0x1008

#define HELP_APPS                 0x100D

#define HELP_SELECTAPPS           0x100E // This is for DLG_SELECTAPPS

#define HELP_EXITRESTART          0x1010 // Windows set up; restart Windows
#define HELP_EXITREBOOT           0x1011 // Windows set up; reboot computer

#define HELP_SELECTPIFS           0x1032 // Select multiple pifs dialog.
#define HELP_SELECTPIF            0x100F // Select a single pif dialog.
#define HELP_TUTOR                0x1031 // Help for the do you want to run the tutorial dialog.

#define HELP_ADDREMOVE_FIRSTTIME  0x1013 // !!! Remember to update David's code !!!
#define HELP_ADDREMOVE_MAINT      0x1014 // !!! Remember to update David's code !!!
#define HELP_SPECIFY_APPNAME      0x1018 // Help for specify specific app to install.
#define HELP_CHOOSE_APPNAME       0x1019 // Dialog for wheb were not sure which app it is.
#define HELP_COMPANYNAME          0x1020 // Help for company and user name requester.
#define HELP_USERNAME             0x1021 // Help for username only.
#define HELP_VERIFY_CONAME        0x1022 // verification of user and company name.
#define HELP_VERIFY_USERNAME      0x1023 // verification of user name only.
#define HELP_OLDNEW_DRIVER        0x1015 // Which driver to use"New" or "Existing" ?
#define HELP_CHANGESET            0x1016 // Change system settings dlg from maint mode.
#define HELP_GETOEMDRV            0x1017 // Select an OEM driver from the listbox.

// (start new context #s)

#define HELP_SUPPLY_FILEPATH      0x1024 // Insert disk/request for file path
#define HELP_GETOEM_FILEPATH      0x1025 // Insert OEM disk/request file path
#define HELP_EXITRESTART_NET      0x1026 // Setup complete; reboot (Network)
#define HELP_FILEVERSION_CONFLICT 0x1027 // File version conflict during copy

// #pragma message("fix HELP_CONFIRM help context")

#define HELP_CONFIRM_DELETE       0x1028 // Confirm option delete
#define HELP_CONFIRM              0x1028 // Help for confirm user name.

#define HELP_SEARCHDISKS_APPS     0x1030 // Setup asks which disks to search for apps
#define HELP_CUSTOMIZE_FILES      0x1029 // Adding/Removing files in customizing dialog
#define HELP_DUPLICATE_PIFS       0x1037

#define HELP_EXPRESS_PRINTER      0x1036
#define HELP_EXPRESS_INSERTDISK   0x102D

#define HELP_CONTEXT_MAX          0x1040 // Maximum value for a helpcontext number.
#define HELP_CONTEXT_MIN          0x1000 // Minimum value for a helpcontect number.
#define HELP_APPSPECIFY_BROWSE    0x103E
