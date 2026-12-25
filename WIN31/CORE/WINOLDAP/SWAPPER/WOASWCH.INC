;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1991. All Rights Reserved.        ;
;----------------------------------------------------------------------------;

;******** DO NOT MAKE ANY CHANGES WITHOUT REFLECTING CHANGES IN 
;******** SWITCH.INC of win.asm and SWITCH.INC of winoldap.

IFDEF MINOLDAP
MAX_NUM_PROGRAMS 	equ 2
ELSE
MAX_NUM_PROGRAMS 	equ 16
ENDIF
MAX_PROGRAM_LENGTH 	equ 80
MAX_TITLE  		equ 31

; DONOT CHANGE THE SIGNIFICANCE OF THE BIT FLAGS WITHOUT MAKING CORRESPONDING
; CHANGES IN THE SWITCHER INCLUDE FILE WOAPIF.INC

F_NO_SWITCH	   equ 0000000000000001b ;program can not be switched away from
F_GRAPHICS	   equ 0000000000000010b ;graphics mode
F_NO_PAUSE         equ 0000000000000100b ;Pause after exit
F_COMMANDCOM	   equ 0000000000001000b ;command.com ?
F_UNUSED_2	   equ 0000000000010000b ;
F_UNUSED_3	   equ 0000000000100000b ;if xms has to be swapped from disk ?
F_SHELL		   equ 0000000001000000b ;program is the shell

F_NO_ALT_TAB	   equ 0000000100000000b ;ALT+TAB to be ignored
F_NO_ALT_ESC	   equ 0000001000000000b ;ALT+ESC to be ignored
F_NO_CTRL_ESC	   equ 0000010000000000b ;CTRL+ESC to be ignored
F_NOSAVESCREEN	   equ 0000100000000000b ;don't save screen
F_NOPRTSC	   equ 0001000000000000b ;print scrren disabled.
F_WINDOWS_TASK	   equ 0010000000000000b ;Windows task
F_NOTITLE	   equ 0100000000000000b ;Don't show title
F_FREE		   equ 1000000000000000b ;free program slot

; equates for global flags

GF_INT_6F_TOBE_DONE	equ	00000001b ;INT 6f to be done
GF_IRQ9_GLOBAL		equ	00000010b ;IRQ 9 to be globally handled
GF_NET_ASYNC_SWITCH_OK	equ	00000100b ;OK to switch out on async net request
GF_CTRLESCSWTCH		equ	00001000b ;start taskman
GF_UNUSED_1		equ	00010000b ;
GF_EMM386		equ	00100000b ;emm386 present.
GF_UNUSED_2		equ	01000000b ;
GF_XMS_TOBE_SWAPPED	equ	10000000b ;


; recognized values of si during int 2fh, ax=4a05 call.

CGO_Z_NEXT		  equ 0
CGO_Z_PREV		  equ 1
CDELETE_PROGRAM_FROM_LIST equ 2
CGO_NEXT		  equ 3
CGET_LIST_LENGTH	  equ 4
CGET_GLOBAL_SWITCH_DATA   equ 5
CGET_ITH_ENTRY_DATA	  equ 6
CTOTOP_ITH_LIST_PE 	  equ 7
MAX_HANDLER_CALL	  equ 7

;; Has been removed from switch_entry and placed in Switch Info struc.
;  Program_Name    db MAX_PROGRAM_LENGTH  DUP(?); Program name

Switch_Entry   STRUC
       Program_Title   db MAX_TITLE DUP (?)	 ; switcher screen title
       Conv_Req	       dw ?			 ; min conv mem required
       XMS_Req	       dw ?			 ; XMS required
       XMS_Want	       dw ?			 ; XMS desired
       HK_Scan_Code_1  db ?			 ; 1st directed hot key scan code
       HK_Scan_Code_2  db ?			 ; 2nd directed hot key scan code
       HK_Shift_State  db ?			 ; ALT/CTRL/SHIFT states
       Program_Flags   dw ?			 ; Special flags for program
       Next_In_List    db ?			 ; Next program in Z order list
       Program_Id      dw ? 			 ; internal program ID
       Path_Id	       db ?			 ; internal id of swap path
       Shell_Cookie    dw ?			 ; magic cookie for shell
       Window_Handle   dw ?			 ; handle of window.
IFDEF	WINRUN
       WXExeCode       dw ?			 ; return code from shellExec.
ENDIF
Switch_Entry   ENDS

Switch_Info    STRUC
       Switcher_Id     db   ?			 ; low nibble is unique id
       CPU_Type	       dw   ?			 ; CPU type flag bits
       SFT_Size	       dw   ?			 ; SFT SIZE
       Parameters      db   130 dup (?) 	 ; parameters to the program
       Grabber_Name    db   80 dup (?) 		 ; grabber path and name
       Swap_Path1      db   68 dup (?) 		 ; first swap drive and path 
       Swap_Path2      db   68 dup (?)		 ; second swap drive & path
       Min_Path1       dw   ?			 ; min k space to be left on drv1
       Min_Path2       dw   ?			 ; min k space to be left on drv2
       XMS_Handle      dw   ?			 ; Handle of locked XMS block
       XMS_Size	       dd   ?			 ; size of block in bytes
       XMSSaveSize     dd   ?			 ; size of block to save.
       Int_15_Users_Id dw   ?			 ; ID of app using INT 15 memory
       Id_Serial       dw   ?			 ; running app serial number
       Exit_Code       dw   ?			 ; switcher exit code
       ExitCodeOwner   dw   ?
       ExitCode	       dw   ?			 ; app's exit code
       Num_Lines       db   ?                    ; start up screen lines
       Global_Flags    db   ?			 ; various global descisions
       Screen_Back     db   ?			 ; back ground screen color
       Title_Fore      db   ?			 ; Title text color
       Title_Back      db   ?			 ; Title back ground color
       Num_Programs    db   ?			 ; number of programs in the list
       Num_Wpgms       db   ?			 ; number of window programs
       First_In_List   db   ?			 ; first program in Z order list
       GlobalNetBufSeg dw   0		 	 ; segment of global heap
       GlobalHeapSize  dw   0		 	 ; size of global buffer
       LowHeapSizeK    dw   0			 ; size of low heap in K
       SwapAddInXMS    dd   0			 ; swap addr to swap to.
IFDEF	WINRUN
       nCmdShow	       dw   0			 ; parameter to shellExec. 	
       WXExeName       db  MAX_PROGRAM_LENGTH dup (0) ; pgm to shellexec
       WXCurntDir      db  68  dup (0)		 ; cur dir to exec in
ENDIF
IFDEF MINOLDAP
       cmdcom		db	0		; is the ap command.com
ENDIF
       Program_Name    db  MAX_PROGRAM_LENGTH dup (0) ; name of program to exec.
       Program_List    db SIZE Switch_Entry *MAX_NUM_PROGRAMS DUP(?)
       Signature       db 4 dup (0)		; winoldap will search for win
Switch_Info    ENDS

WinRunData	STRUC
	WRFileName	dd	?
	WRCmdLine	dd	?
	WRCurntDir	dd	?
	WRShowPrm	dw	?
WinRunData	ENDS

