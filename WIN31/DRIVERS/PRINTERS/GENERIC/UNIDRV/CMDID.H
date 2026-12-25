//--------------------------------------------------------------------------
// Filename: cmdindex.h
//
// This file contains constants defined for indicies of PDEVICE.rgocd[].
// It is used as the second parameter of WriteChannel(). If a mini driver
// wants to call-back WriteChannel(), it must include this file.
//
// Created: 10/11/90	zhanw
//--------------------------------------------------------------------------

// !!! must use parentheses around constants to avoid errors in potential
// expansions.

//****************
// basic commands:
//****************
// --- from RESOLUTION:
#define CMD_RES_FIRST	 0					    // 0
#define CMD_RES_SELECTRES	    CMD_RES_FIRST + RES_OCD_SELECTRES	    // 0
#define CMD_RES_BEGINGRAPHICS	    CMD_RES_FIRST + RES_OCD_BEGINGRAPHICS   // 1
#define CMD_RES_ENDGRAPHICS	    CMD_RES_FIRST + RES_OCD_ENDGRAPHICS     // 2
#define CMD_RES_SENDBLOCK	    CMD_RES_FIRST + RES_OCD_SENDBLOCK	    // 3
#define CMD_RES_ENDBLOCK	    CMD_RES_FIRST + RES_OCD_ENDBLOCK	    // 4
#define CMD_RES_LAST	(CMD_RES_FIRST + RES_OCD_MAX - 1)	    // 4

// --- from COMPRESSMODE
#define CMD_CMP_FIRST	(CMD_RES_LAST + 1)			    // 5
#define CMD_CMP_BEGIN		    CMD_CMP_FIRST + CMP_OCD_BEGIN	    // 5
#define CMD_CMP_END		    CMD_CMP_FIRST + CMP_OCD_END 	    // 6
#define CMD_CMP_LAST	(CMD_CMP_FIRST + CMP_OCD_MAX - 1)	    // 6

// --- from PAGECONTROL structure
#define CMD_PC_FIRST	(CMD_CMP_LAST + 1)			    // 7
#define CMD_PC_BEGIN_DOC	    CMD_PC_FIRST + PC_OCD_BEGIN_DOC	    // 7
#define CMD_PC_BEGIN_PAGE	    CMD_PC_FIRST + PC_OCD_BEGIN_PAGE	    // 8
#define CMD_PC_DUPLEX_ON	    CMD_PC_FIRST + PC_OCD_DUPLEX_ON	    // 9
#define CMD_PC_ENDDOC		    CMD_PC_FIRST + PC_OCD_ENDDOC	    // 10
#define CMD_PC_ENDPAGE		    CMD_PC_FIRST + PC_OCD_ENDPAGE	    // 11
#define CMD_PC_DUPLEX_OFF	    CMD_PC_FIRST + PC_OCD_DUPLEX_OFF	    // 12
#define CMD_PC_ABORT		    CMD_PC_FIRST + PC_OCD_ABORT 	    // 13
#define CMD_PC_PORTRAIT 	    CMD_PC_FIRST + PC_OCD_PORTRAIT	    // 14
#define CMD_PC_ORIENTATION	    CMD_PC_PORTRAIT
#define CMD_PC_LANDSCAPE	    CMD_PC_FIRST + PC_OCD_LANDSCAPE	    // 15
#define CMD_PC_MULT_COPIES	    CMD_PC_FIRST + PC_OCD_MULT_COPIES	    // 16
#define CMD_PC_DUPLEX_VERT	    CMD_PC_FIRST + PC_OCD_DUPLEX_VERT	    // 17
#define CMD_PC_DUPLEX_HORZ	    CMD_PC_FIRST + PC_OCD_DUPLEX_HORZ	    // 18
#define CMD_PC_SETCOLORMODE	    CMD_PC_FIRST + PC_OCD_SETCOLORMODE	    // 19
#define CMD_PC_LAST	(CMD_PC_FIRST + PC_OCD_MAX - 1) 	    // 20


// --- from CURSORMOVE
#define CMD_CM_FIRST	    (CMD_PC_LAST + 1)			    // 21
#define CMD_CM_XM_ABS		    CMD_CM_FIRST + CM_OCD_XM_ABS	    // 21
#define CMD_CM_XM_REL		    CMD_CM_FIRST + CM_OCD_XM_REL	    // 22
#define CMD_CM_XM_RELLEFT	    CMD_CM_FIRST + CM_OCD_XM_RELLEFT	    // 23
#define CMD_CM_YM_ABS		    CMD_CM_FIRST + CM_OCD_YM_ABS	    // 24
#define CMD_CM_YM_REL		    CMD_CM_FIRST + CM_OCD_YM_REL	    // 25
#define CMD_CM_YM_RELUP 	    CMD_CM_FIRST + CM_OCD_YM_RELUP	    // 26
#define CMD_CM_YM_LINESPACING	    CMD_CM_FIRST + CM_OCD_YM_LINESPACING    // 27
#define CMD_CM_XY_REL		    CMD_CM_FIRST + CM_OCD_XY_REL	    // 28
#define CMD_CM_XY_ABS		    CMD_CM_FIRST + CM_OCD_XY_ABS	    // 29
#define CMD_CM_CR		    CMD_CM_FIRST + CM_OCD_CR		    // 30
#define CMD_CM_LF		    CMD_CM_FIRST + CM_OCD_LF		    // 31
#define CMD_CM_FF		    CMD_CM_FIRST + CM_OCD_FF		    // 32
#define CMD_CM_BS		    CMD_CM_FIRST + CM_OCD_BS		    // 33
#define CMD_CM_UNI_DIR		    CMD_CM_FIRST + CM_OCD_UNI_DIR	    // 34
#define CMD_CM_UNI_DIR_OFF	    CMD_CM_FIRST + CM_OCD_UNI_DIR_OFF	    // 35
#define CMD_CM_PUSH_POS 	    CMD_CM_FIRST + CM_OCD_PUSH_POS	    // 36
#define CMD_CM_POP_POS		    CMD_CM_FIRST + CM_OCD_POP_POS	    // 37
#define CMD_CM_LAST	    (CMD_CM_FIRST + CM_OCD_MAX - 1)	    // 37

// --- from FONTSIMULATION
#define CMD_FS_FIRST	    (CMD_CM_LAST + 1)			    // 38
#define CMD_FS_BOLD_ON		    CMD_FS_FIRST + FS_OCD_BOLD_ON	    // 38
#define CMD_FS_BOLD_OFF 	    CMD_FS_FIRST + FS_OCD_BOLD_OFF	    // 39
#define CMD_FS_ITALIC_ON	    CMD_FS_FIRST + FS_OCD_ITALIC_ON	    // 40
#define CMD_FS_ITALIC_OFF	    CMD_FS_FIRST + FS_OCD_ITALIC_OFF	    // 41
#define CMD_FS_UNDERLINE_ON	    CMD_FS_FIRST + FS_OCD_UNDERLINE_ON	    // 42
#define CMD_FS_UNDERLINE_OFF	    CMD_FS_FIRST + FS_OCD_UNDERLINE_OFF     // 43
#if 1
    #define CMD_FS_DOUBLEUNDERLINE_ON	CMD_FS_FIRST + FS_OCD_DOUBLEUNDERLINE_ON
    #define CMD_FS_DOUBLEUNDERLINE_OFF	CMD_FS_FIRST + FS_OCD_DOUBLEUNDERLINE_OFF
    #define CMD_FS_STRIKETHRU_ON	CMD_FS_FIRST + FS_OCD_STRIKETHRU_ON
    #define CMD_FS_STRIKETHRU_OFF	CMD_FS_FIRST + FS_OCD_STRIKETHRU_OFF
    #define CMD_FS_SET_UNDERLINE_POS	CMD_FS_FIRST + FS_OCD_SET_UNDERLINE_POS
    #define CMD_FS_SET_UNDERLINE_HEIGHT CMD_FS_FIRST + FS_OCD_SET_UNDERLINE_HEIGHT
    #define CMD_FS_PROPSPACE_ON 	CMD_FS_FIRST + FS_OCD_PROPSPACE_ON
    #define CMD_FS_PROPSPACE_OFF	CMD_FS_FIRST + FS_OCD_PROPSPACE_OFF
    #define CMD_FS_SETPITCH		CMD_FS_FIRST + FS_OCD_SETPITCH
    #define CMD_FS_RESETPITCH		CMD_FS_FIRST + FS_OCD_RESETPITCH
    #define CMD_FS_LAST 	(CMD_FS_FIRST + FS_OCD_MAX - 1)
#else
    #define CMD_FS_LAST 	(CMD_FS_FIRST + 5)		     // 43
#endif

// from DEVCOLOR
#define MAX_COLOR_PLANES    4
#define CMD_DC_FIRST	    (CMD_FS_LAST + 1)			     // 44
// #define CMD_DC_TC_BASECMD   CMD_DC_FIRST				       // 44
// #define CMD_DC_TC_FIRST     (CMD_DC_TC_BASECMD + 1)			// 45
#define CMD_DC_TC_FIRST     (CMD_DC_FIRST + 1)			// 45
#define CMD_DC_TC_BLACK 	    CMD_DC_TC_FIRST + DC_TC_BLACK	    // 45
#define CMD_DC_TC_RED		    CMD_DC_TC_FIRST + DC_TC_RED 	    // 46
#define CMD_DC_TC_GREEN 	    CMD_DC_TC_FIRST + DC_TC_GREEN	    // 47
#define CMD_DC_TC_YELLOW	    CMD_DC_TC_FIRST + DC_TC_YELLOW	    // 48
#define CMD_DC_TC_BLUE		    CMD_DC_TC_FIRST + DC_TC_BLUE	    // 49
#define CMD_DC_TC_MAGENTA	    CMD_DC_TC_FIRST + DC_TC_MAGENTA	    // 50
#define CMD_DC_TC_CYAN		    CMD_DC_TC_FIRST + DC_TC_CYAN	    // 51
#define CMD_DC_TC_WHITE 	    CMD_DC_TC_FIRST + DC_TC_WHITE	    // 52
#define CMD_DC_TC_LAST	    (CMD_DC_TC_FIRST + DC_TC_MAX - 1)	     // 52
// #define CMD_DC_GC_BASECMD   (CMD_DC_TC_LAST + 1)			       // 53
// #define CMD_DC_TC_FIRST     (CMD_DC_TC_BASECMD + 1)			// 45
#define CMD_DC_GC_FIRST     (CMD_DC_TC_LAST + 1)		  // 54
#define CMD_DC_GC_PLANE1	    CMD_DC_GC_FIRST + 0 		    // 54
#define CMD_DC_GC_PLANE2	    CMD_DC_GC_FIRST + 1 		    // 55
#define CMD_DC_GC_PLANE3	    CMD_DC_GC_FIRST + 2 		    // 56
#define CMD_DC_GC_PLANE4	    CMD_DC_GC_FIRST + 3 		    // 57
#define CMD_DC_GC_SETCOLORMODE	    CMD_DC_GC_FIRST + MAX_COLOR_PLANES	    // 58
#define CMD_DC_LAST	    (CMD_DC_FIRST + DC_TC_MAX + MAX_COLOR_PLANES + 2)
								     // 58

// --- from RECTFILL
#define CMD_RF_FIRST	    (CMD_DC_LAST + 1)			     // 59
#define CMD_RF_X_SIZE		    CMD_RF_FIRST + RF_OCD_X_SIZE	    // 59
#define CMD_RF_Y_SIZE		    CMD_RF_FIRST + RF_OCD_Y_SIZE	    // 60
#define CMD_RF_GRAY_FILL	    CMD_RF_FIRST + RF_OCD_GRAY_FILL	    // 61
#define CMD_RF_WHITE_FILL	    CMD_RF_FIRST + RF_OCD_WHITE_FILL	    // 62
#define CMD_RF_HATCH_FILL	    CMD_RF_FIRST + RF_OCD_HATCH_FILL	    // 63
#define CMD_RF_LAST	     (CMD_RF_FIRST + RF_OCD_MAX - 1)	     // 63

// --- from DOWNLOADINFO
#define CMD_DLI_FIRST	     (CMD_RF_LAST + 1)			      // 64
#define CMD_BEGIN_DL_JOB	CMD_DLI_FIRST + DLI_OCD_BEGIN_DL_JOB	    // 64
#define CMD_BEGIN_FONT_DL	CMD_DLI_FIRST + DLI_OCD_BEGIN_FONT_DL	    // 65
#define CMD_SET_FONT_ID 	CMD_DLI_FIRST + DLI_OCD_SET_FONT_ID	    // 66
#define CMD_SEND_FONT_DCPT	CMD_DLI_FIRST + DLI_OCD_SEND_FONT_DESCRIPTOR// 67
#define CMD_SELECT_FONT_ID	CMD_DLI_FIRST + DLI_OCD_SELECT_FONT_ID	    // 68
#define CMD_SET_CHAR_CODE	CMD_DLI_FIRST + DLI_OCD_SET_CHAR_CODE	    // 69
#define CMD_SEND_CHAR_DCPT	CMD_DLI_FIRST + DLI_OCD_SEND_CHAR_DESCRIPTOR// 70
#define CMD_END_FONT_DL 	CMD_DLI_FIRST + DLI_OCD_END_FONT_DL	    // 71
#define CMD_MAKE_PERM		CMD_DLI_FIRST + DLI_OCD_MAKE_PERM	    // 72
#define CMD_MAKE_TEMP		CMD_DLI_FIRST + DLI_OCD_MAKE_TEMP	    // 73
#define CMD_END_DL_JOB		CMD_DLI_FIRST + DLI_OCD_END_DL_JOB	    // 74
#define CMD_DEL_FONT		CMD_DLI_FIRST + DLI_OCD_DEL_FONT	    // 75
#define CMD_DEL_ALL_FONTS	CMD_DLI_FIRST + DLI_OCD_DEL_ALL_FONTS	    // 76

#define CMD_DLI_LAST	     (CMD_DLI_FIRST + DLI_OCD_MAX - 1)	     // 76

#define MAXCMD	    CMD_DLI_LAST + 1				     // 77

// ******************
// extended commands:
//*******************
#define CMD_TEXTQUALITY MAXCMD + 0  // command to select text quality	  // 77
#define CMD_PAPERSOURCE MAXCMD + 1  // command to select paper source	  // 78
#define CMD_PAPERQUALITY    MAXCMD + 2	// command to select paper quality// 79
#define CMD_PAPERSIZE	MAXCMD + 3  // command to select paper size	  // 80

#define MAXECMD 		 4  // total number of extended commands
