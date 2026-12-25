/*
 *  MODULE MENU.H - Include file for WINOLDAP.RC
 *
 *   (C) Copyright MICROSOFT Corp. 1986-1990
 *
 *   ************* MICROSOFT CONFIDENTIAL ******************
 */


/*
 * Message/dialog ICON IDs swiped from WINDOWS.H
 *
 */
#define IDI_HAND	    32513
#define IDI_EXCLAMATION     32515
#define IDI_ASTERISK	    32516

/*
 * New Windows 3.1 LISTBOX style swiped from WINDOWS.H
 *
 */
#define LBS_DISABLENOSCROLL   0x1000L

/*
 * IDs of various STRINGTABLE entries
 * WARNING DO NOT CHANGE THESE WITHOUT ALSO CHANGING TTY.INC!!!!!!
 *
 */
#define NOCLSBIAS	     0x0040
#define OKCRASHBIAS	     NOCLSBIAS

#define msgNoExec	     0x0002
#define msgBadDir	     0x0003
#define msgActive	     0x0004
#define msgPasteErr	     0x0005
#define msgBadSys	     0x0006
#define msgSuspErr	     0x0007
#define msgNoMem	     0x0008 /* This MUST BE 8 */
#define msgNoMemnc	     (msgNoMem + NOCLSBIAS)
#define msgNoClip	     0x0009
#define msgNoClipnc	     (msgNoClip + NOCLSBIAS)
#define msgBadPaste	     0x000A
#define msgBadVer	     0x000B
#define msgResmErr	     0x000C
#define msgResmErrnc	     (msgResmErr + NOCLSBIAS)
#define msgNotWind	     0x000D
#define msgCanDisp	     0x000E
#define msgNoMemFontList 0x000F         /* Also defined in FONTDLG.C */

#define msgNoPaint	     0x0010
#define msgNoPaintnc	     (msgNoPaint + NOCLSBIAS)
#define msgNoFile	     0x8011 /* High bit set so ShowError will show it */
#define msgBadDisplay	     0x0012
#define msgNoHandles	     0x8013 /* High bit set so ShowError will show it */
#define msgNoAccess	     0x8014 /* High bit set so ShowError will show it */
#define msgActive2	     0x0015
#define msgBadHtKy	     0x8016 /* High bit set so ShowError will show it */
#define msgBadHtKync	     (msgBadHtKy + NOCLSBIAS)
#define msgIconProb	     0x8017 /* High bit set so ShowError will show it */
#define msgIconProbnc	     (msgIconProb + NOCLSBIAS)
#define msgShare	     0x8018 /* High bit set so ShowError will show it */
#define msgUglyTsr	     0x8019 /* High bit set so ShowError will show it */

#define msgExtMem1	     0x8021 /* GSDVME_InsMemV86   */
#define msgExtMem1nc	     (msgExtMem1 + NOCLSBIAS)
#define msgExtMem2	     0x8022 /* GSDVME_InsV86Space */
#define msgExtMem3	     0x8023 /* GSDVME_InsMemXMS   */
#define msgExtMem3nc	     (msgExtMem3 + NOCLSBIAS)
#define msgExtMem4	     0x8024 /* GSDVME_InsMemEMS   */
#define msgExtMem4nc	     (msgExtMem4 + NOCLSBIAS)
#define msgExtMem5	     0x8025 /* GSDVME_InsMemV86Hi */
#define msgExtMem5nc	     (msgExtMem5 + NOCLSBIAS)
#define msgExtMem6	     0x8026 /* GSDVME_InsMemVid   */
#define msgExtMem6nc	     (msgExtMem6 + NOCLSBIAS)
#define msgExtMem7	     0x8027 /* GSDVME_InsMemVM	  */
#define msgExtMem7nc	     (msgExtMem7 + NOCLSBIAS)
#define msgExtMem8	     0x8028 /* GSDVME_InsMemDev   */
#define msgExtMem8nc	     (msgExtMem8 + NOCLSBIAS)

#define msgCrash	     0x0030 /* Basic crash	  */
#define msgCrash1	     0x0031 /* GSDVME_PrivInst	  */
#define msgCrash1ok	     (msgCrash1 + OKCRASHBIAS)
#define msgCrash2	     0x0032 /* GSDVME_InvalInst   */
#define msgCrash2ok	     (msgCrash2 + OKCRASHBIAS)
#define msgCrash3	     0x0033 /* GSDVME_InvalPgFlt  */
#define msgCrash3ok	     (msgCrash3 + OKCRASHBIAS)
#define msgCrash4	     0x0034 /* GSDVME_InvalGpFlt  */
#define msgCrash4ok	     (msgCrash4 + OKCRASHBIAS)
#define msgCrash5	     0x0035 /* GSDVME_InvalFlt	  */
#define msgCrash5ok	     (msgCrash5 + OKCRASHBIAS)
#define msgCrash6	     0x0036 /* GSDVME_UserNuke - NO MESSAGE FOR THIS ONE! */
#define msgCrash7	     0x0037 /* GSDVME_DevNuke	  */
#define msgCrash7ok	     (msgCrash7 + OKCRASHBIAS)
#define msgCrash8	     0x0038 /* GSDVME_DevNukeHdwr */
#define msgCrash8ok	     (msgCrash8 + OKCRASHBIAS)

/* Menu Item strings in STRINGTABLE */
#define cmCopy		     0xFFF0
#define cmPaste 	     0xFFF1
#define cmMark		     0xFFF2
#define cmScroll	     0xFFF3
#define cmControl	     0xFFF5
#define cmSelect	     0xFFF6
#define cmInactive	     0xFFF7
#define cmEdit		     0xFFF9
#define	cmFont		     0xFFFA
#define	cmWinMouse	     0xFFFB

/* Profile strings in STRINGTABLE */
#define psCmdEnv	     0x0400

/*
 * DIALOG IDs
 * WARNING DO NOT CHANGE THESE WITHOUT ALSO CHANGING TTY.INC!!!!!!
 *
 */
#define DID_PARAMETERS	     1
    #define PARM_PARAMS 	 100
#define DID_DESTROY	     2
#define DID_CONTENTION	     3
    #define CONT_APP1		 201
    #define CONT_APP2		 200
    #define CONT_DEV		 100
#define DID_SETTINGS	     4
    #define SETT_OK		 1
    #define SETT_CAN		 2
    #define SETT_WIND		 5
    #define SETT_FSCN		 6
    #define SETT_BACK		 8
    #define SETT_EXCL		 9
    #define SETT_FPRI		 10
    #define SETT_BPRI		 11
    #define SETT_TERM		 12

/*
 * MENU IDs
 * WARNING DO NOT CHANGE THESE WITHOUT ALSO CHANGING TTY.INC!!!!!!
 *
 */
#define ID_WOMENU	     500
