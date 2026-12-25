// String constant definitions. WARNING -- all string constants MUST be
// greater then the IDS_FIRST_STRING value. This number is used to
// distinguish between strings in the strtable.rc file versus strings in the
// database.

#define IDS_FIRST_STRING		5001

#define IDS_INSUFICIENT_RESOURCES	5002
#define IDS_FATAL_ERROR 		5003
#define IDS_KEYS			5004

#define IDS_EXIT_BUTTON 		5007


#define IDS_CANT_OPEN_DATABASE		5010
#define IDS_TXT_DATABASE		5011

#define IDS_REQUESTED_FILE_SIZE 	5013
#define IDS_INSUFFICIENT_MEMORY 	5014

#define IDS_ENTER_TO_EXIT		5016
#define IDS_NLIST_TEMPLATE		5017


#define IDS_RADIO_TITLE 		5020

// IDS_ values 5021-5050 are reserved for busy box (see busybox.h)

#define IDS_NAV_BACK			5051
#define IDS_NAV_MENU			5052
#define IDS_NAV_FORWARD 		5053
#define IDS_BTN_CONTINUE		5054
#define IDS_BTN_INSTRUCTIONS		5055
#define IDS_BTN_DEMO			5056


#define IDS_MAIN_GROUP_TITLE		5071
#define IDS_ACC_GROUP_TITLE		5072


#define IDS_WINDOWS_SECTION		5075
#define IDS_DBL_CLICK_SPEED		5076


#define IDS_COLON_SEPARATOR		5079

// Following four must remain in sequence

#define IDS_CALC			5080
#define IDS_CLOCK			5081
#define IDS_WRITE_TITLE 		5082
#define IDS_CALENDAR			5083

#define IDS_FILENAME1			5084
#define IDS_FILENAME2			5085
#define IDS_FILENAME3			5086

#define IDS_OPEN_DLG_TITLE		5087

#define IDS_BTN_TEACH			5091

#ifdef PRIVATE
#define IDS_ARIAL			5094
#endif
#define IDS_HELV			5095
#define IDS_TMS_RMN			5096

#define IDS_MENU_HELP			5097

// Following must be in order

#define IDS_MENU_EDIT			5100
#define IDS_MENU_CHARACTER		5101
#define IDS_MENU_PARAGRAPH		5102

#define IDS_MENU_FILE			5104
#define IDS_MENU_OPTIONS		5105
#define IDS_MENU_WINDOW 		5106

// ************************ End of String Resouces *************************

#define ID_GROUP_ICON		 99
#define ID_TUTOR_ICON		100
#define ID_PROGMAN_ICON 	110
#define IDBMP_LTGRAY		111

#define IDBMP_BLKBRUSH		113
#define IDCUR_CLICKED		114
#define IDCUR_MOU_POINTER	115
#define IDCUR_TOP_SIZE		116
#define IDCUR_SIDE_SIZE 	117

#define IDBMP_DYELLOW		118
#define IDBMP_DGRAY		119

// following id values must be kept in numerical order

#define FIRST_ICON		ID_CALC_ICON
#define ID_CALC_ICON		101
#define ID_CLOCK_ICON		102
#define ID_WRITE_ICON		103
#define ID_CALENDAR_ICON	104
#define ID_CARDFILE_ICON	105

#define IDBTN_BACK		206
#define IDBTN_MENU		207
#define IDBTN_FORWARD		208
#define IDBTN_CONTINUE		209
#define IDBTN_INSTRUCTIONS	210
#define IDBTN_SHOWME		211

// Following three ID's must be consecutive

#define IDBTN_GO_ON		213
#define IDBTN_REPEAT_MOUSE	214
#define IDBTN_EXIT_TUTORIAL	215

#define IDBTN_RETURN		216
#define IDBTN_PRACTICE		217

#define IDBTN_RESTART		218

#define IDDLG_SELECT_LESSON	1000

#define IDM_WRITEMENU		5000
#define IDM_OPEN		5001
#define IDM_INVALID		5002

// Program Manager Menu Command Defines

#define IDPGM_PROGMANMENU	10000

#ifndef LBS_DISABLENOSCROLL
#define LBS_DISABLENOSCROLL     0x1000L
#endif
