;-------------------------------------------------------------------------
;
; MODULE TTYOEM.ASM - Interface routines to VKD, VMD. OEM DEPENDANT!!!!!!!!
;
;
;    (C) Copyright MICROSOFT Corp. 1986-1990
;
;    ************* MICROSOFT CONFIDENTIAL ******************
;

	.xlist
	include tty.inc
	include wcmacros.inc

	NOTEXT		= 1
	NOGDICAPMASKS	= 1
	NOMB		= 1
	NOVK		= 1
	NOWH		= 1
	NOMST		= 1
	NORASTOPS	= 1
	NOMETAFILE	= 1
	NOMDI		= 1
	NOWINMESSAGES	= 1
	NOSYSMETRICS	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1

	include windows.inc
	include vkoem.inc
	include oem.inc
	include wshelloc.inc
	include vmda.inc
	include shhotkey.inc
	include spsize.inc
	include int2fapi.inc
	include vkdpaste.inc
	.list


createSeg _CDATA,CDATA,BYTE,PUBLIC,DATA
createSeg _INIT,INIT,BYTE,PUBLIC,CODE

;-----------------------------------------------
;
; External WINDOWS Procedures
;
externFP	SwitchToThisWindow
externFP	SendMessage
externFP	MapVirtualKey

;-----------------------------------------------
;
; External Grabber Procedures
;

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	TTYDoAltENTER
externNP	TTYDoAltSPACE
externNP	Okay
externNP	RespondMsgComplete
externNP	FindDialogChild

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin	data

externW 	hTTYWnd 		; Window handle of app
externD 	StatusFlags
externD 	VKDCallAddr		; Address to call VKD at
externD 	ShellCallAddr		; Address to call shell at
externD		VMDCallAddr		; Address to call VMD at
externW 	ThisPhysEnt		; Pointer to Phys VM Table entry for this app
externB 	CRVMdata		; Create VM data block

sEnd	data

;-----------------------------------------------
;
; Global data stored in CDATA segment
;
sBegin	cdata

externW 	GlobalFlags		; Global state flags
externB 	PhysVMTable		; Table of VMs
externB 	PhysVMTableEnd		; End of table

sEnd	cdata

sBegin	code
	assumes cs,code

	public	TTYHotKey
	public	TTYTakeFocusRest
	public	MapWindowsHotKey
	public	MapPIFHotKey

HKHandlerTable	label word
	dw	codeOffset TTYDoAltSPACE	; VDA_HK_ALTSPACE
	dw	codeOffset TTYDoAltENTER	; VDA_HK_ALTENTER
	dw	codeOffset TTYTakeFocusRest	; VDA_HK_DIRVM

.erre	VDA_HK_ALTSPACE 	EQ	0
.erre	VDA_HK_ALTENTER 	EQ	1
.erre	VDA_HK_DIRVM		EQ	2

;**
;
; TTYHotKey - Hot key message
;
;	This is WM_USER+20 message
;
; ENTRY:
;	SS = DS = Data of app grab is for
;	CX = wParam from Windows message
;	EDI = lParam from Windows message
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYHotKey:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	edi
	mov	bx,cx
	cmp	bx,VDA_HK_DIRVM
	ja	short TTYHKDone
	shl	bx,1
	call	HKHandlerTable[bx]
TTYHKDone:
	pop	edi
	call	RespondMsgComplete
	jmp	Okay

;**
;
; TTYTakeFocusRest - Take focus, restore
;
; ENTRY:
;	SS = DS = Data of app taking focus
; EXIT:
;	DX = AX = 0
; USES:
;	ALL but DS,SS,BP
;
TTYTakeFocusRest:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
    ;
    ; Activate me like ALT-TAB to me would
    ;
	mov	ax,[hTTYWnd]
	bt	[StatusFlags],fDialogBit; Dialoging?
	jnc	short DoSwitch		; No
	call	FindDialogChild
DoSwitch:
	mov	cx,SEG _CDATA
	mov	es,cx
    assumes es,cdata
	bts	[GlobalFlags],SwitcherSetBit
	push	es
	cCall	SwitchToThisWindow,<ax,1>
	pop	es
	btr	[GlobalFlags],SwitcherSetBit
    ;
    ; We just moved the focus with SwitcherSet set. This disables the
    ;	ReturnKeyBrd call in TTYActivate. This means that the guy we just
    ;	switched away from may still have his fOwnKbd bit set, clean things up.
    ;
	mov	si,[ThisPhysEnt]
	mov	di,cdataOffset PhysVMTable
Lloopxa:
	cmp	di,cdataOffset PhysVMTableEnd
	jae	short ClearDone
	cmp	es:[di.Phys_VM_Whnd],0
	jz	short NextPa
	cmp	si,di			; Is this me?
	je	short NextPa		; Yes, I'm supposed to have focus
	bt	es:[di.Phys_VM_Flags],fOwnKbdBit
	jc	short GotIta
NextPa:
	add	di,SIZE Phys_VM_Ent	; Next
	jmp	short Lloopxa

GotIta:
	xor	ax,ax
	cCall	SendMessage,<es:[di.Phys_VM_Whnd],WM_USER+3,ax,ax,ax>
    assumes es,nothing
ClearDone:
	ret

;**
;
; MapWindowsHotKey - Map a Windows Hot Key def to a Enhanced Mode hot key def
;
; ENTRY:
;	SS = DS = Data of app
;	CX = Hot key definition (wParam of WM_SETHOTKEY message)
;	ES:DI -> Hot key buffer (of size MAXHKYINFOSIZE)
; EXIT:
;	Carry Clear
;	    Hot key mapped, ES:DI Buffer filled in appropriately
;	Carry Set
;	    Could not map hot key
; USES:
;	ALL but DS,SS,BP
;
MapWindowsHotKey:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,data
	push	ds
	mov	si,cx
	or	si,si		; Any hot key?
	jz	short MWHDone	; No, ignore, carry clear if jump
	push	es
	pop	ds		; DS:DI -> Hot key buffer
	xor	ch,ch		; VK code in CX

	cCall	MapVirtualKey,<cx,0>

	mov	[di.PIF_Ky_Scan],ax
	mov	cx,si
	xchg	ch,cl
	xor	ch,ch		; Shift state in CX

%OUT Equates in WINDOWS.INC for these SETHOYKEY BITs??????

	xor	al,al
	test	cl,00001000B	; Enhanced key?
	jz	short NotEnh	; No
	inc	al
NotEnh:
	mov	[di.PIF_Ky_Val],al
	xor	ax,ax
	test	cl,00000001B	; Shift?
	jz	short NoShft	; No
	or	ax,(fPIFSh_RShf + fPIFSh_LShf)
NoShft:
	test	cl,00000010B	; Ctrl?
	jz	short NoCtrl	; No
	or	ax,fPIFSh_Ctrl
NoCtrl:
	test	cl,00000100B	; Alt?
	jz	short NoAlt	; No
	or	ax,fPIFSh_Alt
NoAlt:
	mov	[di.PIF_Ky_ShVal],ax
	mov	[di.PIF_Ky_ShMsk],fPIFSh_Ctrl + fPIFSh_Alt + fPIFSh_RShf + fPIFSh_LShf
	clc
MWHDone:
	pop	ds
	ret

Pushad_Struc	STRUC
Pushad_EDI	dd	?
Pushad_ESI	dd	?
Pushad_EBP	dd	?
Pushad_ESP	dd	?
Pushad_EBX	dd	?
Pushad_EDX	dd	?
Pushad_ECX	dd	?
Pushad_EAX	dd	?
Pushad_Struc	ENDS

;**
;
; MapPIFHotKey - Inverse of MapWindowsHotKey
;
; ENTRY:
;	SS = Data of app
;	ES:DI -> Hot key buffer (of size MAXHKYINFOSIZE) which contains hot
;		 key definition.
; EXIT:
;	Carry Clear
;	    Hot key mapped
;	    CX = wParam for WM_SETHOTKEY message
;	Carry Set
;	    Could not map hot key
; USES:
;	CX,FLAGS
;
MapPIFHotKey:
    assumes ds,nothing
    assumes es,nothing
    assumes ss,data
	pushad
	mov	si,sp
	push	es

	cCall	MapVirtualKey,<es:[di.PIF_Ky_Scan],1>

	pop	es
	movzx	ecx,al

%OUT Equates in WINDOWS.INC for these SETHOYKEY BITs??????

	cmp	es:[di.PIF_Ky_Val],0
	je	short NotExt2
	or	ch,00001000B	; Enhanced key
NotExt2:
	test	es:[di.PIF_Ky_ShVal],(fPIFSh_RShf + fPIFSh_LShf)
	jz	short Noshft2
	or	ch,00000001B	; Shift
NoShft2:
	test	es:[di.PIF_Ky_ShVal],(fPIFSh_LCtrl+fPIFSh_RCtrl+fPIFSh_Ctrl)
	jz	short NoCtrl2
	or	ch,00000010B	; Ctrl
NoCtrl2:
	test	es:[di.PIF_Ky_ShVal],(fPIFSh_LAlt+fPIFSh_RAlt+fPIFSh_Alt)
	jz	short NoAlt2
	or	ch,00000100B	; Alt
NoAlt2:
	mov	[si.Pushad_ECX],ecx
	popad
	clc
	ret

sEnd	code


sBegin	init
	assumes cs,init

	public	CheckOEMVersions

;**
;
; CheckOEMVersions - Check Versions of things
;
;    This checks the versions of the OEM specific VMM components. The
;	VKD and the VMD
;
; ENTRY:
;	DS = SS = DATA
; EXIT:
;	Carry Set
;	   Bad Version
;	   AX = Msg string ID
;	Carry Clear
;	   OK
; USES:
;	ALL but DS,BP
;
CheckOEMVersions:
    assumes ds,data
    assumes ss,data
    assumes es,nothing

	mov	bx,SHELL_Call_Dev_VMD
	mov	ax,(W386_Int_Multiplex SHL 8) OR W386_Get_Device_API ; Get VMID
	int	W386_API_Int				; get VMD call addr
	mov	word ptr [VMDCallAddr],di
	mov	word ptr [VMDCallAddr.2],es
	cmp	[VMDCallAddr],0
	jz	SHORT VMDVerOK
	mov	eax,0			; api version!
	call	[VMDCallAddr]
	cmp	ax,0300h
	jae	SHORT VMDVerOK
	mov	[VMDCallAddr],0
VMDVerOK:
	mov	bx,SHELL_Call_Dev_VKD
	mov	ax,(W386_Int_Multiplex SHL 8) OR W386_Get_Device_API ; Get VMID
	int	W386_API_Int
	mov	word ptr [VKDCallAddr],di
	mov	word ptr [VKDCallAddr.2],es
	cmp	[VKDCallAddr],0
	jz	short BadSysX
	mov	eax,VKD_API_Version
	call	[VKDCallAddr]
	cmp	ax,VKD_Current_Version
	jne	short BadVKDVer
	clc
cov1:	ret

BadSysX:
	mov	ax,msgBadSys
IFDEF DEBUG
	mov	esi,initOffset VKDErr
	mov	edx,SHELL_Debug_Out
	call	[ShellCallAddr]
	jmp	short BadVkd

VKDErr	db	"Could not get VKD PM API address",0

ENDIF
	jmp	short BadVkd

BadVKDVer:
	mov	ax,msgBadVer
IFDEF DEBUG
	mov	esi,initOffset VKDVerErr
	mov	edx,SHELL_Debug_Out
	call	[ShellCallAddr]
	jmp	short BadVkd

VKDVerErr  db	"VKD PM API bad version",0

ENDIF
BadVkd:
	stc
	jmp	short cov1

sEnd	init
	end
