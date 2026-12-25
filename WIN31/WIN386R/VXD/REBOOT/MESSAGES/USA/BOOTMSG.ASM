PAGE 58,132
;******************************************************************************
TITLE BOOTMSG.ASM - Messages for reboot VxD
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988
;
;   Title:	BOOTMSG.ASM - Messages for reboot VxD
;
;   Version:	2.00
;
;   Date:	01-08-1990
;
;   Author:	RAP / RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   09-Nov-1988 RAP new device that handles rebooting on CTRL+ALT+DEL
;   10-Apr-1989 RAL Removed useless chatty Trace_Outs
;   08-Jan-1990 MDW Moved message to separate file, removed LOCALREBOOT
;   23-Jan-1992 RAL Complete rewrite of REBOOT VxD
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.INC
	.LIST

;******************************************************************************
;				P U B L I C S
;******************************************************************************

	PUBLIC	NMI_Reboot_Str
	PUBLIC	Local_Reboot_Str
	PUBLIC	Debug_Local_Reboot_Str

	PUBLIC	Local_Reboot_VM_Msg
	PUBLIC	No_Local_Reboot_Msg
	PUBLIC	Local_Hang_Title
	PUBLIC	Local_Hang_Msg
	PUBLIC	Windows_Local_Reboot_Msg
	PUBLIC	VM_Hung_In_Crit_Msg
	PUBLIC	Fatal_Reboot_Msg


;******************************************************************************
;		 I N I T I A L I Z A T I O N   D A T A
;******************************************************************************

VxD_IDATA_SEG

BeginDoc

; SYSTEM.INI stuff
;
;   This is a hack for developers THAT TAKES 0 BYTES OF NON-INIT SPACE!
;   If you set "NMIREBOOT=YES" in System.Ini then you can hit a NMI button
;   to reset if you are hung.  Note that all of this stuff is in the INIT
;   code segment except for the actual reboot code (that was there anyway)
;
;   DEFAULT = FALSE
;
NMI_Reboot_Str	db  "NMIREBOOT", 0

;
; LOCALREBOOT
;
;   This var controls the GLOBAL behavior of Ctrl-Alt-Del. If this is false,
;   Ctrl-Alt-Del will reboot the whole system (WIN386 3.00 behavior).
;   If it is true, it will do one of two things depending on whether
;   the current focus VM is the SYS VM or not. If SYS VM, then try to
;   close the current Windows app.
;
;   DEFAULT = TRUE
;
;
Local_Reboot_Str    db "LOCALREBOOT",0

;
; DEBUGLOCALREBOOT
;
;   If this system.ini variable is set to true then the user will be allowed
;   to local reboot ANY windows application where Win386 can back out to a
;   safe state.  Often while devloping Windows applications, the app can hang
;   in an infinate message loop.  The system appears to be running normally,
;   but it is actually hung.  In this case, we would not allow a local reboot
;   unless this switch is set to true.	WARNING:  This will effectively disable
;   the password protection feature of screen savers.
;
;   When this feature is enabled, the system will beep if the reboot would
;   not have been allowed if this switch had disabled.
;
;   DEFAULT = FALSE
;
Debug_Local_Reboot_Str db "DebugLocalReboot", 0

EndDoc

VxD_IDATA_ENDS

;******************************************************************************
;				 D A T A
;******************************************************************************

VxD_DATA_SEG

BeginMsg
;
;   This message is displayed when the user typed Ctrl-Alt-Del and we were not
;   able to manipulate the hardware for reboot successfully.  The machine is
;   hung until they reboot by pressing Ctrl-Alt-Del (or reboot in some other
;   manner).
;
Fatal_Reboot_Msg LABEL BYTE
    db "Press Ctrl-Alt-Del again to reboot your machine ",0


;
;   This message is displayed when we are going to local reboot a non-Windows
;   application.
;
Local_Reboot_VM_Msg LABEL BYTE
    db	    "You can use CTRL+ALT+DEL to quit an application that has stopped "
    db	    "responding to the system. When possible, you should quit the "
    db	    "application by using the method recommended in the documentation "
    db	    "provided with the application.", 13, 10
    db	    10
    db	    "*  Press ESC to cancel and return to the non-Windows application.", 13, 10
    db	    "*  Press ENTER to close this application that is not responding.", 13, 10
    db	08, "   You will lose any unsaved information in this application.", 13, 10
    db	    "*  Press CTRL+ALT+DEL again to restart your computer. You will", 13, 10
    db	08, "   lose any unsaved information in all applications.", 0

;
;   This message is displayed when the user presses Ctrl+Alt+Del for a Windows
;   app and the system appears to be running normally.
;
No_Local_Reboot_Msg LABEL BYTE
    db	    "Although you can use CTRL+ALT+DEL to quit an application that has "
    db	    "stopped responding to the system, there is no application in this "
    db	    "state.", 13, 10
    db	    10
    db	    "To quit an application, use the application's quit or exit command, "
    db	    "or choose the Close command from the Control menu.", 13, 10
    db	    10
    db	    "*  Press any key to return to Windows.", 13, 10
    db	    "*  Press CTRL+ALT+DEL again to restart your computer. You will", 13, 10
    db	08, "   lose any unsaved information in all applications.", 0

;
; This message is the prompt put up when local reboot is enabled for
; the SYS VM
;
; NOTE the 08 char (BkSpc) in these messages is to prevent the Shell_Message
;      routine from dorking with the " " chars used for indenting on that
;      line.
;
Windows_Local_Reboot_Msg LABEL BYTE
    db	    08, "   This Windows application has stopped responding to the system.", 13, 10
    db	    10
    db	    "*  Press ESC to cancel and return to Windows.", 13, 10
    db	    "*  Press ENTER to close this application that is not responding.", 13, 10
    db	08, "   You will lose any unsaved information in this application.", 13, 10
    db	    "*  Press CTRL+ALT+DEL again to restart your computer. You will", 13, 10
    db	08, "   lose any unsaved information in all applications.", 0

;
;   This message is displayed when the system appears to be hung in such a
;   way that local reboot will not work (it times out). It will be displayed
;   again every time the user hits Ctrl+Alt+Del until the local reboot
;   works.
;
Local_Hang_Title LABEL BYTE		    ; Title for hang message
    db	    "WARNING!", 0

Local_Hang_Msg LABEL BYTE
    db	    "The system is either busy or has become unstable.  You can wait and "
    db	    "see if the system becomes available again and continue working or "
    db	    "you can restart your computer.", 13, 10
    db	    10
    db	    "*  Press any key to return to Windows and wait.", 13, 10
    db	    "*  Press CTRL+ALT+DEL again to restart your computer. You will", 13, 10
    db	08, "   lose any unsaved information in all applications.", 0

;
;   This message is displayed if the user hits Ctrl+Alt+Del in Windows and
;   a background DOS application has caused the system to hang.
;
VM_Hung_In_Crit_Msg LABEL BYTE
    db	08, "   This background non-Windows application is not responding.", 13, 10
    db	    10
    db	08, "*  Press any key to activate the non-Windows application.",13,10
    db	    "*  Press CTRL+ALT+DEL again to restart your computer. You will lose", 13, 10
    db	08, "   any unsaved information.", 0


EndMsg

VxD_DATA_ENDS



	END
