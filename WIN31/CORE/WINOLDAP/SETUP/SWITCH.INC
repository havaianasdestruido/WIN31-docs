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
F_COMMANDCOM	   equ 0000000000001000b ;Command.com
F_UNUSED_2	   equ 0000000000010000b ;switch without showing title
F_UNUSED_3	   equ 0000000000100000b ;
F_SHELL		   equ 0000000001000000b ;program is the shell

F_NO_ALT_TAB	   equ 0000000100000000b ;ALT+TAB to be ignored
F_NO_ALT_ESC	   equ 0000001000000000b ;ALT+ESC to be ignored
F_NO_CTRL_ESC	   equ 0000010000000000b ;CTRL+ESC to be ignored
F_NOSAVESCREEN	   equ 0000100000000000b ;no save scrren.
F_NOPRTSC	   equ 0001000000000000b ;no prt sc
F_WINDOWS_TASK	   equ 0010000000000000b ;Windows task
F_NOTITLE	   equ 0100000000000000b ;skip this entry from title list.
F_FREE		   equ 1000000000000000b ;free program slot

; equates for global flags

GF_INT_6F_TOBE_DONE	equ	00000001b ;INT 6f to be done
GF_IRQ9_GLOBAL		equ	00000010b ;IRQ 9 to be globally handled
GF_NET_ASYNC_SWITCH_OK	equ	00000100b ;OK to switch out on async net request
GF_CTRLESCSWTCH		equ	00001000b ;call taskman
GF_UNUSED_1		equ	00010000b ;
GF_EMM386		equ	00100000b ;EMM386 is present,physical != linear
GF_UNUSED_2		equ	01000000b ;
GF_XMS_TOBE_SWAPPED	equ	10000000b ;More than one app uses xms, swap it.


SWTCH_STRUCT_HANDLE	  equ 4a05h

; recognized values of si during int 2fh, ax=SWTCH_STRUCT_HANDLE.

CGO_Z_NEXT		  equ 0
CGO_Z_PREV		  equ 1
CDELETE_PROGRAM_FROM_LIST equ 2
CGO_NEXT		  equ 3
CGET_LIST_LENGTH	  equ 4
CGET_GLOBAL_SWITCH_DATA   equ 5
CGET_ITH_ENTRY_DATA	  equ 6
CTOTOP_ITH_LIST_PE 	  equ 7
MAX_HANDLER_CALL	  equ 7



Switch_Entry   STRUC
;;;;!!!       Program_Name    db MAX_PROGRAM_LENGTH  DUP(?); Program name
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
       WXExeCode       dw   0			 ; exit code
ENDIF
Switch_Entry   ENDS

Switch_Info    STRUC
       Switcher_Id     db   ?			 ; low nibble is unique id
       M_CPU_Type	       dw   ?			 ; CPU type flag bits
       SFT_Size	       dw   ?			 ; SFT SIZE
       Parameters      db   130 dup (?) 	 ; parameters to the program
       Grabber_Name    db   80 dup (?) 		 ; grabber path and name
       Swap_Path1      db   68 dup (?) 		 ; first swap drive and path 
       Swap_Path2      db   68 dup (?)		 ; second swap drive & path
       Min_Path1       dw   ?			 ; min k space to be left on drv1
       Min_Path2       dw   ?			 ; min k space to be left on drv2
       XMS_Handle      dw   ?			 ; Handle of locked XMS block
       XMS_Size	       dd   ?			 ; size of block in bytes
       XMSSaveSize     dd   ?			 ; size of xms to be saved.
       Int_15_Users_Id dw   ?			 ; ID of app using INT 15 memory
       Id_Serial       dw   ?			 ; running app serial number
       Exit_Code       dw   ?			 ; switcher exit code
       ExitCodeOwner   dw   ?			 ; whose exit code ?
       ExitCode	       dw   ?			 ; exit code of the app.
       Num_Lines       db   ?                    ; start up screen lines
       Global_Flags    db   ?			 ; various global descisions
       Screen_Back     db   ?			 ; back ground screen color
       Title_Fore      db   ?			 ; Title text color
       Title_Back      db   ?			 ; Title back ground color
       Num_Programs    db   ?			 ; number of programs in the list
       Num_Wpgms	db  ?
       First_In_List   db   ?			 ; first program in Z order list
       GlobalNetBufSeg dw   0		 	 ; segment of global buffer
       GlobalHeapSize  dw   0			 ; size of global heap (< 64k)	
       LowHeapSizeK    dw   0
       SwapAddrInXMS   dd   0			 ; addr in xms to swap to
IFDEF	WINRUN
       nCmdShow	       dw   0			 ; paramter to shellExec
       WXExeName       db MAX_PROGRAM_LENGTH dup (0) ; name of pgm to winexec
       WXCurntDir      db 68 dup (0)             ; current dir for shellexec
ENDIF
IFDEF MINOLDAP
       cmdcom		db	0		; is the ap command.com
ENDIF
       Program_Name    db MAX_PROGRAM_LENGTH dup (0) ; name of program
       Program_List    db SIZE Switch_Entry *MAX_NUM_PROGRAMS DUP(?)
       Signature       db   4 dup (0)		 ;winoldap will search for this
Switch_Info    ENDS


Win386_Startup_Info_Struc STRUC

SIS_Version		db	3,0
SIS_Next_Dev_Ptr	dd	?
SIS_Virt_Dev_File_Ptr	dd	0
SIS_Reference_Data	dd	?
SIS_Instance_Data_Ptr	dd	?

Win386_Startup_Info_Struc ENDS

Instance_Item_Struc	STRUC

IIS_Ptr		dd	?
IIS_Size	dw	?

Instance_Item_Struc	ENDS


NCB_Struc	STRUC
NCB_Command	db	?		; Command
NCB_RetCode	db	?		; Return code
NCB_LSN 	db	?		; Local session #
NCB_Num 	db	?		; Name #
NCB_Buffer_Off	dw	?		; Buffer offset
NCB_Buffer_Seg	dw	?		; Buffer segment
NCB_Length	dw	?		; Buffer length
NCB_CallName	db 16 dup (?)		; Name on local or remote adapter
NCB_Name	db 16 dup (?)		; Name on local adapter
NCB_RTO 	db	?		; Receive timeout
NCB_STO 	db	?		; Send timeout
NCB_Post_Off	dw	?		; Post routine offset
NCB_Post_Seg	dw	?		; Post routine segment
NCB_LanA_Num	db	?		; Adapter #
NCB_Cmd_Cplt	db	?		; Command status field
NCB_Reserved	db 14 dup (?)		; Reserved
NCB_Struc	ENDS

NB_Install 	EQU	7Fh		; Install check  (?)
RC_Invalid_Cmd	EQU	0003h		;invalid command

;------------ define switcher API call constants. -------------------

;-------- Call in functions

SWTCH_GET_VERSION		equ	0
SWTCH_TEST_MEMORY_REGION	equ	1
SWTCH_SUSPEND_SWITCHER		equ	2
SWTCH_RESUME_SWITCHER		equ	3
SWTCH_HOOK_CALLOUT		equ	4
SWTCH_UNHOOK_CALLOUT		equ	5
SWTCH_QUERY_API_SUPPORT		equ	6

;--------- Int 2f interface provided by the switcher -----------------

SWTCH_BUILD_CALLOUT		equ	4b01h
SWTCH_DETECT_SWITCHER		equ	4b02h
SWTCH_ALLOC_SWTCH_ID		equ	4b03h
SWTCH_FREE_SWTCH_ID		equ	4b04h
SWTCH_IDENTIFY_INSTANCE_DATA	equ	4b05h

;--------- Call out functions ----------------------------------------

SWTCH_INIT_SWITCHER		equ	0
SWTCH_QUERY_SUSPEND		equ	1
SWTCH_SUSPEND_SESSION		equ	2
SWTCH_ACTIVATE_SESSION		equ	3
SWTCH_SESSION_ACTIVE		equ	4
SWTCH_CREATE_SESSION		equ	5
SWTCH_DESTROY_SESSION		equ	6
SWTCH_SWITCHER_EXIT		equ	7

;-------- For Global memory ------------------------------------------

GET_GM_DISPATCHER		equ	4b06h

;-------- Installation checks

INSTALLATION_CHECK		equ	160ah

