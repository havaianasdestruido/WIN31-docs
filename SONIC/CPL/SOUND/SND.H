
/*
**  SND.H
**
**  Example header to create a DLL to control applet(s) to be
**  displayed by the Multimedia Control Panel.
**
**  History:
**
**      Fri Apr 27 1990 -by- ToddLa
**          Created.
*/

/*---------------------------------------------------------------------------*/

#define	DLG_SOUND		42
#define	DLG_CHANGED		45

#define	ID_DIR			100
#define	LB_NAMES		101
#define	LB_NAMESSTATIC		102
#define	LB_FILES		103
#define	LB_FILESSTATIC		104
#define	ID_VOLUME		105
#define	ID_PLAY			106
#define	ID_EDIT			107
#define	ID_BEEP			108
#define	ID_CHANGED		109

#define	ICON_EXCLAIM		32515
#define	ID_ICON			100

#define	IDS_NAME		1
#define	IDS_INFO		2
#define	IDS_UNABLETITLE		3
#define	IDS_UNABLEMESSAGE	4
#define	IDS_WARNINGTITLE	5
#define	IDS_WARNINGMESSAGE	6
#define	IDS_NONE		7
#define	IDS_APPNAME		8
#define	IDS_HELPFILE		9

/*---------------------------------------------------------------------------*/

#define	CODE	_based(_segname("_CODE"))
typedef	char	CODE SZCODE;

/*---------------------------------------------------------------------------*/

extern	char aszSoundHlp[];
extern	char aszErrorPlayTitle[];
extern	char aszErrorPlayMessage[];
extern	char aszWarningTitle[];
extern	char aszWarningMessage[];
extern	char aszNoSound[];
extern	char aszAppName[];
extern	HINSTANCE hInstance;
extern	DWORD dwContext;
extern	UINT uHelpMessage;

/*---------------------------------------------------------------------------*/

extern	BOOL FAR PASCAL _loadds SoundDlg(
	HWND	hwnd,
	UINT	uMessage,
	WPARAM	wParam,
	LPARAM	lParam);

/*---------------------------------------------------------------------------*/
