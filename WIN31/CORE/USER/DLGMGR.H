
/****** BIG WARNING !!!!!!!! ********
 * The symbol DLGWINDOWEXTRA defined in windows.h defines the # of
 * extra bytes that each dialog window structure has.  It was defined
 * so that apps may use their own classes for dialog boxes.  If anyone
 * adds anything to the DLG structure they MUST change the value of
 * DLGCLASSEXTRA in windows.h and do version testing in all code that
 * uses the new offsets.  Also, be smart an add the new stuff to the
 * end of the structure.  You have been warned.
 */

/* Dialog structure (dlg) */
typedef struct {
    WND wnd;
    LRESULT resultWP;  /* window proc result */
    BOOL (FAR PASCAL *lpfnDlg)(HWND hwnd, WORD message, WPARAM wParam, LPARAM lParam);
    long unused;    /* room for his own stuff */
    int cxChar;
    int cyChar;
    HWND hwndFocusSave;
    BOOL fEnd;
    BOOL fDisabled;
    int result;     /* DialogBox result */
    HANDLE  hData;  /* Global handle for edit ctl storage. */
    HFONT   hUserFont; /* Handle of the font mentioned by the user in template*/
    HWND    hwndSysModalSave;  /* Previous sysmodal window saved here */
    /* See Warning Above..... */
} DLG;
typedef DLG *PDLG;

typedef struct {
    long style;
    BYTE cdit;
    int x, y;
    int cx, cy;
} DLGTEMPLATE;
typedef DLGTEMPLATE *PDLGTEMPLATE;
typedef DLGTEMPLATE far *LPDLGTEMPLATE;

/* Dialog item template (dit) */
typedef struct {
    int x, y;
    int cx, cy;
    int id;
    long style;
    /* next comes a zero-terminated string */
    /* then comes a length byte, followed by some data */
} DLGITEMTEMPLATE;
typedef DLGITEMTEMPLATE *PDLGITEMTEMPLATE;
typedef DLGITEMTEMPLATE far *LPDLGITEMTEMPLATE;


/*
 * Special case string token codes.  These must be the same as in the resource
 * compiler's RC.H file.
 */
/*
 * NOTE: Order is assumed and much be this way for applications to be
 * compatable with windows 2.0
 */
#define CODEBIT       0x80
#define BUTTONCODE    0x80
#define EDITCODE      0x81
#define STATICCODE    0x82
#define LISTBOXCODE   0x83
#define SCROLLBARCODE 0x84
#define COMBOBOXCODE  0x85

#define BFDONTCLICK	    0x0080  /* Don't check on get focus. */
#define BUTTONSTATE(hwnd)   (*((BYTE *)(hwnd+1)))

