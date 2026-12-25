// Header file for dialog-box controls (busy box)

// The following LB constants must be in numerical order

#define IDS_LB_STRING1		5021
#define IDS_LB_STRING2		5022
#define IDS_LB_STRING3		5023
#define IDS_LB_STRING4		5024
#define IDS_LB_STRING5		5025
#define IDS_LB_STRING6		5026
#define IDS_LB_STRING7		5027
#define IDS_LB_STRING8		5028
#define IDS_LB_STRING9		5029
#define IDS_LB_STRING10 	5030
#define IDS_LB_STRING11 	5031
#define IDS_LB_STRING12 	5032

#define IDS_CALORIES		5038
#define IDS_COMBO_TITLE 	5039
#define IDS_CHECK_TITLE 	5040
#define IDS_SPIN_BUTTON_TITLE	5041
#define IDS_SCOOPS		5042

#define FIRST_BUSY_ID		ID_COMBOBOX
#define LAST_BUSY_ID		ID_SHOW_SCOOPS

#define ID_COMBOBOX		110
#define ID_TEACH_COMBOBOX	111
#define ID_SHOW_COMBOBOX	112
#define ID_DROPCOMBOBOX 	113
#define ID_TEACH_DROP_COMBOBOX	114
#define ID_SHOW_DROP_COMBOBOX	115
#define ID_RADIO_CHOCOLATE	116
#define ID_RADIO_STRAWBERRY	117
#define ID_RADIO_VANILLA	118
#define ID_TEACH_RADIO		119
#define ID_SHOW_RADIO		120
#define ID_SAUCE		121
#define ID_NUTS 		122
#define ID_TEACH_CHECK		123
#define ID_SHOW_CHECK		124
#define ID_SCOOP_ARROW		125
#define ID_SCOOP_EDIT		126
#define ID_TEACH_SCOOPS 	127
#define ID_SHOW_SCOOPS		128

// leave space for Teach and Show windows

#define INDEX_HWND_COMBOBOX		0

#define INDEX_HWND_RADIO_CHOCOLATE	6
#define INDEX_HWND_RADIO_STRAWBERRY	7
#define INDEX_HWND_RADIO_VANILLA	8
#define INDEX_HWND_SAUCE		11
#define INDEX_HWND_NUTS 	   12
#define INDEX_HWND_SCOOP_ARROW		15
#define INDEX_HWND_SCOOP_EDIT		16

#define BUSY_HINT_NONE		0
#define BUSY_HINT_RADIO 	1
#define BUSY_HINT_CHECK 	2
#define BUSY_HINT_SPIN		3
#define BUSY_HINT_COMBO 	4

#define MAX_DIALOG_CONTROLS	19	// must include Teach and Show buttons

#define VERT_BUTTON_SPACE	 5
#define BUTTON_WIDTH		64

#define COMBOBOX_HEIGHT 	100

#define FRAME_LEFT 286

// Radio buttons and check boxes are given the same height and width

#define RADIO_WIDTH	(uWidthGroup - 10)
#define RADIO_HEIGHT	(nStandardCharHeight + 2)

#define SPIN_ARROW_WIDTH	14
#define SPIN_ARROW_HEIGHT	SPIN_EDIT_HEIGHT
#define SPIN_EDIT_WIDTH 	20
#define SPIN_EDIT_HEIGHT	(f8514 ? 26 : 22)

extern HWND ahwndDlg[MAX_DIALOG_CONTROLS];

void _pascal ProcessBusyBoxControl(UINT id, UINT uNotifyMsg);
void _pascal ScrollArrowControl(WPARAM wParam);
int  _pascal ArrowVScrollProc(UINT uScroll, int nCurrent, ARROWVSCROLL *pAVS);
