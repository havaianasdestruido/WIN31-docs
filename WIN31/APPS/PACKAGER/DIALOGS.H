/* dialogs.h - Packager-specific dialog routine headers.
 */
 /* 
     WARNING!!
     The Mail Group is currently writing code that depends on the
     structures and constants used by the Packager. Please refrain
     from making unecessary changes to the structure of Package Objects,
     and coordinate any changes with the Mail Group. A future release
     of the Packager will incorporate the OLE "object handler" code being
     written by the Mail Group.
  */

#include "progman.h"

#define IDD_TEXT        99
#define IDD_NAME        100
#define IDD_ICON        102
#define IDD_MINIMIZE        103
#define IDD_NEXT        104
#define IDD_LOAD        105
#define IDD_SAVESETTINGS    111
#define IDD_BROWSE      112
#define IDD_FILES       113
#define IDD_DIRS        114
#define IDD_MOVETITLE1      115
#define IDD_GROUP       116
#define IDD_ITEM        117
#define IDD_GROUPS      118
#define IDD_PATH        119
#define IDD_CONFIG      120
#define IDD_DIR         121
#define IDD_PREV        122
#define IDD_HOTKEY      123
#define IDD_STARTUP     124
#define IDD_CURICON     125
#define IDD_HELP        126

#define IDD_CONTINUEEDIT    127
#define IDD_UPDATEEXIT      128

#define WM_REDRAW               (WM_USER+0x103)

/* Global variables */
extern FARPROC lpfnInvalidLink;        /* Change Link... dialog function */
extern FARPROC lpfnProperties;         /* Properties... dialog function  */

/* Function prototypes */
void FAR InitMyDialogs(HANDLE hInst);
void FAR EndMyDialogs(void);

void FAR PASCAL GetFile(HANDLE hdrop);
