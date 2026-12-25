/*  CPL_DEFS.H
**
**  Copyright Microsoft Corporation 1990, All Rights Reserved
**
**  Multimedia Control Panel private defintions.
**
**  Modifications:
**
**  03/05/90    MichaelE    Created.
**  04/09/91    JohnYG      Added default sizing.
**
*/

/* Note that the last hex digit for the beginning of any block of related
 * stringtable entries should be 0, since they get stored in blocks
 * with the same first 12 bits.
 */
#define INITS               0x400
#define CONTROLABOUT        0x410

#define MMCPL               1001

#define CPL_MAXMODS         64
#define CPL_MAXAPPS         128

#define CPL_DEFDIMW         430 // default window dimentions
#define CPL_DEFDIMH         240	// in device units, YUCK!

#define MENU_SCHHELP     33
#define MENU_INDHELP     40
#define MENU_USEHELP     41
#define MENU_ABOUT	 50
#define MENU_EXIT        51
#define MENU_F1		 52
#define MENU_SETTINGS	 100


#define ID_LISTBOX          20
#define ID_INFOBOX          21

#define WM_CPL_EXIT         0x1000  // send CPL_EXIT msgs to all modules

typedef struct tagCPLAPPLET
{
    HICON   hIcon;              // handle of icon
    PSTR    pszName;            // ptr to name string
    PSTR    pszInfo;            // ptr to info string
    int     iNameW;             // width of name str in pixels
    LONG    lData;              // user supplied data
    DWORD   dwContext;
    PSTR    pszHelpFile;
} CPLAPPLET;

typedef CPLAPPLET * PCPLAPPLET;


typedef struct tagCPLMODULE
{
    HANDLE      hLibrary;       // handle to the library module
    APPLET_PROC lpfnCPlApplet;  // far ptr to exported function
    PCPLAPPLET  pCPlApps;       // ptr to first in array CPLAPPLET structs
    int		numApplets;	// number of applets pointed to by pCPlApps
} CPLMODULE;

typedef CPLMODULE * PCPLMODULE;
