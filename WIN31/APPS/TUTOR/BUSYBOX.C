/****************************************************************************

    MODULE:	busybox.c

    COMMENTS:	Contains various functions for handling the screen that
		shows the various dialog components.

****************************************************************************/

/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOMM
#define NODEFERWINDOWPOS
#define NODRAWTEXT
#define NOGDICAPMASKS
#define NOHELP
#define NOICONS
#define NOKANJI
#define NOKEYSTATES
#define NOMB
#define NOMENUS
#define NOMETAFILE
#define NOOPENFILE
#define NOPROFILER
#define NORASTEROPS
#define NORESOURCE
#define NOSOUND
#define NOSYSCOMMANDS
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH
#define NOWINOFFSETS

/* End AddDef created defines */

#define STRICT

#include <windows.h>
#include "idmacro.h"

#include "header.h"
#include "defines.h"
#include "busybox.h"	// busy box declarations and defines
#include "help.h"
#include "screen.h"

/* lint -e755 */

#define wndComboBox_GetText(hwnd, lpch, cchMax) GetWindowText((hwnd), (lpch), (cchMax))
#define wndButton_GetCheck(hwnd) ((int)(DWORD)SendMessage((hwnd), BM_GETCHECK, 0, 0L))

#define MAX_TOPPINGS 12
#define MAX_SCOOPS   5
#define CALORIE_HEIGHT	16

static UINT auToppingCalories[MAX_TOPPINGS] = {
	  0,	// nothing
	200,	// whipped cream
	100,	// chocolate sauce
	 20,	// bananas
	 75,	// almonds
	 10,	// granola
	 15,	// cherry
	 95,	// pecans
	 83,	// walnuts
	 32,	// raisins
	 54,	// candy
	 01	// cinnamon
};

static UINT auIceCreamCalories[] = {
	300,	// chocolate
	200,	// strawberry
	100,	// vanilla
};

static ARROWVSCROLL AVS = {
	1,		// line up
	-1,		// line down
	3,		// page up
	-3,		// page down
	MAX_SCOOPS,	// top
	1,		// bottom
	0, 0, 0
	};

static RECT rcFrameCalories, rcFrameSpin, rcFrameCombo;
static RECT rcFrameRadio, rcFrameCheck, rcHighlight;

HWND ahwndDlg[MAX_DIALOG_CONTROLS];

static PSTR apszToppings[MAX_TOPPINGS];

static UINT uWidthGroup;
static UINT uWidthCombo;
static UINT cScoops = 1;
static RECT rcCalorieText;
static RECT rcEmptyCalories, rcFullCalories;

static PSTR pszIceCreamTitle;
static PSTR pszCalories;
static PSTR pszToppingTitle;
static PSTR pszScoops;
static PSTR pszCheckTitle, pszSpinTitle;

BOOL fBusyBox;		// also used by main.c

static void _pascal NEAR CreateTeachShowButtons(int nLeft, int nBottom,
    UINT id, UINT index);
static UINT _pascal NEAR GetToppingCalories(void);
static UINT _pascal NEAR GetIceCreamCalories(void);
static void _pascal NEAR SetHighlightRect(PRECT prc);
static void _pascal NEAR DrawHighlightRect(HDC hdc, PRECT prc);
static void _pascal NEAR SetBusyHint(UINT iHint);

/***************************************************************************

    FUNCTION:	CreateBusyBox

    PURPOSE:	Create all the dialog components

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	14-Aug-1991 [ralphw]

***************************************************************************/

#define ADD_ON_HEIGHT	(nStandardCharHeight - 16)

#define CAL_FRAME_HEIGHT	 60
#define SPIN_FRAME_HEIGHT	 72
#define TOPPING_FRAME_HEIGHT	140
#define RADIO_FRAME_HEIGHT	(36 + 4 * nStandardCharHeight)
#define CHECK_FRAME_HEIGHT	(20 + 4 * nStandardCharHeight)
#define TOP_CHECK_FRAME 	308

#define LEFT_INDENT		 5
#define VERTICAL_TEXT_SPACING	 1
#define VERTICAL_FRAME_SPACING	37
#define VERTICAL_BTN_SPACING	14

BOOL _pascal CreateBusyBox(void)
{
    UINT wContext;
    int i;
    UINT uWidth, uWidthComboGroup;
    PSTR psz;
    HWND hwndDlg = hwndClient;

    fBusyBox = TRUE;

    pszIceCreamTitle = AllocateResourceString(IDS_RADIO_TITLE);
    pszCalories      = AllocateResourceString(IDS_CALORIES);
    pszToppingTitle  = AllocateResourceString(IDS_COMBO_TITLE);
    pszScoops	     = AllocateResourceString(IDS_SCOOPS);
    pszCheckTitle    = AllocateResourceString(IDS_CHECK_TITLE);
    pszSpinTitle     = AllocateResourceString(IDS_SPIN_BUTTON_TITLE);

    RegisterArrowClass(hinstApp);

    /*
     * The width of the group box is determined by the width of the
     * longest string plus extra for the box itself, and left and right
     * margins.
     */

    for (uWidthGroup = 0, i = IDS_ICE_CREAM1; i <= IDS_NUTS; i++) {
	psz = GetStringResource(i);
	uWidth = LOWORD(GetTextExtent(hdcClient, psz, strlen(psz)));
	if (uWidth > uWidthGroup)
	    uWidthGroup = uWidth;
    }

    uWidthGroup += 35;

    // Find the longest string in the combo box

    for (uWidthCombo = 0, i = IDS_LB_STRING1; i <= IDS_LB_STRING12; i++) {
	psz = GetStringResource(i);
	uWidth = LOWORD(GetTextExtent(hdcClient, psz, strlen(psz)));
	if (uWidth > uWidthCombo)
	    uWidthCombo = uWidth;
    }

    uWidthCombo += 50;	// leave room for scroll bar
    uWidthComboGroup = uWidthCombo + 10;

    uWidth = nClientWidth - uWidthComboGroup - uWidthGroup - FRAME_LEFT;
    if (uWidth >= 50)
	uWidth = 25;
    else
	uWidth /= 2;

    SetRectUsingWidths(&rcFrameCalories, FRAME_LEFT, VERTICAL_FRAME_SPACING,
	uWidth + uWidthComboGroup + uWidthGroup,
	CAL_FRAME_HEIGHT);

    SetRectUsingWidths(&rcFrameRadio, FRAME_LEFT,
	(VERTICAL_FRAME_SPACING * 2) + CAL_FRAME_HEIGHT, uWidthGroup,
	RADIO_FRAME_HEIGHT);

    SetRectUsingWidths(&rcFrameCheck, FRAME_LEFT, TOP_CHECK_FRAME,
	uWidthGroup, CHECK_FRAME_HEIGHT);

    SetRectUsingWidths(&rcFrameSpin, FRAME_LEFT + uWidthGroup + uWidth,
	(VERTICAL_FRAME_SPACING * 2) + CAL_FRAME_HEIGHT, uWidthComboGroup,
	SPIN_FRAME_HEIGHT);

    SetRectUsingWidths(&rcFrameCombo, FRAME_LEFT + uWidthGroup + uWidth,
	rcFrameCheck.bottom - TOPPING_FRAME_HEIGHT, uWidthComboGroup,
	TOPPING_FRAME_HEIGHT);

    // Set dimensions for calorie gauge box

    SetRectUsingWidths(&rcFullCalories, rcFrameCalories.left +
	    (LEFT_INDENT * 2),
	rcFrameCalories.top + 10, RECT_WIDTH(rcFrameCalories) -
	    (LEFT_INDENT * 4),
	16);

    SetRectEmpty(&rcHighlight);


    CopyRect(&rcEmptyCalories, &rcFullCalories);

    /*
     * Set rectangle for calorie text box. Only the upper left corner is
     * used for drawing the text, but the entire box is used for erasing
     * the text, hence the generous width of the box (width * 3)
     */

    uWidth = LOWORD(GetTextExtent(hdcClient, pszCalories, strlen(pszCalories)));
    SetRectUsingWidths(&rcCalorieText,
	rcFrameCalories.left + (RECT_WIDTH(rcFrameCalories) / 2) - uWidth,
	rcFullCalories.bottom + 10, (uWidth * 3), nStandardCharHeight);

    // Create the three radio buttons

    ahwndDlg[INDEX_HWND_RADIO_CHOCOLATE] =
	CreateWindow("BUTTON", GetStringResource(IDS_ICE_CREAM1),
	WS_CHILD | BS_RADIOBUTTON,
	rcFrameRadio.left + LEFT_INDENT, rcFrameRadio.top + 12,
	RADIO_WIDTH, RADIO_HEIGHT,
	hwndClient, (HMENU) ID_RADIO_CHOCOLATE, hinstApp, NULL);

    ahwndDlg[INDEX_HWND_RADIO_STRAWBERRY] =
	CreateWindow("BUTTON", GetStringResource(IDS_ICE_CREAM2),
	WS_CHILD | BS_RADIOBUTTON, rcFrameRadio.left + LEFT_INDENT,
	rcFrameRadio.top + 12 + VERTICAL_TEXT_SPACING + RADIO_HEIGHT,
	RADIO_WIDTH, RADIO_HEIGHT,
	hwndClient, (HMENU) ID_RADIO_STRAWBERRY, hinstApp, NULL);

    ahwndDlg[INDEX_HWND_RADIO_VANILLA] =
	CreateWindow("BUTTON", GetStringResource(IDS_ICE_CREAM3),
	WS_CHILD | BS_RADIOBUTTON, rcFrameRadio.left + LEFT_INDENT,
	rcFrameRadio.top + 12 + (VERTICAL_TEXT_SPACING + RADIO_HEIGHT) * 2,
	RADIO_WIDTH, RADIO_HEIGHT,
	hwndClient, (HMENU) ID_RADIO_VANILLA, hinstApp, NULL);

    CreateTeachShowButtons(rcFrameRadio.left + LEFT_INDENT,
	rcFrameRadio.top + 12 +
	    (VERTICAL_TEXT_SPACING + RADIO_HEIGHT) * 2 + RADIO_HEIGHT,
	ID_RADIO_VANILLA, INDEX_HWND_RADIO_VANILLA);

    // Create the two check boxes

    ahwndDlg[INDEX_HWND_SAUCE] =
	CreateWindow("BUTTON", GetStringResource(IDS_SAUCE),
	WS_CHILD | BS_CHECKBOX,
	rcFrameCheck.left + LEFT_INDENT,
	rcFrameCheck.bottom - (VERTICAL_TEXT_SPACING + RADIO_HEIGHT) * 4,
	RADIO_WIDTH, RADIO_HEIGHT,
	hwndClient, (HMENU) ID_SAUCE, hinstApp, NULL);

    ahwndDlg[INDEX_HWND_NUTS] =
	CreateWindow("BUTTON", GetStringResource(IDS_NUTS),
	WS_CHILD | BS_CHECKBOX,
	rcFrameCheck.left + LEFT_INDENT,
	rcFrameCheck.bottom - (VERTICAL_TEXT_SPACING + RADIO_HEIGHT) * 3,
	RADIO_WIDTH, RADIO_HEIGHT,
	hwndClient, (HMENU) ID_NUTS, hinstApp, NULL);

    CreateTeachShowButtons(rcFrameCheck.left + LEFT_INDENT,
	rcFrameCheck.bottom - (VERTICAL_TEXT_SPACING + RADIO_HEIGHT) * 2,
	ID_NUTS, INDEX_HWND_NUTS);

    // Create the spin button and edit control

    ahwndDlg[INDEX_HWND_SCOOP_EDIT] =
	CreateWindow("EDIT", "1", WS_CHILD | WS_BORDER,
	rcFrameSpin.left + LEFT_INDENT, rcFrameSpin.top + 10,
	SPIN_EDIT_WIDTH, SPIN_EDIT_HEIGHT,
	hwndClient, (HMENU) ID_SCOOP_EDIT, hinstApp, NULL);

    ahwndDlg[INDEX_HWND_SCOOP_ARROW] =
	CreateWindow("cparrow", txtZeroLength, WS_CHILD,
	rcFrameSpin.left + LEFT_INDENT + SPIN_EDIT_WIDTH, rcFrameSpin.top + 10,
	SPIN_ARROW_WIDTH, SPIN_ARROW_HEIGHT, hwndClient,
	(HMENU) ID_SCOOP_ARROW, hinstApp, NULL);

    CreateTeachShowButtons(rcFrameSpin.left + LEFT_INDENT,
	rcFrameSpin.top + 10 + SPIN_EDIT_HEIGHT,
	ID_SCOOP_EDIT, INDEX_HWND_SCOOP_EDIT);

    // Create the combo box

    ahwndDlg[INDEX_HWND_COMBOBOX] =
	CreateWindow("COMBOBOX", txtZeroLength,
	WS_CHILD | WS_BORDER | WS_VSCROLL |
	    CBS_DROPDOWNLIST | CBS_AUTOHSCROLL | CBS_SORT,
	rcFrameCombo.left + LEFT_INDENT, rcFrameCombo.top + 10,
	uWidthCombo, COMBOBOX_HEIGHT, hwndClient, (HMENU) ID_COMBOBOX,
	hinstApp, NULL);

    CreateTeachShowButtons(rcFrameCombo.left + LEFT_INDENT,
	rcFrameCombo.top + 10 + COMBOBOX_HEIGHT - 11,
	ID_COMBOBOX, INDEX_HWND_COMBOBOX);

    // Add identical strings to drop-down combo box

    for (wContext = IDS_LB_STRING1; wContext <= IDS_LB_STRING12; wContext++) {
	apszToppings[wContext - IDS_LB_STRING1] =
	    AllocateResourceString(wContext);
	idComboBox_AddString(ID_COMBOBOX,
	    apszToppings[wContext - IDS_LB_STRING1]);
    }

    // Check the chocolate button by default

    idButton_SetCheck(ID_RADIO_CHOCOLATE, TRUE);
    idComboBox_SetCurSel(ID_COMBOBOX, 0);

    for (i = INDEX_HWND_COMBOBOX; i < MAX_DIALOG_CONTROLS; i++)
	ShowWindow(ahwndDlg[i], SW_SHOW);

    // Redraw the entire window

    InvalidateRect(hwndClient, NULL, TRUE);
    return TRUE;
}

/***************************************************************************

    FUNCTION:	CreateTeachShowButtons

    PURPOSE:	Create Teach and Show buttons underneath the control

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	14-Aug-1991 [ralphw]
	24-Oct-1991 [ralphw]
	    Button widths must be dynamic so that they will change size when
	    the button's text is internationalized.

***************************************************************************/

#define BUSY_BTN_HORZ_PADDING 5 	// space from text to sides

static void _pascal NEAR CreateTeachShowButtons(int left, int bottom,
    UINT id, UINT index)
{
    int cbTeach, cbShow, nWidthBtn;
    PSTR psz;
    SZ szShow[80];

    strcpy(szShow, GetStringResource(IDS_BTN_DEMO));
    cbShow = (int) LOWORD(GetTextExtent(hdcClient, szShow, strlen(szShow)));
    psz = GetStringResource(IDS_BTN_TEACH);
    cbTeach = (int) LOWORD(GetTextExtent(hdcClient, psz, strlen(psz)));

    nWidthBtn = max(cbShow, cbTeach) + (BUSY_BTN_HORZ_PADDING * 2);

    ahwndDlg[index + 1] = CreateWindow("BUTTON",
	psz,	// leftover from calculation above
	WS_CHILD | BS_PUSHBUTTON,
	left, bottom + VERT_BUTTON_SPACE, nWidthBtn, cbBtnHeight,
	hwndClient, (HMENU) (id + 1), hinstApp, NULL);

    ahwndDlg[index + 2] = CreateWindow("BUTTON", szShow,
	WS_CHILD | BS_PUSHBUTTON,
	(left + nWidthBtn) + BTN_SEPARATION, bottom + VERT_BUTTON_SPACE,
	nWidthBtn, cbBtnHeight,
	hwndClient, (HMENU) (id + 2), hinstApp, NULL);
}

/***************************************************************************

    FUNCTION:	GetToppingCalories

    PURPOSE:	Returns the number of calories from the specified combo box

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	15-Aug-1991 [ralphw]

***************************************************************************/


static UINT _pascal NEAR GetToppingCalories(void)
{
    SZ szBuf[80];
    int i;

    wndComboBox_GetText(ahwndDlg[INDEX_HWND_COMBOBOX],
	szBuf, sizeof(szBuf));

    for (i = 0; i < MAX_TOPPINGS; i++) {
	if (stricmp(szBuf, apszToppings[i]) == 0)
	    break;
    }

    if (i < MAX_TOPPINGS)
	return auToppingCalories[i];
    else if (szBuf[0] != '\0')
	return 500;
    else
	return 0;
}


/***************************************************************************

    FUNCTION:	GetIceCreamCalories

    PURPOSE:	Get the ice cream calories from the radio and check buttons

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	15-Aug-1991 [ralphw]

***************************************************************************/

static UINT _pascal NEAR GetIceCreamCalories(void)
{
    UINT cCalories = 0;
    HWND hwndDlg = hwndClient;
    BOOL fTranslated;

    if (wndButton_GetCheck(ahwndDlg[INDEX_HWND_RADIO_CHOCOLATE]))
	cCalories = auIceCreamCalories[0];
    else if (wndButton_GetCheck(
	    ahwndDlg[INDEX_HWND_RADIO_STRAWBERRY]))
	cCalories = auIceCreamCalories[1];
    else if (wndButton_GetCheck(ahwndDlg[INDEX_HWND_RADIO_VANILLA]))
	cCalories = auIceCreamCalories[2];

    cScoops = GetDlgItemInt(hwndClient, ID_SCOOP_EDIT, &fTranslated,
	FALSE);
    cCalories *= cScoops;

    if (idButton_GetCheck(ID_SAUCE))
	cCalories += 123;
    if (idButton_GetCheck(ID_NUTS))
	cCalories += 90;

    return cCalories;
}


/***************************************************************************

    FUNCTION:	ProcessBusyBoxControl

    PURPOSE:	Process messages from the various dialog controls

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	15-Aug-1991 [ralphw]

***************************************************************************/

void _pascal ProcessBusyBoxControl(UINT id, UINT uNotifyMsg)
{
    HWND hwndDlg = hwndClient;

    if (fDrawCue)
	RemoveCueMsg();

    switch (id) {
	case ID_SCOOP_EDIT:
	    InvalidateRect(hwndClient, &rcCalorieText, FALSE);
	    if (fsBusyHint != BUSY_HINT_NONE && fsBusyHint != BUSY_HINT_SPIN)
		ChangeBusyHint();
	    break;

	case ID_COMBOBOX:
	    if (uNotifyMsg == CBN_SELCHANGE || uNotifyMsg == CBN_EDITUPDATE)
		InvalidateRect(hwndClient, &rcCalorieText, FALSE);
	    if (fsBusyHint != BUSY_HINT_NONE && fsBusyHint != BUSY_HINT_COMBO)
		ChangeBusyHint();
	    break;

	case ID_RADIO_CHOCOLATE:
	    if (uNotifyMsg == BN_CLICKED) {

		// Check this one, and uncheck the other two

		idButton_SetCheck(ID_RADIO_CHOCOLATE, TRUE);
		idButton_SetCheck(ID_RADIO_STRAWBERRY, FALSE);
		idButton_SetCheck(ID_RADIO_VANILLA, FALSE);

		InvalidateRect(hwndClient, &rcCalorieText, FALSE);
	    }
	    if (fsBusyHint != BUSY_HINT_NONE && fsBusyHint != BUSY_HINT_RADIO)
		ChangeBusyHint();
	    break;

	case ID_RADIO_STRAWBERRY:
	    if (uNotifyMsg == BN_CLICKED) {

		// Check this one, and uncheck the other two

		idButton_SetCheck(ID_RADIO_CHOCOLATE, FALSE);
		idButton_SetCheck(ID_RADIO_STRAWBERRY, TRUE);
		idButton_SetCheck(ID_RADIO_VANILLA, FALSE);

		InvalidateRect(hwndClient, &rcCalorieText, FALSE);
	    }
	    if (fsBusyHint != BUSY_HINT_NONE && fsBusyHint != BUSY_HINT_RADIO)
		ChangeBusyHint();
	    break;

	case ID_RADIO_VANILLA:
	    if (uNotifyMsg == BN_CLICKED) {

		// Check this one, and uncheck the other two

		idButton_SetCheck(ID_RADIO_CHOCOLATE, FALSE);
		idButton_SetCheck(ID_RADIO_STRAWBERRY, FALSE);
		idButton_SetCheck(ID_RADIO_VANILLA, TRUE);

		InvalidateRect(hwndClient, &rcCalorieText, FALSE);
	    }
	    if (fsBusyHint != BUSY_HINT_NONE && fsBusyHint != BUSY_HINT_RADIO)
		ChangeBusyHint();
	    break;

	case ID_SAUCE:
	    if (uNotifyMsg == BN_CLICKED) {
		idButton_SetCheck(ID_SAUCE,
		    (idButton_GetCheck(ID_SAUCE) ? FALSE : TRUE));
		InvalidateRect(hwndClient, &rcCalorieText, FALSE);
	    }
	    if (fsBusyHint != BUSY_HINT_NONE && fsBusyHint != BUSY_HINT_CHECK)
		ChangeBusyHint();
	    break;

	case ID_NUTS:
	    if (uNotifyMsg == BN_CLICKED) {
		idButton_SetCheck(ID_NUTS,
		    (idButton_GetCheck(ID_NUTS) ? FALSE : TRUE));
		InvalidateRect(hwndClient, &rcCalorieText, FALSE);
	    }
	    if (fsBusyHint != BUSY_HINT_NONE && fsBusyHint != BUSY_HINT_CHECK)
		ChangeBusyHint();
	    break;

	case ID_TEACH_COMBOBOX:
	    RemoveTextWindowFrame();
	    SetBusyHint(BUSY_HINT_COMBO);
	    DoStandardTextWindow(IDH_HINT_COMBO);
	    iScreen = SCREEN_FOCUS_EXPLAIN;
	    break;

	case ID_SHOW_COMBOBOX:
	    if (fsBusyHint != BUSY_HINT_NONE && fsBusyHint != BUSY_HINT_COMBO)
		ChangeBusyHint();
	    doBusyShowMe(ID_SHOW_COMBOBOX);
	    break;

	case ID_TEACH_RADIO:
	    RemoveTextWindowFrame();
	    SetBusyHint(BUSY_HINT_RADIO);
	    DoStandardTextWindow(IDH_HINT_RADIO);
	    iScreen = SCREEN_FOCUS_EXPLAIN;
	    break;

	case ID_SHOW_RADIO:
	    if (fsBusyHint != BUSY_HINT_NONE && fsBusyHint != BUSY_HINT_RADIO)
		ChangeBusyHint();
	    doBusyShowMe(ID_SHOW_RADIO);
	    break;

	case ID_TEACH_CHECK:
	    RemoveTextWindowFrame();
	    SetBusyHint(BUSY_HINT_CHECK);
	    DoStandardTextWindow(IDH_HINT_CHECKBOX);
	    iScreen = SCREEN_FOCUS_EXPLAIN;
	    break;

	case ID_SHOW_CHECK:
	    if (fsBusyHint != BUSY_HINT_NONE && fsBusyHint != BUSY_HINT_CHECK)
		ChangeBusyHint();
	    doBusyShowMe(ID_SHOW_CHECK);
	    break;

	case ID_TEACH_SCOOPS:
	    RemoveTextWindowFrame();
	    SetBusyHint(BUSY_HINT_SPIN);
	    DoStandardTextWindow(IDH_HINT_SPINBUTTON);
	    iScreen = SCREEN_FOCUS_EXPLAIN;
	    break;

	case ID_SHOW_SCOOPS:
	    if (fsBusyHint != BUSY_HINT_NONE && fsBusyHint != BUSY_HINT_SPIN)
		ChangeBusyHint();
	    doBusyShowMe(ID_SHOW_SCOOPS);
	    break;
    }
}


/***************************************************************************

    FUNCTION:	DestroyBusyBox

    PURPOSE:	Destroy all windows, free all memory

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	15-Aug-1991 [ralphw]

***************************************************************************/

void _pascal DestroyBusyBox(void)
{
    int i;

    for (i = INDEX_HWND_COMBOBOX; i < MAX_DIALOG_CONTROLS; i++) {
	if (ahwndDlg[i] != NULL) {
	    DestroyWindow(ahwndDlg[i]);
	    ahwndDlg[i] = NULL;
	}
    }

    for (i = 0; i < MAX_TOPPINGS; i++) {
	if (apszToppings[i] != NULL) {
	    LocalFree((HLOCAL) apszToppings[i]);
	    apszToppings[i] = NULL;
	}
    }

    fBusyBox = FALSE;

    // If one is non-null, then they are all non-null

    if (pszIceCreamTitle != NULL) {
	LocalFree((HLOCAL) pszIceCreamTitle);
	LocalFree((HLOCAL) pszCalories);
	LocalFree((HLOCAL) pszToppingTitle);
	LocalFree((HLOCAL) pszScoops);
	LocalFree((HLOCAL) pszScoops);
	LocalFree((HLOCAL) pszCheckTitle);
	LocalFree((HLOCAL) pszSpinTitle);
	pszIceCreamTitle = NULL;
    }
}

void _pascal ScrollArrowControl(WPARAM wParam)
{
    SZ szBuf[3];

    cScoops = ArrowVScrollProc((UINT) wParam, cScoops, &AVS);
    sprintf(szBuf, "%d", cScoops);
    SetWindowText(ahwndDlg[INDEX_HWND_SCOOP_EDIT], szBuf);
}


/***************************************************************************

    FUNCTION:	RePaintBusyBox

    PURPOSE:	Repaint the various text portions of the busy box screen

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	20-Sep-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR DrawOurFrameRect(HDC hdc, PRECT prc);

void _pascal RePaintBusyBox(const PPAINTSTRUCT pps)
{
    RECT rc;
    SZ szBuf[50];
    UINT cCalories;

    if (IsRectInRect(&rcFrameCalories, &pps->rcPaint))
	DrawOurFrameRect(pps->hdc, &rcFrameCalories);
    if (IsRectInRect(&rcFrameRadio, &pps->rcPaint))
	DrawOurFrameRect(pps->hdc, &rcFrameRadio);
    if (IsRectInRect(&rcFrameCheck, &pps->rcPaint))
	DrawOurFrameRect(pps->hdc, &rcFrameCheck);
    if (IsRectInRect(&rcFrameSpin, &pps->rcPaint))
	DrawOurFrameRect(pps->hdc, &rcFrameSpin);
    if (IsRectInRect(&rcFrameCombo, &pps->rcPaint))
	DrawOurFrameRect(pps->hdc, &rcFrameCombo);

    if (!IsRectEmpty(&rcHighlight))
	DrawHighlightRect(pps->hdc, &rcHighlight);

    TextOut(pps->hdc, rcFrameRadio.left + LEFT_INDENT,
	rcFrameRadio.top - (nStandardCharHeight / 2),
	pszIceCreamTitle, strlen(pszIceCreamTitle));
    TextOut(pps->hdc, rcFrameCombo.left + LEFT_INDENT,
	rcFrameCombo.top - (nStandardCharHeight / 2),
	pszToppingTitle, strlen(pszToppingTitle));
    TextOut(pps->hdc, rcFrameCheck.left + LEFT_INDENT,
	rcFrameCheck.top - (nStandardCharHeight / 2),
	pszCheckTitle, strlen(pszCheckTitle));
    TextOut(pps->hdc, rcFrameSpin.left + LEFT_INDENT,
	rcFrameSpin.top - (nStandardCharHeight / 2),
	pszSpinTitle, strlen(pszSpinTitle));

    GetWindowRect(ahwndDlg[INDEX_HWND_SCOOP_ARROW], &rc);
    ScreenRectToClientRect(hwndClient, &rc);
    TextOut(pps->hdc, rc.right + LEFT_INDENT,
	rc.top + (RECT_HEIGHT(rc) / 2) - (nStandardCharHeight / 2), pszScoops,
	strlen(pszScoops));

    cCalories = (GetToppingCalories() + GetIceCreamCalories());

    rcFullCalories.right = rcFullCalories.left + cCalories / 7;
    if (rcFullCalories.right > rcEmptyCalories.right)
	rcFullCalories.right = rcEmptyCalories.right;
    rcEmptyCalories.left = rcFullCalories.right;
    FillRect(hdcClient, &rcFullCalories, hbrCueBorder);
    FillRect(hdcClient, &rcEmptyCalories, hbrWhite);

    // Draw a frame around the entire area

    rcEmptyCalories.left = rcFullCalories.left;
    FrameRect(hdcClient, &rcEmptyCalories, hbrBlack);
    InflateRect(&rcEmptyCalories, 1, 1);
    FrameRect(hdcClient, &rcEmptyCalories, hbrBlack);
    InflateRect(&rcEmptyCalories, -1, -1);

    FillRect(hdcClient, &rcCalorieText, hbrWhite);

    sprintf(szBuf, "%u %s", cCalories, pszCalories);
    TextOut(hdcClient, rcCalorieText.left, rcCalorieText.top, szBuf,
	strlen(szBuf));
}


/***************************************************************************

    FUNCTION:	DrawOurFrameRect

    PURPOSE:	Draw a frame, filled with white

    PARAMETERS:
	prc	rectangle of the frame
	hdc	DC to draw into

    RETURNS:	None

    COMMENTS:
	The background of the screen is dithered, so we must specifically
	fill the interior with white.

    MODIFICATION DATES:
	21-Jan-1992 [ralphw]

***************************************************************************/

static void _pascal NEAR DrawOurFrameRect(HDC hdc, PRECT prc)
{
    RECT rc;

    CopyRect(&rc, prc);
    InflateRect(&rc, -1, -1);
    FillRect(hdc, &rc, hbrWhite);	// fill the interior with white
    InflateRect(&rc, 1, 1);
    FrameRect(hdc, &rc, hbrBlack);	// draw the frame
}

/***************************************************************************

    FUNCTION:	ChangeBusyHint

    PURPOSE:	Change the hint text back to the generic busy box text

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	06-Nov-1991 [ralphw]

***************************************************************************/

void _pascal ChangeBusyHint(void)
{
    PSTR psz;

    RemoveTextWindowFrame();
    if (fDrawCue)
	RemoveCueMsg();

    if (fsBusyHint != BUSY_HINT_NONE) {
	psz = GetStringResource(IDS_BTN_NEXT_TOPIC);
	HidePromptButtons();
	SetWindowText(hwndContinue, psz);
	MoveWindow(hwndContinue, 0, 0,
	    LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) +
		BTN_HORZ_PADDING,
	    cbBtnHeight, FALSE);
    }

    DoStandardTextWindow(IDH_BUSYBOX_INTRO);
    InvalidateTextWindow();
    iScreen = SCREEN_FOCUS_EXPLAIN;
    fsBusyHint = BUSY_HINT_NONE;
    if (!IsRectEmpty(&rcHighlight)) {
	InvalidateRect(hwndClient, &rcHighlight, TRUE);
	SetRectEmpty(&rcHighlight);
    }
}


/***************************************************************************

    FUNCTION:	SetBusyHint

    PURPOSE:	Change the <Next Topic> button to <Continue>

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	06-Nov-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR SetBusyHint(UINT iHint)
{
    PSTR psz;

    if (fsBusyHint == BUSY_HINT_NONE) {
	psz = GetStringResource(IDS_BTN_CONTINUE);
	HidePromptButtons();
	SetWindowText(hwndContinue, psz);
	MoveWindow(hwndContinue, 0, 0,
	    LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) +
		BTN_HORZ_PADDING,
	    cbBtnHeight, FALSE);
    }
    fsBusyHint = iHint;
    if (!IsRectEmpty(&rcHighlight))
	InvalidateRect(hwndClient, &rcHighlight, TRUE);

    switch (fsBusyHint) {
	case BUSY_HINT_RADIO:
	    SetHighlightRect(&rcFrameRadio);
	    break;

	case BUSY_HINT_CHECK:
	    SetHighlightRect(&rcFrameCheck);
	    break;

	case BUSY_HINT_SPIN:
	    SetHighlightRect(&rcFrameSpin);
	    break;

	case BUSY_HINT_COMBO:
	    SetHighlightRect(&rcFrameCombo);
	    break;
    }
}

/***************************************************************************

    FUNCTION:	SetHighlightRect

    PURPOSE:	Set the highlighted rectangle

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	07-Nov-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR SetHighlightRect(PRECT prc)
{
    CopyRect(&rcHighlight, prc);

    InflateRect(&rcHighlight, HIGHLIGHT_WIDTH - 1, HIGHLIGHT_WIDTH - 1);
    InvalidateRect(hwndClient, &rcHighlight, FALSE);
}

/***************************************************************************

    FUNCTION:	DrawHighlightRect

    PURPOSE:	Draw a highlight frame rectangle

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	07-Nov-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR DrawHighlightRect(HDC hdc, PRECT prc)
{
    RECT rc;
    int i;

    CopyRect(&rc, prc);

    for (i = 0; i < HIGHLIGHT_WIDTH; i++) {
	FrameRect(hdc, &rc, hbrCueBorder);
	InflateRect(&rc, -1, -1);
    }
}
