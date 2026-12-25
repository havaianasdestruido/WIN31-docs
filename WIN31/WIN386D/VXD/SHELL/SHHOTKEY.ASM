PAGE	56,132
;******************************************************************************
TITLE	SHHOTKEY -- Hot key services for WSHELL
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	Hot key support
;
;   Version:	2.00
;
;   Date:	2-06-89
;
;   Author:	ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   06-Feb-1989 ARR	Original
;
;==============================================================================
;******************************************************************************
;
;******************************************************************************
	.386p


;******************************************************************************
;				P U B L I C S
;******************************************************************************

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE opttest.Inc
	INCLUDE shhotkey.inc
	INCLUDE wshelloc.inc
	include vkd.inc

.errnz	(SIZE PIF_Key_struc) GT MAXHKYINFOSIZE

;******************************************************************************
;			     E X T E R N A L S
;******************************************************************************

;******************************************************************************
;		    I N I T I A L I Z A T I O N   D A T A
;******************************************************************************

;******************************************************************************
;			     L O C A L	 D A T A
;******************************************************************************

;******************************************************************************
;				 M A C R O S
;******************************************************************************


;******************************************************************************
;	  E X T E R N A L   I N T E R F A C E	P R O C E D U R E S
;******************************************************************************


VxD_DATA_SEG

		public	HotKeyHandleTable
HotKeyHandleTable	dd	(offset32 TableEnd - offset32 KyAltTab) / (SIZE Key_Def_Struc)
;
; ALT-TAB ignore Shift
;
KyAltTab  Key_Def_Struc <VD_F_ALTTABdis,0,(SS_Alt),(SS_Alt+SS_Ctrl),0FH,0,(CallOnPress+Local_Key+PriorityNotify+CallOnComplete)>

;
; ALT-SPACE ignore Shift
;
KyAltSpc  Key_Def_Struc <VD_F_ALTSPACEdis,0,(SS_Alt),(SS_Alt+SS_Ctrl),39H,0,(CallOnPress+Local_Key+PriorityNotify)>

;
; ALT-ENTER ignore Shift
;
KyAltEnt  Key_Def_Struc <VD_F_ALTENTERdis,0,(SS_Alt),(SS_Alt+SS_Ctrl),1CH,0,(CallOnPress+Local_Key+PriorityNotify)>

;
; ALT-ESC ignore Shift
;
KyAltEsc  Key_Def_Struc <VD_F_ALTESCdis,0,(SS_Alt),(SS_Alt+SS_Ctrl),01H,0,(CallOnRelease+Local_Key+PriorityNotify)>

;
; CTRL-ESC unshifted
;
KyCtrlEsc Key_Def_Struc <VD_F_CTRLESCdis,0,(SS_Ctrl),(SS_Alt+SS_Ctrl+SS_Shift),01H,0,(CallOnPress+Local_Key+PriorityNotify)>

;
; ALT-PRTSC unshifted, normal and enhanced
;
KyGrb1	 Key_Def_Struc <VD_F_ALTPRTSCdis,0,(SS_Alt),(SS_Alt+SS_Ctrl+SS_Shift),37H,0,(CallOnPress+Local_Key+PriorityNotify)>
KyGrb2	 Key_Def_Struc <VD_F_ALTPRTSCdis,0,(SS_Alt),(SS_Alt+SS_Ctrl+SS_Shift),54H,0,(CallOnPress+Local_Key+PriorityNotify)>

;
; PRTSC unshifted, normal and enhanced
;
KyGrb3	 Key_Def_Struc <VD_F_PRTSCdis,0,(SS_Shift),(SS_Alt+SS_Ctrl+SS_Shift),37H,0,(CallOnPress+Local_Key+PriorityNotify)>
KyGrb4	 Key_Def_Struc <VD_F_PRTSCdis,0,0,(SS_Alt+SS_Ctrl+SS_Shift),37H,ExtendedKey_B,(CallOnPress+Local_Key+PriorityNotify)>

;
; CTRL-C unshifted     PASTE cancel hot keys
; ESC unshifted
;
PstCan1 Key_Def_Struc <VD_F_Pasting,0,(SS_Ctrl),(SS_Alt+SS_Ctrl+SS_Shift),2EH,0,(CallOnPress+Local_Key+PriorityNotify)>
PstCan2 Key_Def_Struc <VD_F_Pasting,0,0,(SS_Alt+SS_Ctrl+SS_Shift),01H,0,(CallOnPress+Local_Key+PriorityNotify)>

TableEnd Label Byte

VxD_DATA_ENDS

VxD_CODE_SEG


;**
;
; _RegisterStdHotKeys(ALTTABHandlr,ALTTABRef,ALTESCHandlr,ALTESCRef,
;		      ALTSPCHandlr,ALTSPCRef,ALTENTHandlr,ALTENTRef,
;		      ALTPRTHandlr,ALTPRTRef,TSKHandlr,TSKRef,
;		      CANPASTEHandlr,CANPASTERef)
;
; ENTRY:
;	ALTxxxHandlr = Handler address
;	ALTxxxRef    = Handler reference data
;	   TAB	     -- TAB Z-order traverse
;	   ESC	     -- ESC Z-order traverse
;	   SPC	     -- -> Windowed pull down sys menu
;	   ENT	     -- Switch Windowed<->Full Screen
;	   PRT	     -- Print Screen key(s)
;	   TSK	     -- Task manager hot key
;	   CANPST    -- Cancel paste hot keys
;
; EXIT:
;	KDKeyHandle in approp structure set
;	Value set to 0 if no hot key registered.
;

BeginProc _RegisterStdHotKeys, PUBLIC

	enter	0,0

RSHTABHandler	 equ	 dword ptr [ebp+8]
RSHTABRefData	 equ	 dword ptr [ebp+12]
RSHESCHandler	 equ	 dword ptr [ebp+16]
RSHESCRefData	 equ	 dword ptr [ebp+20]
RSHSPCHandler	 equ	 dword ptr [ebp+24]
RSHSPCRefData	 equ	 dword ptr [ebp+28]
RSHENTHandler	 equ	 dword ptr [ebp+32]
RSHENTRefData	 equ	 dword ptr [ebp+36]
RSHPRTHandler	 equ	 dword ptr [ebp+40]
RSHPRTRefData	 equ	 dword ptr [ebp+44]
RSHTSKHandler	 equ	 dword ptr [ebp+48]
RSHTSKRefData	 equ	 dword ptr [ebp+52]
RSHCanPstHandler equ	 dword ptr [ebp+56]
RSHCanPstRefData equ	 dword ptr [ebp+60]

	push	esi
	push	edi
	push	ebx

	mov	esi,offset32 KyAltTab
	mov	al,[esi.KDScanCode]
	mov	ah,[esi.KDAHCode]
	mov	ebx,dword ptr [esi.KDShiftStateCMP]
	mov	cl,[esi.KDFlags]
	mov	esi,RSHTABHandler
	mov	edx,RSHTABRefData
	xor	edi,edi 	; Do not time out ALT-TAB so that the
				; completion event doesn't get lost
	VxDCall VKD_Define_Hot_Key

IFDEF DEBUG
	jnc	short RSHD10
	debug_out "Could not define ALT-TAB _RegisterStdHotKeys"
RSHD10:
ENDIF
	jc	short NoTab
	mov	[KyAltTab.KDKeyHandle],eax
NoTab:
	mov	esi,offset32 KyAltSpc
	mov	al,[esi.KDScanCode]
	mov	ah,[esi.KDAHCode]
	mov	ebx,dword ptr [esi.KDShiftStateCMP]
	mov	cl,[esi.KDFlags]
	mov	esi,RSHSPCHandler
	mov	edx,RSHSPCRefData
	mov	edi,KEYTIMEOUT

	VxDCall VKD_Define_Hot_Key

IFDEF DEBUG
	jnc	short RSHD20
	debug_out "Could not define ALT-SPACE _RegisterStdHotKeys"
RSHD20:
ENDIF
	jc	short NoSpc
	mov	[KyAltSpc.KDKeyHandle],eax
NoSpc:
	mov	esi,offset32 KyAltEnt
	mov	al,[esi.KDScanCode]
	mov	ah,[esi.KDAHCode]
	mov	ebx,dword ptr [esi.KDShiftStateCMP]
	mov	cl,[esi.KDFlags]
	mov	esi,RSHENTHandler
	mov	edx,RSHENTRefData
	mov	edi,KEYTIMEOUT

	VxDCall VKD_Define_Hot_Key

IFDEF DEBUG
	jnc	short RSHD30
	debug_out "Could not define ALT-ENTER _RegisterStdHotKeys"
RSHD30:
ENDIF
	jc	short NoEnt
	mov	[KyAltEnt.KDKeyHandle],eax
NoEnt:
	mov	esi,offset32 KyAltEsc
	mov	al,[esi.KDScanCode]
	mov	ah,[esi.KDAHCode]
	mov	ebx,dword ptr [esi.KDShiftStateCMP]
	mov	cl,[esi.KDFlags]
	mov	esi,RSHESCHandler
	mov	edx,RSHESCRefData
	mov	edi,KEYTIMEOUT

	VxDCall VKD_Define_Hot_Key

IFDEF DEBUG
	jnc	short RSHD40
	debug_out "Could not define ALT-ESC _RegisterStdHotKeys"
RSHD40:
ENDIF
	jc	short NoEsc
	mov	[KyAltEsc.KDKeyHandle],eax
NoEsc:
	mov	esi,offset32 KyCtrlEsc
	mov	al,[esi.KDScanCode]
	mov	ah,[esi.KDAHCode]
	mov	ebx,dword ptr [esi.KDShiftStateCMP]
	mov	cl,[esi.KDFlags]
	mov	esi,RSHTSKHandler
	mov	edx,RSHTSKRefData
	mov	edi,KEYTIMEOUT

	VxDCall VKD_Define_Hot_Key

IFDEF DEBUG
	jnc	short RSHD45
	debug_out "Could not define CTRL-ESC _RegisterStdHotKeys"
RSHD45:
ENDIF
	jc	short NoCEsc
	mov	[KyCtrlEsc.KDKeyHandle],eax
NoCEsc:
	mov	esi,offset32 KyGrb1
	mov	al,[esi.KDScanCode]
	mov	ah,[esi.KDAHCode]
	mov	ebx,dword ptr [esi.KDShiftStateCMP]
	mov	cl,[esi.KDFlags]
	mov	esi,RSHPRTHandler
	mov	edx,RSHPRTRefData
	mov	edi,KEYTIMEOUT

	VxDCall VKD_Define_Hot_Key

IFDEF DEBUG
	jnc	short RSHD50
	debug_out "Could not define ALT-PRTSC1 _RegisterStdHotKeys"
RSHD50:
ENDIF
	jc	short NoPrt1
	mov	[KyGrb1.KDKeyHandle],eax
NoPrt1:
	mov	esi,offset32 KyGrb2
	mov	al,[esi.KDScanCode]
	mov	ah,[esi.KDAHCode]
	mov	ebx,dword ptr [esi.KDShiftStateCMP]
	mov	cl,[esi.KDFlags]
	mov	esi,RSHPRTHandler
	mov	edx,RSHPRTRefData
	mov	edi,KEYTIMEOUT

	VxDCall VKD_Define_Hot_Key
IFDEF DEBUG
	jnc	short RSHD60
	debug_out "Could not define ALT-PRTSC2 _RegisterStdHotKeys"
RSHD60:
ENDIF
	jc	short NoPrt2
	mov	[KyGrb2.KDKeyHandle],eax
NoPrt2:
	mov	esi,offset32 KyGrb3
	mov	al,[esi.KDScanCode]
	mov	ah,[esi.KDAHCode]
	mov	ebx,dword ptr [esi.KDShiftStateCMP]
	mov	cl,[esi.KDFlags]
	mov	esi,RSHPRTHandler
	mov	edx,RSHPRTRefData
	mov	edi,KEYTIMEOUT

	VxDCall VKD_Define_Hot_Key
IFDEF DEBUG
	jnc	short RSHD70
	debug_out "Could not define PRTSC1 _RegisterStdHotKeys"
RSHD70:
ENDIF
	jc	short NoPrt3
	mov	[KyGrb3.KDKeyHandle],eax
NoPrt3:
	mov	esi,offset32 KyGrb4
	mov	al,[esi.KDScanCode]
	mov	ah,[esi.KDAHCode]
	mov	ebx,dword ptr [esi.KDShiftStateCMP]
	mov	cl,[esi.KDFlags]
	mov	esi,RSHPRTHandler
	mov	edx,RSHPRTRefData
	mov	edi,KEYTIMEOUT

	VxDCall VKD_Define_Hot_Key
IFDEF DEBUG
	jnc	short RSHD80
	debug_out "Could not define PRTSC2 _RegisterStdHotKeys"
RSHD80:
ENDIF
	jc	short NoPrt4
	mov	[KyGrb4.KDKeyHandle],eax
NoPrt4:
	mov	esi,offset32 PstCan1
	mov	al,[esi.KDScanCode]
	mov	ah,[esi.KDAHCode]
	mov	ebx,dword ptr [esi.KDShiftStateCMP]
	mov	cl,[esi.KDFlags]
	mov	esi,RSHCanPstHandler
	mov	edx,RSHCanPstRefData
	mov	edi,KEYTIMEOUT

	VxDCall VKD_Define_Hot_Key
IFDEF DEBUG
	jnc	short RSHD90
	debug_out "Could not define CanPst1 _RegisterStdHotKeys"
RSHD90:
ENDIF
	jc	short NoCAN1
	mov	[PstCan1.KDKeyHandle],eax
NoCAN1:
	mov	esi,offset32 PstCan2
	mov	al,[esi.KDScanCode]
	mov	ah,[esi.KDAHCode]
	mov	ebx,dword ptr [esi.KDShiftStateCMP]
	mov	cl,[esi.KDFlags]
	mov	esi,RSHCanPstHandler
	mov	edx,RSHCanPstRefData
	mov	edi,KEYTIMEOUT

	VxDCall VKD_Define_Hot_Key
IFDEF DEBUG
	jnc	short RSHD100
	debug_out "Could not define CanPst2 _RegisterStdHotKeys"
RSHD100:
ENDIF
	jc	short NoCAN2
	mov	[PstCan2.KDKeyHandle],eax
NoCAN2:

RSHDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

EndProc _RegisterStdHotKeys


;**
;
; _RegisterVMHotKey(HotKeyBufPtr,HandlrAddr,RefData,ExtFlags)
;
; ENTRY:
;	HotKeyBufPtr = address of PIF specification of hot key
;	HandlrAddr = address of key call back routine
;	RefData = Reference data for call back
;	ExtFlags = Extra hot key flags (0 for NOT Local_Key, set to Local_Key
;					for a localally disabled hot key.
;
; EXIT:
;	EAX = VKD Hot Key Handle for hot key.
;	    == 0 if failure to register
;

BeginProc _RegisterVMHotKey, PUBLIC

	enter	0,0

RVMHKHotKeyPtr	equ	dword ptr [ebp+8]
RVMHKHandler	equ	dword ptr [ebp+12]
RVMHKRefData	equ	dword ptr [ebp+16]
RVMHKExFlgs	equ	byte  ptr [ebp+20]

	push	esi
	push	edi
	push	ebx

	mov	edi,RVMHKHotKeyPtr

IFDEF DEBUG
	cmp	[edi.PIF_Ky_Scan],0
	jnz	short RVMHD10
	cmp	[edi.PIF_Ky_ShVal],0
	jnz	short RVMHD10
	cmp	[edi.PIF_Ky_ShMsk],0
	jnz	short RVMHD10
	debug_out "Hot key def is nul _RegisterVMHotKey"
RVMHD10:
ENDIF
	xor	ebx,ebx
	movzx	eax,[edi.PIF_Ky_ShMsk]
	and	eax,fPIFSh_RShf + fPIFSh_LShf
	cmp	eax,fPIFSh_RShf + fPIFSh_LShf
	jne	short IndivShft
	or	ebx,SS_Shift
	jmp	short SHiftSet

IndivShft:
	testmem [edi.PIF_Ky_ShMsk],fPIFSh_RShf
	jz	short TestLShft
	or	ebx,SS_RShift
TestLShft:
	testmem [edi.PIF_Ky_ShMsk],fPIFSh_LShf
	jz	short SHiftSet
	or	ebx,SS_LShift
SHiftSet:
	testmem [edi.PIF_Ky_ShMsk],fPIFSh_Ctrl
	jz	short IndivCtrl
	or	ebx,SS_Ctrl
IndivCtrl:
	testmem [edi.PIF_Ky_ShMsk],fPIFSh_RCtrl
	jz	short TestLCtrl
	or	ebx,SS_RCtrl
TestLCtrl:
	testmem [edi.PIF_Ky_ShMsk],fPIFSh_LCtrl
	jz	short CtrlSet
	or	ebx,SS_LCtrl
CtrlSet:
	testmem [edi.PIF_Ky_ShMsk],fPIFSh_Alt
	jz	short IndivAlt
	or	ebx,SS_Alt
IndivAlt:
	testmem [edi.PIF_Ky_ShMsk],fPIFSh_RAlt
	jz	short TestLAlt
	or	ebx,SS_RAlt
TestLAlt:
	testmem [edi.PIF_Ky_ShMsk],fPIFSh_LAlt
	jz	short AltSet
	or	ebx,SS_LAlt
AltSet:
	shl	ebx,16

	movzx	eax,[edi.PIF_Ky_ShVal]
	and	eax,fPIFSh_RShf + fPIFSh_LShf
	cmp	eax,fPIFSh_RShf + fPIFSh_LShf
	jne	short IndivShft2
	or	ebx,SS_Shift
	jmp	short SHiftSet2

IndivShft2:
	testmem [edi.PIF_Ky_ShVal],fPIFSh_RShf
	jz	short TestLShft2
	or	ebx,SS_RShift
TestLShft2:
	testmem [edi.PIF_Ky_ShVal],fPIFSh_LShf
	jz	short SHiftSet2
	or	ebx,SS_LShift
SHiftSet2:
	testmem [edi.PIF_Ky_ShVal],fPIFSh_Ctrl
	jz	short IndivCtrl2
	or	ebx,SS_Ctrl
IndivCtrl2:
	testmem [edi.PIF_Ky_ShVal],fPIFSh_RCtrl
	jz	short TestLCtrl2
	or	ebx,SS_RCtrl
TestLCtrl2:
	testmem [edi.PIF_Ky_ShVal],fPIFSh_LCtrl
	jz	short CtrlSet2
	or	ebx,SS_LCtrl
CtrlSet2:
	testmem [edi.PIF_Ky_ShVal],fPIFSh_Alt
	jz	short IndivAlt2
	or	ebx,SS_Alt
IndivAlt2:
	testmem [edi.PIF_Ky_ShVal],fPIFSh_RAlt
	jz	short TestLAlt2
	or	ebx,SS_RAlt
TestLAlt2:
	testmem [edi.PIF_Ky_ShVal],fPIFSh_LAlt
	jz	short AltSet2
	or	ebx,SS_LAlt
AltSet2:
	mov	ax,[edi.PIF_Ky_Scan]
	mov	ah,[edi.PIF_Ky_Val]
	mov	cl,CallOnPress+PriorityNotify
	or	cl,RVMHKExFlgs

	mov	esi,RVMHKHandler
	mov	edx,RVMHKRefData
	mov	edi,KEYTIMEOUT

	VxDCall VKD_Define_Hot_Key

	jc	short RVMHFail
RVMHDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

RVMHFail:
	debug_out "Could not define hot key _RegisterVMHotKey"
	xor	eax,eax
	jmp	short RVMHDone

EndProc _RegisterVMHotKey

VxD_CODE_ENDS

	END
