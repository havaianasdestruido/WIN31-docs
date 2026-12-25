/****************************************************/
/******************* Includes ***********************/
/****************************************************/

#include "..\include\windows.h"


/****************************************************/
/******************* Defines ************************/
/****************************************************/

#define CHILD_WIN386	11

#define WIN386ICON	256

#define WIN386		0x200

#define INFO		0x300

#define DLG_WIN386	1024

#define WIN386_PORTS       900
#define WIN386_ALWAYS      901
#define WIN386_NEVER       902
#define WIN386_DELAY       903
#define WIN386_DELAYSEC    904
#define WIN386_DLYSCROLL   905
#define WIN386_MINSLICE    906
#define WIN386_SLICESCROLL 907
#define WIN386_FOREGRD     908
#define WIN386_FGSCROLL    909
#define WIN386_BACKGRD     910
#define WIN386_BGSCROLL    911
#define WIN386_EXCLUSIVE   912

#define IDD_PAGING		130

#define INITS		0x100
#define ERRORS		0x110
#define STR386		0x120

#define IDS_NOMEM	ERRORS

/****************************************************/
/******************* Function Declarations **********/
/****************************************************/

/* cpl.c */
void FAR PASCAL CPHelp(HWND hwnd);

/* utiltext.c */
int FAR cdecl MyMessageBox(HWND hWnd, WORD wText, WORD wType, ...);
int FAR myatoi(LPSTR pszInt);
void NEAR TxHourGlass(BOOL bOn);
