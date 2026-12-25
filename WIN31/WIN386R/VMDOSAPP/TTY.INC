;
;
;    (C) Copyright MICROSOFT Corp. 1986-1990
;
;    ************* MICROSOFT CONFIDENTIAL ******************
;

.386p
?386 = 1

V86INC	EQU	1

IF1
    IFDEF DEBUG
	%out DEBUG VERSION!!!!!
    ENDIF
ENDIF

;
; NOTE: The following sets the WINOLDAP type to Compact Model, which
;	in fact WINOLDAP is as it has two data segments (DATA and _CDATA).
;	You will note, however, that WINOLDAP is LINKed with the small
;	model library, this is not an error. For Library calling
;	purposes, Compact and Small model are identical.
;
memC	equ	1

;
; Version for WIN386
;
W386VERMAX equ	   030Ah
W386VERMIN equ	   030Ah

;
; Versions for the grabber
;
GRB_VER_MAJOR_LOW    EQU     3	; Major Version must be >= to this
GRB_VER_MAJOR_HIGH   EQU     3	; Major Version must be <= to this
GRB_VER_MINOR_LOW    EQU     0	; Minor Version must be >= to this
GRB_VER_MINOR_HIGH   EQU     0ah ; Minor Version must be <= to this

;
; Version for Clipboard API
;
OLD_APP_CLIP_VERSION	EQU	0200H

;
; The following EQU defines the Max number of VMs we allow
;
MAX_PHYS_VM	equ	64

;
; The following EQU defines the default priority for Apps that don't give it
;    in the PIF file.
;
DEFAULT_PRIORITY equ	100

;
; The following EQU defines the Max size of the VM Event QUEUE
;
MAX_VMEVENTS	equ	48

;
; The following EQU defines the Max number "SHELL" DDE Servers we can converse
; with about the app ICON
;
MAX_DDESERV	equ	16

;
; This is the special ICON DDE data structure
;
ICONDDEDATA struc

    IDDEDFlags	    dw	    ?	; Standard DDE data flags
    IDDEDunused     dw	    ?	; format, unused on this
    IDDEDWid	    dw	    ?	; Width arg to CreateIcon
    IDDEDHgt	    dw	    ?	; Height arg to CreateIcon
    IDDEDPln	    db	    ?	; nPlanes arg to CreateIcon
    IDDEDBPix	    db	    ?	; nBitsPixel arg to CreateIcon
    IDDEDAndBit     dd	    ?	; Ptr to AND mask bits
    IDDEDXorBit     dd	    ?	; Ptr to XOR mask bits

ICONDDEDATA ends

;
; Physical VM data structure in CDATA SEGMENT
;
Phys_VM_Ent	struc
Phys_VM_Whnd	dw	?	; Window handle, = 0 if entry is free
Phys_VM_SS	dw	?	; SS of phys VM (instance handle)
Phys_VM_Flags	dd	?	; Flags
Phys_VM_VMHand	dd	?	; VM Handle
Phys_VM_TaskHnd dw	?	; Windows Task handle
Phys_VM_Ent	ends

;
; Masks for Phys_VM_Flags
;
Phys_VM_Active	  equ	  00000000000000000000000000000001B
Phys_VM_ActiveBit equ	  0		    ; Phys VM is OK to run
;
; OTHER BITS SAME AS StatusFlags. See STATUSFL.INC
;

;
; Values for the MouseDown variable
;
MOUSEDOWNMOUSE	equ	1
MOUSEDOWNKEY	equ	2

;
; Values for the prevFullScreenState variable
;
WASDISPLAY	equ	1
WASPHYSICAL	equ	2

;
; NOTE!!!!! Make sure msgMax is EVEN!!!!!!!!!
;
msgMax		equ	254	; maximum length of messages, Max supported by user

MaxCol		equ	80	; Max length of various string things (like OutBuf)

;
; IDs of dialog boxes
;
; WARNING DO NOT CHANGE THESE WITHOUT ALSO CHANGING MENU.H!!!!!!
;
DID_PARAMETERS	equ	1
    PARM_PARAMS     equ     100
DID_DESTROY	equ	2
DID_CONTENTION	equ	3
    CONT_APP1	    equ     201
    CONT_APP2	    equ     200
    CONT_DEV	    equ     100
DID_SETTINGS	equ	4
    SETT_OK	    equ     1
    SETT_CAN	    equ     2
    SETT_WIND	    equ     5
    SETT_FSCN	    equ     6
    SETT_BACK	    equ     8
    SETT_EXCL	    equ     9
    SETT_FPRI	    equ     10
    SETT_BPRI	    equ     11
    SETT_TERM	    equ     12
;
; IDs of menus
;
; WARNING DO NOT CHANGE THESE WITHOUT ALSO CHANGING MENU.H!!!!!!
;
ID_WOMENU	equ	500
;
; IDs of various STRINGTABLE entries
;
; WARNING DO NOT CHANGE THESE WITHOUT ALSO CHANGING MENU.H!!!!!!
;
NOCLSBIAS	equ	00040h
OKCRASHBIAS	equ	NOCLSBIAS

msgCrash8	equ	00038H	; GSDVME_DevNukeHdwr
msgCrash7	equ	00037H	; GSDVME_DevNuke
msgCrash6	equ	00036H	; GSDVME_UserNuke - NO MESSAGE FOR THIS ONE!
msgCrash5	equ	00035H	; GSDVME_InvalFlt
msgCrash4	equ	00034H	; GSDVME_InvalGpFlt
msgCrash3	equ	00033H	; GSDVME_InvalPgFlt
msgCrash2	equ	00032H	; GSDVME_InvalInst
msgCrash1	equ	00031H	; GSDVME_PrivInst
msgCrash	equ	00030H	; Basic crash
msgOkCrash8	equ	msgCrash8 + OKCRASHBIAS
msgOkCrash7	equ	msgCrash7 + OKCRASHBIAS
msgOkCrash5	equ	msgCrash5 + OKCRASHBIAS
msgOkCrash4	equ	msgCrash4 + OKCRASHBIAS
msgOkCrash3	equ	msgCrash3 + OKCRASHBIAS
msgOkCrash2	equ	msgCrash2 + OKCRASHBIAS
msgOkCrash1	equ	msgCrash1 + OKCRASHBIAS
msgExtMem8	equ	08028h	; GSDVME_InsMemDev
msgExtMem7	equ	08027h	; GSDVME_InsMemVM
msgExtMem6	equ	08026h	; GSDVME_InsMemVid
msgExtMem5	equ	08025h	; GSDVME_InsMemV86Hi
msgExtMem4	equ	08024h	; GSDVME_InsMemEMS
msgExtMem3	equ	08023h	; GSDVME_InsMemXMS
msgExtMem2	equ	08022h	; GSDVME_InsV86Space
msgExtMem1	equ	08021h	; GSDVME_InsMemV86
msgExtMem8nc	equ	msgExtMem8 + NOCLSBIAS
msgExtMem7nc	equ	msgExtMem7 + NOCLSBIAS
msgExtMem6nc	equ	msgExtMem6 + NOCLSBIAS
msgExtMem5nc	equ	msgExtMem5 + NOCLSBIAS
msgExtMem4nc	equ	msgExtMem4 + NOCLSBIAS
msgExtMem3nc	equ	msgExtMem3 + NOCLSBIAS
msgExtMem1nc	equ	msgExtMem1 + NOCLSBIAS

msgUglyTsr	equ	08019H	; High bit set so ShowError will print it too
msgShare	equ	08018H	; High bit set so ShowError will print it too
msgIconProb	equ	08017H	; High bit set so ShowError will print it too
msgIconProbnc	equ	msgIconProb + NOCLSBIAS
msgBadHtKy	equ	08016H	; High bit set so ShowError will print it too
msgBadHtKync	equ	msgBadHtKy + NOCLSBIAS
msgActive2	equ	00015H
msgNoAccess	equ	08014H	; High bit set so ShowError will print it too
msgNoHandles	equ	08013H	; High bit set so ShowError will print it too
msgBadDisplay	equ	00012H
msgNoFile	equ	08011H	; High bit set so ShowError will print it too
msgNoPaint	equ	00010H
msgNoPaintnc	equ	msgNoPaint + NOCLSBIAS

msgNoMemFontList equ    0000FH  ; Also defined in FONTDLG.C and MENU.H
msgCanDisp	equ	0000EH
msgNotWind	equ	0000DH
msgResmErr	equ	0000CH
msgResmErrnc	equ	msgResmErr + NOCLSBIAS
msgBadVer	equ	0000BH
msgBadPaste	equ	0000AH
msgNoClip	equ	00009H	; Not enough memory for clipboard
msgNoClipnc	equ	msgNoClip + NOCLSBIAS
;
; NOTE: msgNoMem MUST BE 8!!!!! It must be the same value as the DOS
;	insufficient memory error.
;
msgNoMem	equ	00008H	; index of out of memory message
msgNoMemnc	equ	msgNoMem + NOCLSBIAS
msgSuspErr	equ	00007H
msgBadSys	equ	00006H
msgPasteErr	equ	00005H
msgActive	equ	00004H
msgBadDir	equ	00003H
msgNoExec	equ	00002H
;
; Menu Item strings in STRINGTABLE
;
; WARNING DO NOT CHANGE THESE WITHOUT ALSO CHANGING MENU.H!!!!!!
;
cmCopy		equ	0FFF0H
cmPaste 	equ	0FFF1H
cmMark		equ	0FFF2H
cmScroll	equ	0FFF3H
cmControl	equ	0FFF5H
cmSelect	equ	0FFF6H
cmInactive	equ	0FFF7H
cmEdit		equ	0FFF9H
cmFont		equ	0FFFAh
cmWinMouse	equ	0FFFBh

;
; Profile strings in STRINGTABLE
;
; WARNING DO NOT CHANGE THESE WITHOUT ALSO CHANGING MENU.H!!!!!!
;
psCmdEnv	equ	00400H
;
; flags for pifBehavior combined with pifMsFlags
;
fScreen 	equ	10000000b
fForeground	equ	01000000b
f8087		equ	00100000b
fKeyboard	equ	00010000b
fNoGrab 	equ	00001000b
fNoSwitch	equ	00000100b
fGraphics	equ	00000010b
fResident	equ	00000001b

fCOM1		equ	10000000b
fCOM2		equ	01000000b
fDestroy	equ	00010000b

BadBits 	equ (fScreen+fKeyboard+fResident+fNoSwitch)
FullScreenBits	equ (fScreen)
PhysBits	equ (fKeyBoard)

; flags for pifFlags

fParam		equ	01000000b
fSwap		equ	00100000b

;
; Number of chars of old app name put in old app Icon
;
MaxIconNameLen	equ	3

include 	statusfl.inc
