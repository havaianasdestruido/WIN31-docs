/***************************************************************************

   WSUDEFS.H

   This file contains gloabl defines used by various modules in the Windows 
   portion of Windows setup.

   PAK
   Copyright (C) Microsoft, 1989
   November 2,

   Modification History:

   11/2/90: Created


***************************************************************************/

#define XMS_SPEC_VER       0x0300 // we require an XMS spec ver >= this
#define XMS_DRIVER_VER     0x0307 // and a driver version > this

#define SD_Major_Ver       0x4
#define SD_Minor_Ver       0x00

#define NEW_RD_DATE        0x1869   /* 1992 - March - 9 - 1100 0011 01001 */
                                    /*                    year mth  day   */
#define MAX_DRIVE_DESC     50

#define MAX_NUM_PRINTERS   10
#define MAXSTR             128
#define MAX_RES            256
#define MAX_FILE_SPEC_LEN  144      // For Get...Directory() calls.
#define MAX_NUMERIC_STRING 15

#define CP_PRINTERSETUP     (WM_USER + 401)
#define CP_PRINTERHELP      (WM_USER + 402)
#define WS_CUSTOMIZE_OK     (WM_USER + 403)
#define WS_CUSTOMIZE_CANCEL (WM_USER + 404)
#define WS_CUSTOMIZE_INIT   (WM_USER + 405)

#define INSTALLED       1
#define DELETED         2

/*
 *  Exit flags.
 */
#define EF_RESTART  0x01        // User allowed option to start windows.
#define EF_REBOOT   0x02        // User needs to reboot
#define EF_DOS      0x04        // User should be returned to DOS

/*
 *  Possible return value from dlg procs.
 */
#define DLG_OK        0x01
#define DLG_CANCEL    0x02

// We use these for our tri-state checkboxes.

#define  NO_CHECK    0
#define  CHECKED     1
#define  GREY_OUT    2

#define  PARTIAL     GREY_OUT
#define  COMPLETE    CHECKED
#define  NONE        NO_CHECK


#define  PRINTER_FLD          1
#define  PORT_FLD             2
#define  MAX_PRNT_DESC        50
#define  MAX_PORT_DESC        140

/*
 *  Setup optional procedures.
 */

#define OPT_README          0x01
#define OPT_SETUP_APPS      0x02
#define OPT_PRINTERS        0x04
#define OPT_WINONSTARTUP    0x08
#define OPT_CUSTOMIZE       0x10

/*
 * maximum allowable size for a EXE description line
 */
//
// The PIF structure can actually handle 30 characters, unfortunately we 
// use lstrcpy to fill in the field and we need to have room for the NULL
// Winoldapp does not need the NULL termination after 30 chars but if we copy
// a 30 char string into the PIF struct (before writing to file) we will 
// overwrite the next field (which happens to be minmem)
//
#define MAXDESCRIPTION  29

#define MAXGROUPNAME    25     // this limit is set by progman

#define RANGE        30000

#define F_PATH       0x0100    // user wants to search path
#define F_DISK       0x0200    // search the disk in the LOBYTE
#define F_ALL        0x0400    // search all disks
#define F_NOSEARCH   0x0800    // search no disks
#define F_EXPRESS    0x1000    // search PATH(remote) and all local disks

#define NE_TYPE(ne) (((BYTE *)&(ne))[0x36])

#define NUM_EXE_TYPES   3
#define EXE             0 
#define COM             1 
#define BAT             2 

#define NO_GROUP           -1
#define APP_CANCEL         -2
#define PROGMAN_FAILED     -3

#define UNKNOWN_EXE        -1
#define APPS_GROUP         0

#define MAX_NUM_OPTIMIZATIONS 15
#define MAX_NUM_CONFLICTS     20

#define MAX_CAPTION           40    // Maximum dialog box caption length.

#define ADD_ITEM_FAIL         -1
#define ADD_ITEM_SUCCESS      1
#define ADD_ITEM_DONTCARE     0

#define YES                   "yes"

#define CP_INTERACTIVE        TRUE
#define CP_AUTOMATED          FALSE

#define INTERACTIVE           TRUE
#define AUTOMATED             FALSE

// These are the file grouping types used to identify groups of
// files or in some cases single files in the file object list.

#define FT_CORE       1
#define FT_WOAFONT    2
#define FT_OPTIONAL   3
#define FT_DEPENDENT  4
#define FT_TTFONTS    5
#define FT_BMFONTS    6
#define FT_LOGO_CNF   7
#define FT_LOGO_LGO   8
#define FT_LOGO_RLE   9
#define FT_SYSFONTS   10
#define FT_OEMFONTS   11
#define FT_FIXEDFONTS 12

// These are the file-flag definitions used in the wFlags WORD in the
// file objects.

#define FF_FONT          0x01
#define FF_NET_REQUIRED  0x02
#define FF_DEVICE_FILE   0x04

// These are possible return values from CopyNewOEMInfFile();

#define NEW_INF      1
#define DUP_INF      2
#define FAILURE      3


