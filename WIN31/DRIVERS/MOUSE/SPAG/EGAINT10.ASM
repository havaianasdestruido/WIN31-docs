;----------------------------------------------------------------------------;
;   brian conte 						12/24/84     ;
;   egaint10.inc						v1.40	     ;
;   steve shaiman (mod to RevertDefault for glitch in		11/11/85     ;
;		   in graphics controller misc. register)	v1.50	     ;
;   steve shaiman (mod to ChangeRegs to clear the direction	 2/14/86     ;
;		   flag instead of assuming it's cleared)       v1.51        ;
;   steve shaiman (made Int10Vector, ChangeRegs, Int10Routine	 2/21/86     ;
;		   public as needed by erice)			v1.52	     ;
;   steve shaiman (mod to RevertDefault for glitch in		 6/09/86     ;
;		   in sequencer clocking mode register) 	v1.53	     ;
;   tom hensel (Added kludge for VGA to get correct initial      1/16/87     ;
;		   value for Miscellaneous Output Register for		     ;
;		   text mode.  Rewrote code to handle Attribute		     ;
;		   Controller Registers correctly.  Efficiency		     ;
;		   cleanup in general.)					     ;
;   tom hensel (Added Color Select Register for VGA)		 1/25/87     ;
;   tom hensel (Use IN to initialize Attribute Controller Registers	     ;
;		   index 10H - 14H at mode init for VGA)	 1/30/87     ;
;   ben hsu  (modified for mouse driver 6.02)			 2/1/87      ;
;   tom hensel (Don't reenable video after writing regs except		     ;
;		   for RevertDefault)				 2/03/87     ;
;   ben hsu  (Added cs=ds at Skyhawk_shadow and InitAttrCtrlRegs routine)    ;
;								 5/5/87      ;
;   tom hensel (Different segment usage for VGA init code)	 5/06/87     ;
;   tom hensel (New masm told us that add di,offset SRData is bad 6/04/87    ;
;   tom hensel (RET missing in InquireDriver)			 7/02/87     ;
;   ben hsu  (modified for mouse driver 6.11)			 7/06/87     ;
;   tom hensel (Change EGA version number to 1.70)		 7/06/87     ;
;   ben hsu  (modified for mouse driver 6.11.05)		 8/11/87     ;
;   tom hensel (Don't assume AH=0 returning from INT 10H chain)  2/26/88     ;
;   tom hensel (Change EGA version number to 1.71)		 2/29/88     ;
;   tom hensel (Call SetMode after INT 10H chain for VGA)	 3/01/88     ;
;   tom hensel (Initialize shadow maps for VGA with IN port)     4/14/88     ;
;   tom hensel (ChangeRegs didn't handle color/mono for VGA)     4/22/88     ;
;   tom hensel (Special CX='TH' for VGA color select register)   11/03/88    ;
;   tom hensel True blue IBM VGA cards don't handle read/write	 01/25/89    ;
;		for the Attribute Controller Registers			     ;
;		(thus violating their own spec), so we have to		     ;
;		initialize these like we do the EGA			     ;
;		(by reaching into a hardcoded BIOS location, yuck!)	     ;
;   tom hensel Fix IBM kludge correctly				08/15/89     ;
;   tom hensel Handle interrupt flag better			09/21/89     ;
;   tom hensel Added ReadVGARegs routine			12/01/89     ;
;   tom hensel Fix Attr reg problem				12/20/89     ;
;   tom hensel Another fix for Attr reg problem			01/04/89     ;
;   ken robertson Enable interrupts when possible in ReadVGARegs 01/29/90
;									     ;
;   egaint10 is an interface to the ega card which allows all of the w/o     ;
;   registers to be read from as well as written to.  this is a requirement  ;
;   in order to use interrupt-driven graphics (such as cursor update code).  ;
;   interrupt-driven graphics can be implemented on the ega if both the      ;
;   synchronous app and the interrupt code use the egaint10 interface	     ;
;   to the ega registers.  the microsoft mouse driver (version 3.0 and	     ;
;   greater) uses the egaint10 interface to the ega card.		     ;
;									     ;
;   this file contains the code that intercepts the int 10's and keeps       ;
;   shadow maps of all ega registers so that these registers can be	     ;
;   read as well as written.  note that the primary consideration was	     ;
;   speed, some of the calls need to be made in tight graphics loops.  for   ;
;   this reason, the interface may seem arbitrary and the code may seem      ;
;   unnecessarily "tricky" at time.  i've tried to document all such         ;
;   instances.	also keep in mind that there is no error checking of	     ;
;   parameters.  illegal parameters may cause unpredictable results,	     ;
;   including possibly a system crash.					     ;
;									     ;
;   this code may be used in a standalone driver, or may be incorporated     ;
;   into an app or another driver if desired.  here are the requirements     ;
;   for using this code:						     ;
;									     ;
;		include the file inside your code segment.		     ;
;									     ;
;		put the current screen mode in ah, and bits 7:4 of the	     ;
;		crtc io address ("b" for "3b4", "d" for "3d4) into bits 7:4  ;
;		of al, set ds to zero, and then call "ChangeRegs".	     ;
;									     ;
;		get the current int 10 vector and save it in "Int10Vector".  ;
;									     ;
;		set the int 10 vector to point to cs:Int10Routine.	     ;
;									     ;
;		after this, regular int 10 and extended int 10 calls may     ;
;		be executed as desired. 				     ;
;									     ;
;   the code that does this in the ega.sys standalone driver follows:	     ;
;									     ;
;		xor	ax,ax						     ;
;		mov	ds,ax						     ;
;		mov	ah,ds:[449h]					     ;
;		mov	al,byte ptr ds:[463h]				     ;
;		and	al,11110000b					     ;
;		call	ChangeRegs					     ;
;		mov	ax,cs						     ;
;		mov	ds,ax						     ;
;		assume	ds:MOUSE 					     ;
;		mov	ax,3510h					     ;
;		int	21h						     ;
;		mov	word ptr [Int10Vector],bx			     ;
;		mov	word ptr [Int10Vector+2],es			     ;
;		mov	ax,2510h					     ;
;		mov	dx,offset Int10Routine				     ;
;		int	21h						     ;
;									     ;
;   eventually ega.sys will intercept all bios calls and update its tables.  ;
;   right now it only intercepts calls to set the mode (ah=0).		     ;
;									     ;
;   ega.sys is reentrant.  this means that it is legal for an interrupt      ;
;   routine to call ega.sys while the synchronous program is in the middle of;
;   one of its calls to ega.sys.  [currently, this is only true if the	     ;
;   interrupt routine only saves and restores registers (ie makes no permanen;
;   changes) but this could be changed to accomodate interrupt routines that ;
;   make permanent changes (eg an interrupt routine that changed the palette ;
;   on a vertical retrace).]						     ;
;									     ;
;   a special note about the attribute chip registers:	the flip-flop which  ;
;   determines whether 3c0 is the address or data register must be set to    ;
;   "address" before making extended int 10 calls.  it will always be left   ;
;   in the "address" state on return.  interrupt code must be sure to set    ;
;   the flip flop to "address" before using attribute registers, and to      ;
;   return it to "address" on return.  any code which sets the flip flop     ;
;   to "data" and then depends on it being set that way must disable	     ;
;   interrupts for the length of time between setting it to "data" and the   ;
;   last time it is assumed to be "data".				     ;
;									     ;
;   this code knows nothing about the sequencer memory mode register.  this  ;
;   is because the sequencer will produce a 20 ns glitch on the cas lines    ;
;   when this register is accessed, which seems to have a chance of glitching;
;   vram even though write enable is never asserted.  therefore, reading to  ;
;   or writing to this register using these routines is an error.	     ;
;									     ;
;   this code does not restore the contents of the graphics controller	     ;
;   miscellaneous register as part of the RevertDefault (function F6).	     ;
;   this is because it appears to cause a glitch on the cas lines in a	     ;
;   similar to the sequencer memory mode register.  the rest of the code     ;
;   does not give this register any special treatment, and it is the	     ;
;   responsibility of the programmer to be careful.  this problem is	     ;
;   particularly insideous because it will only show up on EGA cards with    ;
;   the add on memory cards that have INMOS RAM chips.	Beware!!!	     ;
;									     ;
;   this code has no provisions for reading the input status registers	     ;
;   on the ega.  any code that wants to read either of the input status      ;
;   registers should do so directly.					     ;
;									     ;
;   extended int 10 call interface spec:				     ;
;									     ;
;   Read One Register							     ;
;									     ;
;	in:	ah	0F0h						     ;
;		dx:	port number					     ;
;			0h: crtc chip	   (3x4h)			     ;
;			8h: sequencer chip (3c4h)			     ;
;		       10h: graphics chips (3ceh)			     ;
;		       18h: attribute chip (3c0h)			     ;
;		       20h: misc out reg   (3c2h)			     ;
;		       28h: feature reg    (3xah)			     ;
;		       30h: gr 1 pos reg   (3cch)			     ;
;		       38h: gr 2 pos reg   (3cah)			     ;
;		bx:	ptr for ptr/data ports (first 4 above)	(bh=0, bl=ptr;
;			ignored for single registers (last 4 above)	     ;
;									     ;
;	return: ax	restored					     ;
;		bl	data						     ;
;		bh	restored					     ;
;		dx	restored					     ;
;		all others restored					     ;
;									     ;
;									     ;
;   Write One Register							     ;
;									     ;
;	in:	ah	0F1h						     ;
;		dx	port number					     ;
;			0h: crtc chip	   (3x4h)			     ;
;			8h: sequencer chip (3c4h)			     ;
;		       10h: graphics chips (3ceh)			     ;
;		       18h: attribute chip (3c0h)			     ;
;		       20h: misc out reg   (3c2h)			     ;
;		       28h: feature reg    (3xah)			     ;
;		       30h: gr 1 pos reg   (3cch)			     ;
;		       38h: gr 2 pos reg   (3cah)			     ;
;		bl	pointer value for ptr/data ports (first 4 above)     ;
;			data for single registers (last 4 above)	     ;
;		bh	data for ptr/data ports 			     ;
;			ignored for single registers			     ;
;									     ;
;	return: ax	restored					     ;
;		bl	restored					     ;
;		bh	trashed 					     ;
;		dx	trashed 					     ;
;		all others restored					     ;
;									     ;
;									     ;
;   Read Register Range 						     ;
;									     ;
;	in:	ah	0F2h						     ;
;		dx	port number					     ;
;			0h: crtc chip	   (3x4h)			     ;
;			8h: sequencer chip (3c4h)			     ;
;		       10h: graphics chips (3ceh)			     ;
;		       18h: attribute chip (3c0h)			     ;
;		es:bx	table of values 				     ;
;		ch	starting pointer value				     ;
;		cl	number of regs (must be > 1)			     ;
;									     ;
;	return: ax	restored					     ;
;		bx	restored					     ;
;		cx	trashed 					     ;
;		dx	restored					     ;
;		es	restored					     ;
;		all others restored					     ;
;									     ;
;									     ;
;   Write Register Range						     ;
;									     ;
;	in:	ah	0F3h						     ;
;		dx	port number					     ;
;			0h: crtc chip	   (3x4h)			     ;
;			8h: sequencer chip (3c4h)			     ;
;		       10h: graphics chips (3ceh)			     ;
;		       18h: attribute chip (3c0h)			     ;
;		es:bx	table of values 				     ;
;		ch	starting pointer value				     ;
;		cl	number of regs (must be > 1)			     ;
;									     ;
;	return: ax	restored					     ;
;		bx	trashed 					     ;
;		cx	trashed 					     ;
;		dx	trashed 					     ;
;		es	restored					     ;
;		all others restored					     ;
;									     ;
;									     ;
;   Read Register Set							     ;
;									     ;
;	in:	ah	0F4h						     ;
;		es:bx	table of values, where each entry consists of	     ;
;				port number	(word)			     ;
;				pointer value	(byte) (should be 0 for      ;
;							single registers)    ;
;				data		(byte)			     ;
;		cx	number of regs (must be > 1)			     ;
;									     ;
;	return: ax	restored					     ;
;		bx	restored					     ;
;		cx	trashed 					     ;
;		es	restored					     ;
;		all others restored					     ;
;									     ;
;									     ;
;   Write Register Set							     ;
;									     ;
;	in:	ah	0F5h						     ;
;		es:bx	table of values, where each entry consists of	     ;
;				port number	(word)			     ;
;				pointer value	(byte) (should be 0 for      ;
;							single registers)    ;
;				data		(byte)			     ;
;		cx	number of regs (must be > 1)			     ;
;									     ;
;	return: ax	restored					     ;
;		bx	restored					     ;
;		cx	trashed 					     ;
;		es	restored					     ;
;		all others restored					     ;
;									     ;
;   Revert To Default Registers 					     ;
;									     ;
;	in:	ah	0F6h						     ;
;									     ;
;	return: all registers restored					     ;
;									     ;
;									     ;
;   Define Default Register Table					     ;
;									     ;
;	in:	ah	0F7h						     ;
;		cx =	'TH' if user wants to program VGA specific color     ;
;			select register.  This was added version 1.74        ;
;			Only checked if on a VGA and defining Attribute      ;
;			Controller Register.				     ;
;		dx	port number					     ;
;			0h: crtc chip	   (3x4h)			     ;
;			8h: sequencer chip (3c4h)			     ;
;		       10h: graphics chips (3ceh)			     ;
;		       18h: attribute chip (3c0h)			     ;
;		       20h: misc out reg   (3c2h)			     ;
;		       28h: feature reg    (3xah)			     ;
;		       30h: gr 1 pos reg   (3cch)			     ;
;		       38h: gr 2 pos reg   (3cah)			     ;
;		es:bx  points to table of default values (all must be present;
;									     ;
;	return: ax	restored					     ;
;		bx	trashed 					     ;
;		dx	trashed 					     ;
;		es	restored					     ;
;		all others restored					     ;
;									     ;
;									     ;
;   Inquire Driver							     ;
;      in:     ah      0Fah						     ;
;	       bx      0						     ;
;									     ;
;      return: ax      restored 					     ;
;	       es:bx   nonzero (reserved)				     ;
;									     ;
;									     ;
;  note: calls 0F8h, 0F9h, and 0Fbh - 0Ffh are reserved.		     ;
;									     ;
;----------------------------------------------------------------------------;

;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include entry.inc
	include mousevar.inc
	include mouse.inc
	include mousestr.inc
	include local.inc
	include isr.inc
	include isr2.inc


;
; P U B L I C S
;

	public	ChangeRegs, Int10Routine, DestroyAllVideo
	public	egaint10DataStart, egaint10DataSize, egaint10CodeStart
	public	OffsetInt10Ret

;
; M A C R O S
;

EGAChooseMonoColorDisplay	macro

	mov	bx,offset MOUSE:PortTable
	mov	byte ptr MOUSE:[bx][0].prPortAddr,al
	add	al,6
	mov	byte ptr MOUSE:[bx][5 * SIZE PortRec].prPortAddr,al

				endm

;
; S T R U C T U R E S
;

SetRec		struc			; Used in read/write set calls

SRPortNum	dw	?		; Shadow Register Port Number
SRPtr		db	?		; Shadow Register Offset
SRData		db	?		; Shadow Register Data (Must be last!)

SetRec		ends

PortRec 	struc

PRPortAddr	dw	?		; IO port address (can change)
PRCurrTable	dw	?		; Current shadow map table
PRDefTable	dw	?		; Default shadow map table
PRNumRegs	db	?		; Number of data regs
PRModFlag	db	?		; Modified since last "rev def"

PortRec 	ends

;
; S E G M E N T S
;

abs0	segment at 0

	org	400h + 10h

Equip_Flag	dw	?		; Installed hardware

	org	400h + 87h

Info		db	?		; Mode options
Info3		db	?		; Feature bit switches

	org	400h + 0a8h

lpSavePtr	label	dword

oSavePtr	dw	?		; Offset of EGA param. control block
sSavePtr	dw	?		; Segment of EGA param. control block

.ERRNZ		($ - lpSavePtr) - 4	; Keep the vector together

abs0	ends

;
; V A R I A B L E S
;

data	segment word public 'DATA'

;
; P U B L I C S
;

	public	MyCallTable, old_screen_2, screen_buffer_2
	public	CheckSumStart, EgaDataStart

EgaDataStart	equ	$		; Start of EGA specific data

;
; This data is only used for modes F and 10 on an EGA/VGA
;	We place it here so that we can throw it away when we
;	don't have a EGA/VGA.
;

old_screen_2	db	maxcursize dup (?) ; Screen image of old cursor position

;	Buffers to save cursor data in (planes 0 & 1 and planes 2 & 3)
screen_buffer_2 db	(maxbufsize + 1) dup (?) ; [why "+1"?]

egaint10DataStart	equ	$

;
; Shadow Register Functions
;

ife	IBM

	public	PatchStart2

PatchStart2	equ	$		; Used for patching MyCallTable

endif	; NOT IBM

MyCallTable	label	word

		dw	offset MOUSE:ReadReg		; Call f0
		dw	offset MOUSE:WriteReg 		; Call f1
		dw	offset MOUSE:ReadRange		; Call f2
		dw	offset MOUSE:WriteRange		; Call f3
		dw	offset MOUSE:ReadSet		; Call f4
		dw	offset MOUSE:WriteSet 		; Call f5
		dw	offset MOUSE:RevertDefault	; Call f6
		dw	offset MOUSE:DefineDefault	; Call f7
		dw	offset MOUSE:JumpInt10		; Call f8
		dw	offset MOUSE:JumpInt10		; Call f9
		dw	offset MOUSE:InquireDriver	; Call fa

;
; INT 10 Functions
;

ife	IBM

PatchLength2	equ	($ - PatchStart2)

.ERRNZ		PatchLength2 - OpPatchLength2 ; Keep variables together

endif	; NOT IBM

;
; Register Port Information
; <Port Number, Shadow Values, Default Values, Number of Regs, Modified Flag>
;

PortTable	label	word		; Code dependent on order

PortRec		<CRTCtrlColor, offset MOUSE:CRTCRegs, offset MOUSE:DefCRTCRegs, NumCRTCRegs, 0>
PortRec		<SequencerReg, offset MOUSE:SeqRegs, offset MOUSE:DefSeqRegs, NumSeqRegs - 1, 0>
PortRec		<GraphicsCtrlAddrReg, offset MOUSE:GraphicsRegs, offset MOUSE:DefGraphicsRegs, NumGraphicsRegs, 0>
PortRec		<AttCtrlAddrReg, offset MOUSE:AttrRegs, offset MOUSE:DefAttrRegs, NumAttrRegs, 0>
PortRec		<MiscOutputRegW, offset MOUSE:MiscOutReg, offset MOUSE:DefMiscOutReg, 1, 0>
PortRec		<FeatureCtrlRegW, offset MOUSE:FeatureReg, offset MOUSE:DefFeatureReg, 1, 0>
PortRec		<Graphics1PositionReg, offset MOUSE:Gr1PosReg, offset MOUSE:DefGr1PosReg, 1, 0>
PortRec		<Graphics2PositionReg, offset MOUSE:Gr2PosReg, offset MOUSE:DefGr2PosReg, 1, 0>

PortTableEnd	label	byte

;
; These are the shadow map tables.  Order must be same as BIOS.
;

SeqRegs		db	3		; Sequencer Reset register

StartShadowMaps label	byte

	 	db	NumSeqRegs - 1 dup (?)	; Sequencer Registers
MiscOutReg	db	?			; Miscellaneous Register
CRTCRegs	db	NumCRTCRegs dup (?)	; CRT Controller Registers
AttrRegs	db	NumAttrRegs dup (?)	; Attribute Controller Regs

SizeEGAReposition EQU	$ - StartShadowMaps

GraphicsRegs	db	NumGraphicsRegs dup (?)	; Graphics Controller Regs

SizeShadowMaps	EQU	$ - StartShadowMaps

;
; These are the default shadow map tables.  Order must be same as BIOS.
;

DefSeqRegs	db	3		; Sequencer Reset register

StartDefShadowMaps label	byte

		db	NumSeqRegs - 1 dup (?)	; Sequencer Registers
DefMiscOutReg	db	?			; Miscellaneous Register
DefCRTCRegs	db	NumCRTCRegs dup (?)	; CRT Controller Registers
DefAttrRegs	db	NumAttrRegs dup (?)	; Attribute Controller Regs
DefGraphicsRegs db	NumGraphicsRegs dup (?)	; Graphics Controller Regs

;
; These aren't included in the BIOS.
;

Gr1PosReg	db	0		; Graphics 1 Position Register
Gr2PosReg	db	1		; Graphics 2 Position Register
FeatureReg	db	0		; Feature Register (Never changed)
DefGr1PosReg	db	0		; Default Graphics 1 Position Reg
DefGr2PosReg	db	1		; Default Graphics 2 Position Reg
DefFeatureReg	db	0		; Default Feature Register (Never changed)

SingleRegMod	db	0		; >0 if a single reg modified
SaveAX		dw	?		; Temp variables

EgaStateVars	label	byte		; This is reserved for the future

Version		db	MajorEGAInt10Version, MinorEGAInt10Version; Code version
CopyrightMsg	dw	offset MOUSE:Copyright ; Pointer to Copyright message
CheckSum	dw	0		 ; Code check sum accumulator
CheckSumStart	dw	offset MOUSE:SetMode	 ; Starting point for check sum
InBIOS		db	0		 ; !!!???!!! Not Used?
Copyright	db	"*** This is copyright 1984 Microsoft ***"

egaint10DataSize	equ	($ - egaint10DataStart)

data	ends

code	segment	byte public 'CODE'

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

;
; C O D E
;

egaint10CodeStart	equ	$

;-----------------------------------------------------------------------
;
; SetMode -- Called when BIOS Set Display Mode is called to setup shadow
;	     registers.
;
; Entry: [SaveAX] = Display Mode
;
; Exit:	 None
;
; Alters: AX, SI
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetMode 	proc	near		; This code is called when a bios

	push	es			; ... set mode call is made.  it
	xor	ax,ax			; ... must predict which mode
	mov	es,ax			; ... table the bios will use, so
	assume	es:abs0
	mov	al,byte ptr [Equip_Flag] ; ... the bios decision logic is
					; ... duplicated here.
	mov	ah,byte ptr [SaveAX]
	and	ax,7f30h
	test	[Info],2
	jz	SMNoMonochrome		; Jif not monochrome
	cmp	al,30h			; Change in switches?
	jnz	SMNoChange		;  No - Done
	mov	al,0B4h 		; IO addr = 3Bx for monochrome
	cmp	ah,0Fh			; Mode 15?
	jz	SMChangeRegs		;  Yes - Change shadow regs
	mov	ah,07h			; Select Mode 7
	jmp	short SMChangeRegs	; Change shadow regs

SMNoMonochrome:
	cmp	al,30h			; Change in switches?
	jz	SMNoChange		;  No - Done
	mov	al,0D4h 		; IO addr = 3Dx for color

SMChangeRegs:
	call	ChangeRegs		; Change shadow regs

SMNoChange:
	pop	es			; Restore ES
	assume	es:nothing

if2	; Pass 2 of the assembler
.ERRNZ		($ - Ignore)		; Drop into Ignore - Return
endif	; Pass 2 of the assembler

SetMode 	endp

;-----------------------------------------------------------------------
;
; Ignore -- Do Nothing just return
;
; Entry: None
;
; Exit:	 None
;
; Alters: None
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

Ignore	proc	near


ReadVGARegsDone:			; Mind if we use your ret?  Thanks.
	ret

Ignore	endp

;-----------------------------------------------------------------------
;
; ReadVGARegs - Read the VGA Registers
;
; Entry: SI != 0  ==>  Initializing, Save these values as defaults
;
; Exit:	 Shadow regs set to current values.
;	 Default shadow regs set to current values if SI != 0.
;
; Alters: AL
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ReadVGARegs	proc	near

	cmp	[fVGACode],false	; Do we have a VGA Card?
	je	ReadVGARegsDone		; No - done
	push	bx			; Save environment
	push	cx			; Save environment
	push	dx			; Save environment

;
; Save Miscellaneous Output Register
;

	mov	dx,MiscOutputRegR	; Get Miscellaneous Output Register
	in	al,dx			; Get current state of the register
	IODelay
	mov	[MiscOutReg],al		; Save value
	or	si,si			; Change default save map?
	jz	@F			; No - skip
	mov	[DefMiscOutReg],al	; Save initial

;
; Save Feature Control Register
;

@@:
	mov	dl,FeatureCtrlRegR AND 0FFH ; Get Feature Control Register
	in	al,dx			; Get current state of the register
	mov	[FeatureReg],al		; Save value
	or	si,si			; Change default save map?
	jz	@F			; No - skip
	mov	[DefFeatureReg],al	; Save initial

;
; Save Sequencer Registers
;

@@:
	mov	cx,NumSeqRegs		; Initialize 5H registers
	mov	dl,SequencerReg AND 0FFH ; Get Sequencer Register
	xor	bx,bx			; Code to select reset reg
	pushf				; Save interrupt flag state

SaveSequencerRegisters:
	mov	al,bl			; Get index
	cli				; Disable interrupts
	out	dx,al			; Send index to the Address Register
	IODelay
	inc	dx			; Choose read only register
	in	al,dx			; Get current state of the register
	sti				; Enable interrupts
	dec	dx			; Choose index register
	mov	[SeqRegs][bx],al	; Save value
	or	si,si			; Change default save map?
	jz	@F			; No - skip
	mov	[DefSeqRegs][bx],al	; Save initial

@@:
	inc	bx			; Move to the next index register
	loop	SaveSequencerRegisters	; Loop back and initialize another reg

;
; Save Graphics Controller Registers
;

	mov	bx,cx			; Code to select enable set/reset reg
	mov	cl,NumGraphicsRegs	; Initialize 9H registers
	mov	dl,GraphicsCtrlAddrReg AND 0FFH ; Get Graphics Control Addr Reg

SaveGraphicsContRegs:
	mov	al,bl			; Get index
	cli				; Disable interrupts
	out	dx,al			; Send index to the Address Register
	IODelay
	inc	dx			; Choose read only register
	in	al,dx			; Get current state of the register
	sti				; Enable interrupts
	dec	dx			; Choose index register
	mov	[GraphicsRegs][bx],al	; Save value
	or	si,si			; Change default save map?
	jz	@F			; No - skip
	mov	[DefGraphicsRegs][bx],al ; Save initial

@@:
	inc	bx			; Move to the next index register
	loop	SaveGraphicsContRegs	; Loop back and initialize another reg

;
; Save Attribute Controller Registers
;

	mov	bx,cx			; Code to select Palette
					; Register and keep video disabled
	mov	cl,NumAttrRegs		; Initialize 15H registers

SaveAttributeContRegs:
	mov	dl,byte ptr MOUSE:[PortTable][5 * SIZE PortRec].PRPortAddr
	cli				; Disable interrupts
	in	al,dx			; Initialize flip-flop to select address
	mov	al,bl			; Get index
	cmp	al,10H			; Past all palette registers?
	jb	PaletteCheckDone	;  No - skip
	or	al,PaletteAddressSource	; Code to enable video
	jmp	short GetAttrReg

;
;	We are stuck.  In order to correctly read the Palette registers
;	on a VGA, the Palette address source bit (bit 5 of the Attribute
;	Address Register) needs to be 0, but making this 0 will disable
;	video.  Then after reading the Palette registers, we need to
;	re-enable video.  But this happens so often that the screen
;	flashes.  So, we can only read these registers at init time.
;	Only loss of functionality is if the palette registers get
;	out of sync with the shadow maps after init time.
;

PaletteCheckDone:
	or	si,si			; Initializing?
	jz	NextAttrReg		;  No - skip

GetAttrReg:
	mov	dl,AttCtrlAddrReg AND 0FFH ; Get Attribute Control Address Reg
	out	dx,al			; Send index to the Address Register
	IODelay
	inc	dx			; Choose read only register
	in	al,dx			; Get current state of the register
	mov	[AttrRegs][bx],al	; Save value
	or	si,si			; Change default save map?
	jz	NextAttrReg		; No - skip
	mov	[DefAttrRegs][bx],al	; Save initial

NextAttrReg:
	sti				; Enable interrupts
	inc	bx			; Move to the next index register
	loop	SaveAttributeContRegs	; Loop back and initialize another reg

;
; Save CRT Controller Registers
;

	mov	bx,cx			; Code to select horizontal total reg
	mov	cl,NumCRTCRegs		; Initialize 19H registers
	mov	dl,byte ptr MOUSE:[PortTable][5 * SIZE PortRec].PRPortAddr
	cli				; Disable interrupts
	in	al,dx			; So that we get back to index again
	IODelay
	sub	dl,6			; Get CRT Controller Address Reg

SaveCRTContRegs:
	cli				; Disable interrupts
	mov	al,bl			; Get index
	out	dx,al			; Send index to the Address Register
	IODelay
	inc	dx			; Choose read only register
	in	al,dx			; Get current state of the register
	sti				; Enable interrupts
	dec	dx			; Choose index register
	mov	[CRTCRegs][bx],al	; Save value
	or	si,si			; Change default save map?
	jz	@F			; No - skip
	mov	[DefCRTCRegs][bx],al	; Save initial

@@:
	inc	bx			; Move to the next index register
	loop	SaveCRTContRegs		; Loop back and initialize another reg
	popf				; Restore interrupt flag state
	pop	dx			; Restore environment
	pop	cx			; Restore environment
	pop	bx			; Restore environment
	ret

ReadVGARegs	endp


;-----------------------------------------------------------------------
;
; BrstDet - determine number of scan lines for raster
;
;	BrstDet, similar to the IBM function by the same name, determines
;	whether the current raster should be 200 or 350 scanlines based on
;	the switch settings on the rear of the EGA card.  In a nutshell,
;	switch settings 0011 or 1001 indicate 350 lines, otherwise 200 lines.
;
; Entry: None
;
; Exit:  carry    ==> 200 scanlines
;	 no carry ==> 350 scanlines
;
; Alters: None
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:abs0, es:nothing, ss:nothing

BrstDet 	proc	near

	push	ax
	mov	al,[Info3]		; Get feature and switch info
	and	al,00001111b		; Mask for switches
	cmp	al,00001001b		; Most common config
	je	@F
	cmp	al,00000011b		; Less common
	je	@F
	stc				; Else set carry

@@:
	pop	ax
	ret

BrstDet 	endp

;-----------------------------------------------------------------------
;
; MakeBase - find proper video params for given mode
;
;	MakeBase, similar to the IBM function by the same name, will return
;	a pointer to the correct table of video parameters to use when
;	initializing the EGA for a given mode.	The root of the list of tables
;	is derived from the ParmPtr in the SavePtr table.
;
; Entry: AH = video mode
;	 DS = 0
;
; Exit:  ES:SI -> base of correct parameter table
;
; Alters: AX, flags
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:abs0, es:nothing, ss:nothing

MakeBase	proc	near

	les	si,[lpSavePtr]		; Load up SavePtr
	assume	es:nothing
	les	si,es:[si]		; Load up ParmPtr
	assume	es:nothing
	test	[Info],01100000b	; If 64K video memory,
	jz	mb64K			;  Yes - skip special graphics tests
	add	si,440h			; Bump to alt 640x350x1
	cmp	ah,0Fh 			; If this is what we want,
	je	mbX			;  Yes - we are done
	add	si,40h			; Bump to alt 640x350x4
	cmp	ah,10h 			; If this is what we want,
	je	mbX			;  Yes - we are done

;
; I assume that the special VGA modes 11h, 12h, and 13h are contiguous 
; and lie after the last EGA table in memory, but I don't know this for 
; sure.
;

	add	si,140h			; Bump for VGA modes 11h, 12h, 13h
	cmp	ah,11h			; Is it a VGA mode 11h?
	je	mbx			;  Yes - skip
	add	si,40h			; Bump for VGA mode 12h
	cmp	ah,12h			; Is it a VGA mode 12h?
	je	mbx			;  Yes - skip
	add	si,40h			; Bump for VGA mode 13h
	cmp	ah,13h			; Is it a VGA mode 13h?
	je	mbx			;  Yes - skip
	sub	si,640h			; Nope, not special graphics

mb64K:
	cmp	ah,3h 			; If not alpha,
	ja	@F			;  skip special alpha tests
	call	BrstDet 		; If not enhanced config,
	jc	@F			;  no adjustment needed
	add	si,4C0h			; Bump to enhanced alpha parms

@@:
	xor	al,al			; Now use mode as final index
	shr	ax,1			; Funky math does the job
	shr	ax,1
	add	si,ax

mbX:
	ret				; ES:SI -> correct table

MakeBase	endp

;-----------------------------------------------------------------------
;
; ChangeRegs - reinitialize all shadow maps and EGA state info
;
; Entry: AH = video mode
;	 AL = low byte of CRT Controller I/O address
;	      	Used in EGAChooseMonoColorDisplay macro
;	 DS = CS
;
; Exit:  DS = CS
;
; Alters: AX, SI
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ChangeRegs	proc	near

	push	cx			; Save environment
	push	di
	push	bx			; Save environment
	pushf				; save direction flag
	cld				; Moves are forward
	cmp	[fVGACode],false	; Do we have a VGA Card?
	je	HandleEGA		; No - skip
	push	dx			; Save environment

;
; CRT Controller is at 3D4h, Feature Control Register is at 3DAh for color
;

	mov	bx,offset MOUSE:PortTable
	mov	byte ptr MOUSE:[bx][0].PRPortAddr,0D4H
	mov	byte ptr MOUSE:[bx][5 * SIZE PortRec].PRPortAddr,0DAH
	mov	ah,12H			; Command code to get EGA information
	mov	bl,10H			; Command code to get EGA information
	int	10H			; Find out if currently mono or color
	or	bh,bh			; Is it color
	jz	@F			; Yes - skip

;
; CRT Controller is at 3B4h, Feature Control Register is at 3BAh for mono
;

	mov	bx,offset MOUSE:PortTable
	mov	byte ptr MOUSE:[bx][0].PRPortAddr,0B4H
	mov	byte ptr MOUSE:[bx][5 * SIZE PortRec].PRPortAddr,0BAH

@@:
	push	si			; Save environment
	mov	si,1			; Change default save maps
	call	ReadVGARegs		; Read the VGA registers
	pop	si			; Restore environment
	pop	dx			; Restore environment
	jmp	short FinishChangeRegs	; Finish up

HandleEGA:
	push	si			; Save environment
	push	es			; Save environment
	EGAChooseMonoColorDisplay	; Validate CRT Controller address
	push	ds			; Save data segment
	xor	si,si			; DS = Segment 0
	mov	ds,si			; Two instructions needed
	assume	ds:abs0
	call	MakeBase		; ES:SI -> correct table on exit
	assume	es:nothing

	mov	ax,es			; ES:SI points to correct table
	mov	ds,ax
	assume	ds:nothing
	pop	es			; DS is source, ES destination
	assume	es:MOUSE
	mov	ax,es
	add	si,5			; Move past header stuff
	mov	di,offset MOUSE:StartShadowMaps ; Destination is Shadow regs
	mov	cx,SizeShadowMaps	; Get size of Shadow registers
	shr	cx,1			; Convert to word count

if	SizeShadowMaps AND 1
	movsb				; Move odd byte if it exists
endif	; SizeShadowMaps AND 1

rep	movsw				; Move the shadow regs
	inc	di			; Skip Reset Register to
					; default shadow regs
	mov	cx,SizeShadowMaps	; Get size of Shadow registers
	sub	si,cx			; Move SI back to beginning of table
	shr	cx,1			; Convert to word count

if	SizeShadowMaps AND 1
	movsb				; Move odd byte if it exists
endif	; SizeShadowMaps AND 1

rep	movsw				; Move the shadow regs
	mov	ds,ax
	assume	ds:MOUSE			; DS = Code Segment

;
; Since the EGA has 1 less Attribute Controller Register than the VGA,
;	we need to reposition all registers that come after it.
;

	std				; Move backwards to avoid corruption
	mov	cl,SizeShadowMaps - SizeEGAReposition
	mov	di,offset MOUSE:StartShadowMaps + (SizeShadowMaps - 1)
	mov	si,di
	dec	si
rep	movsb				; Move shadow table back one
	mov	cl,SizeShadowMaps - SizeEGAReposition
	mov	di,offset MOUSE:StartDefShadowMaps + (SizeShadowMaps  - 1)
	mov	si,di
	dec	si
rep	movsb				; Move default shadow table back one

;
; Set the number of attribute registers
;

	mov	MOUSE:[PortTable][3 * SIZE PortRec].PRNumRegs,NumAttrRegs - 1
	xor	ax,ax			; Init Graphics 1 Position Reg to 0
	mov	[Gr1PosReg],al
	mov	[DefGr1PosReg],al
	inc	ax			; Init Graphics 2 Position Reg to 1
	mov	[Gr2PosReg],al
	mov	[DefGr2PosReg],al
	pop	es			; Restore environment
	assume	es:nothing
	pop	si			; Restore environment

FinishChangeRegs:
	xor	ax,ax			; Clear single regs modified flag
	mov	di,ax
	mov	bx,offset MOUSE:PortTable
	mov	cx,NumPtrData		; Number of single regs

@@:
	mov	MOUSE:[bx][di].PRModFlag,al ; Clear the modified flag
	add	di,size PortRec		; Move to next single reg in table
	loop	@B			; Clear the next modified flag
	mov	[SingleRegMod],al	; Flag no single regs modified
	popf				; Restore the environment
	pop	bx			; Restore environment
	pop	di
	pop	cx
	ret

ChangeRegs	endp

;-----------------------------------------------------------------------
;
; Int10Routine -- Interrupt 10h handler
;
; Entry: AH = Interrupt 10h function number
;	 Other regs contain parameters to INT 10h function
;
; Exit:  Return values from specified INT 10h function
;
; Alters: Nothing
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

Int10Routine	proc	far

	sti
	cmp	ah,EGAShadowStart	; Is it in our special range?
	jb	NotMine			;  No - standard DOS INT 10h call
	cmp	ah,EGAShadowEnd	
	ja	ExitInt10		;  No - pass control to old INT 10h
	cld				; Assume moves are forward
	push	ds			; Save environment (JumpInt10 depends
	push	si			;   on this!)
	push	ax
	mov	al,ah			; Get copy of function number
	and	ax,000Fh		; Convert function number to offset
	shl	ax,1			;   in jump table
	mov	si,ax			; Save offset
	call	[si][MyCallTable]	; Call shadow register routine
	assume	ds:nothing
	pop	ax			; Restore environment
	pop	si
	pop	ds
	assume	ds:nothing
	retf

;
; Check for standard INT 10h function call
;

NotMine:
	assume	ds:MOUSE
	or	ah,ah			; SetMode function?
	ja	ExitInt10		;  No - pass control to old INT 10h
	mov	[SaveAX],ax		; Save mode of SetMode
	cmp	[fVGACode],ah		; Do we have a VGA Card?
	jne	VGA_Shadow		;  Yes - skip
	push	ds			; Save environment
	push	si
	call	SetMode			; Process any data we need
	mov	ax,[SaveAX]		; Restore function number
	pop	si			; Restore environment
	pop	ds
	assume	ds:MOUSE

ExitInt10:
	assume	ds:MOUSE
	mov	byte ptr [bp-3],1	; Flag don't re-enter
	retf

VGA_Shadow:
	assume	ds:MOUSE

	mov	byte ptr [bp-3],2

OffsetInt10Ret	equ	$ + 1		; Used for patching

	mov	ax,offset MOUSE:Int10Ret

	mov	[bp-7],ax
	retf				; Return and chain to Int10Vector
					;  Re-enter at Int10Ret
Int10Ret:
	push	ax			; Save environment
	call	SetMode			; Just in case B&W switched with color
	pop	ax			; Restore environment
	retf

Int10Routine	endp

;-----------------------------------------------------------------------
;
; ReadReg -- Read One Register
;
; Entry: AH = 0F0h
;	 DX = port number
;		 0h: crtc chip      (3x4h)
;		 8h: sequencer chip (3c4h)
;		10h: graphics chips (3ceh)
;		18h: attribute chip (3c0h)
;		20h: misc out reg   (3c2h)
;		28h: feature reg    (3xah)
;		30h: gr 1 pos reg   (3cch)
;		38h: gr 2 pos reg   (3cah)
;	 BX = ptr for ptr/data ports (first 4 above)	(bh=0, bl=ptr)
;	      ignored for single registers (last 4 above)
;
; Exit: BL = value read
;
; Alters: AX, SI
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ReadReg 	proc	near

	xor	si,si			; Don't change default save maps
	call	ReadVGARegs		; Read VGA registers
	mov	si,dx			; Get the port number
	mov	si,MOUSE:[PortTable][si].PRCurrTable ; Get ptr to table entry
	cmp	dl,NumPtrData * size PortRec ; Is port an single port?
	jae	@F			;  Yes - skip

;
; Get value for register within a port
;

	mov	bl,MOUSE:[si][bx]	; Get current port value
	mov	bl_reg[bp],bl
	ret

;
; Get value for single port
;

@@:
	mov	bl,MOUSE:[si]		; Get current port value
	mov	bl_reg[bp],bl
	ret

ReadReg 	endp

;-----------------------------------------------------------------------
;
; WriteReg -- Write One Register
;
; Entry: AH = 0F1h
;	 DX = port number
;		 0h: crtc chip      (3x4h)
;		 8h: sequencer chip (3c4h)
;		10h: graphics chips (3ceh)
;		18h: attribute chip (3c0h)
;		20h: misc out reg   (3c2h)
;		28h: feature reg    (3xah)
;		30h: gr 1 pos reg   (3cch)
;		38h: gr 2 pos reg   (3cah)
;	 BL = pointer value for ptr/data ports (first 4 above)
;	      data for single registers (last 4 above)
;	 BH = data for ptr/data ports
;	      ignored for single registers
;
;	 3c0h assumed to be in an OK state
;
; Exit: None
;
; Alters: AX, BH, DX, SI
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

WriteReg	proc	near

	mov	ax,bx				; Save BX
	mov	si,dx				; Get port number
	pushf					; Save interrupt flag state
	cli					; Disable interrupts
	cmp	dl,NumPtrData * size PortRec	; Is this an single port?
	mov	dx,MOUSE:[PortTable][si].PRPortAddr	; Get pointer to table entry
	mov	MOUSE:[PortTable][si].PRModFlag,1	; Flag port has been modified
	mov	si,MOUSE:[PortTable][si].PRCurrTable	; Get pointer to current values
	jae	WRegNoPtr			; Jif single port
	xor	bh,bh				; Clear high byte of offset
	mov	MOUSE:[si][bx],ah		; Save value written
	cmp	dl,AttCtrlAddrReg AND 0FFH	; Attribute Control Reg?
	jne	@F				;  No - skip
	push	ax				; Save environment
	mov	dl,byte ptr MOUSE:[PortTable][5 * SIZE PortRec].PRPortAddr ; Initalize
	in	al,dx				; flip-flop to select address
	IODelay
	pop	ax				; Restore environment
	mov	dl,AttCtrlAddrReg AND 0FFH 	; Back to Attribute Control Reg
	out	dx,al				; Send index to the Address Reg
	IODelay
	mov	al,ah				; Get value to send to register
	out	dx,al				; Send it to the register
	popf					; Restore interrupt flag state
	ret

@@:
	out	dx,ax				; Write data
	popf					; Restore interrupt flag state
	ret

WRegNoPtr:
	mov	MOUSE:[si],al			; Save value written
	mov	[SingleRegMod],1		; Flag single reg modified
	out	dx,al				; Write Data
	popf					; Restore interrupt flag state
	ret

WriteReg	endp

;-----------------------------------------------------------------------
;
; ReadRange -- Read A Range of Registers
;
; Entry: AH = 0F2h
;	 DX = port number
;		 0h: crtc chip      (3x4h)
;		 8h: sequencer chip (3c4h)
;		10h: graphics chips (3ceh)
;		18h: attribute chip (3c0h)
;	 ES:BX = Table to store values
;	 CH = Starting port number
;	 CL = Number of regs to read (must be > 1)
;
; Exit: None
;
; Alters: AX, CX, SI
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ReadRange	proc	near

	xor	si,si			; Don't change default save maps
	call	ReadVGARegs		; Read VGA registers
	push	di			; Save environment
	mov	di,bx			; Set destination to table
	mov	si,dx			; Get port number
	mov	si,MOUSE:[PortTable][si].PRCurrTable ; Get pointer to shadow table
	xor	ax,ax
	xchg	al,ch
	add	si,ax			; Move to starting port number
	shr	cx,1			; Convert length to word count
	jnc	@F			; Jif even byte count
	movsb				; Move odd byte

@@:
rep	movsw				; Move port values to output table
	pop	di			; Restore environment
	ret

ReadRange	endp

;-----------------------------------------------------------------------
;
; WriteRange -- Write A Range of Registers
;
; Entry: AH = 0F3h
;	 DX = port number
;		 0h: crtc chip      (3x4h)
;		 8h: sequencer chip (3c4h)
;		10h: graphics chips (3ceh)
;		18h: attribute chip (3c0h)
;	 ES:BX = Table to read values from
;	 CH = Starting port number
;	 CL = Number of regs to read (must be > 1)
;
; Exit: None
;
; Alters: AX, BX, CX, DX, SI
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

WriteRange	proc	near

	push	di			; Save environment
	push	es
	mov	si,bx			; Set source to table
	mov	di,dx			; Get port number
	mov	bx,offset MOUSE:PortTable
	pushf				; Save interrupt flag state
	cli				; Disable interrupts
	mov	MOUSE:[bx][di].PRModFlag,1	; Flag port has been modified
	mov	dx,MOUSE:[bx][di].PRPortAddr	; Get physical port number
	mov	di,MOUSE:[bx][di].PRCurrTable	; Pointer to current values
	mov	ax,es
	mov	bx,ds			; ES = Data Segment
	mov	es,bx
	assume	es:MOUSE
	mov	ds,ax			; DS = Old ES
	assume	ds:nothing
	xor	ax,ax
	xchg	al,ch
	add	di,ax			; Move to first port to write
	push	cx			; Save byte count
	shr	cx,1			; Make word count
	jnc	@F			; Jif even byte count
	movsb				; Move odd byte

@@:
rep	movsw				; Move port values
	mov	ds,bx			; DS = Old DS = Code Segment
	assume	ds:MOUSE
	pop	cx			; Get byte count
	sub	di,cx			; Move back to beginning

WRangeNextReg:
	mov	ah,MOUSE:[di]		; Get byte to write
	cmp	dl,AttCtrlAddrReg AND 0FFH ; Is this the Attribute Control Reg?
	jne	WRangeNextReg1		; No - skip
	push	ax			; Save environment
	mov	dl,byte ptr MOUSE:[PortTable][5 * SIZE PortRec].PRPortAddr ; Initalize
	in	al,dx			; flip-flop to select address
	IODelay
	pop	ax			; Restore environment
	mov	dl,AttCtrlAddrReg AND 0FFH ; Back to Attribute Control Reg
	out	dx,al			; Send index to the Address Register
	IODelay
	push	ax			; Save index
	mov	al,ah			; Get value to send to register
	out	dx,al			; Send it to the register
	pop	ax			; Restore index
	jmp	short @F		; All done for this register

WRangeNextReg1:
	out	dx,ax			; AL initially contains starting reg

@@:
	inc	di			; Move to next byte
	inc	ax			; Move to next port
	loop	WRangeNextReg		; Write the specified number of ports
	popf				; Restore interrupt flag state
	pop	es			; Restore the environment
	pop	di
	ret

WriteRange	endp

;-----------------------------------------------------------------------
;
; ReadSet -- Read A Set of Registers
;
; Entry: AH = 0F4h
;	 ES:BX = Table to values, where each entry consists of
;			Port Number    (word)
;			Pointer value  (byte) (should be 0 for single regs)
;			Data           (byte)
;	 CX = Number of regs to read (must be > 1)
;
; Exit: None
;
; Alters: AX, CX, SI
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ReadSet 	proc	near

	xor	si,si			; Don't change default save maps
	call	ReadVGARegs		; Read VGA registers
	push	di			; Save environment
	mov	di,bx			; Set destination pointer to table

@@:
	mov	si,es:[di].SRPortNum	; Get requested port number
	mov	si,MOUSE:[PortTable][si].PRCurrTable ; Get pointer to current values
	mov	al,es:[di].SRPtr	; Get offset to current register value
	cbw				; Make it a word
	add	si,ax			; Point to current value
	add	di,SRData		; Set result table
	movsb				; Move value
	loop	@B			; Do next port
	pop	di			; Restore environment
	ret

ReadSet 	endp

;-----------------------------------------------------------------------
;
; WriteSet -- Write A Set of Registers
;
; Entry: AH = 0F5h
;	 ES:BX = Table to values, where each entry consists of
;			Port Number    (word)
;			Pointer value  (byte) (should be 0 for single regs)
;			Data           (byte)
;	 CX = Number of regs to write (must be > 1)
;
; Exit: None
;
; Alters: AX, CX, SI
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

WriteSet	proc	near

	push	di			; Save enviroment
	push	dx
	mov	di,bx			; Set source pointer to table
	pushf				; Save interrupt flag state
	cli				; Disable interrupts

WSetNextEntry:
	mov	si,es:[di].SRPortNum	; Get requested port number
	mov	MOUSE:[PortTable][si].PRModFlag,1	; Flag port has been modified
	mov	dx,MOUSE:[PortTable][si].PRPortAddr	; Get physical port address
	mov	si,MOUSE:[PortTable][si].PRCurrTable	; Get pointer to current values
	mov	al,es:[di].SRPtr	; Get offset to current register value
	cbw				; Make it a word
	add	si,ax			; Point to current value
	mov	ah,es:[di].SRData	; Get value from source table
	mov	MOUSE:[si],ah		; Set current value
	cmp	dl,AttCtrlAddrReg AND 0FFH ; Is this the Attribute Control Reg?
	jne	WSetNextEntry1		; No - skip
	push	ax			; Save environment
	mov	dl,byte ptr MOUSE:[PortTable][5 * SIZE PortRec].PRPortAddr ;Initalize
	in	al,dx			; flip-flop to select address
	IODelay
	pop	ax			; Restore environment
	mov	dl,AttCtrlAddrReg AND 0FFH ; Back to Attribute Control Reg
	out	dx,al			; Send index to the Address Register
	IODelay
	push	ax			; Save index
	mov	al,ah			; Get value to send to register
	out	dx,al			; Send it to the register
	pop	ax			; Restore index
	jmp	short @F		; All done for this register

WSetNextEntry1:
	out	dx,ax			; Send it to the register

@@:
	add	di,size SetRec		; Move to next register to write
	loop	WSetNextEntry		; Write all requested registers
	popf				; Restore interrupt flag state
	pop	dx			; Restore environment
	pop	di
	ret

WriteSet	endp

;-----------------------------------------------------------------------
;
; RevertDefault -- Restore the default settings of the registers.
;
; Entry: AH = 0F6h
;
; Exit: None
;
; Alters: AX, SI
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

RevertDefault	proc	near

	push	di			; Save environment
	push	es
	push	dx
	push	cx
	push	bx
	mov	ax,ds			; ES = DS = Code Segment
	mov	es,ax
	assume	es:MOUSE
	mov	bx,offset MOUSE:PortTable	; Get address of default values
	xor	cx,cx

RDefNextPtrData:
	cmp	MOUSE:[bx].PRModFlag,ch   ; Have ports been changed?
	je	RDefNotModified		   ;  No - check single ports
	mov	MOUSE:[bx].PRModFlag,ch   ; Flag port has not been changed
	mov	cl,MOUSE:[bx].PRNumRegs   ; Get number of registers
	mov	di,MOUSE:[bx].PRCurrTable ; Get address of current values
	mov	si,MOUSE:[bx].PRDefTable  ; Get address of default values
	mov	dx,cx			; Save number of registers
	shr	cx,1			; Make word count from byte count
	jnc	@F			; Jif even byte count
	movsb				; Move odd byte

@@:
rep	movsw				; Move default values to current
	mov	cx,dx			; Recover number of registers
	sub	si,dx			; Backup to beginning of default values
	mov	dx,MOUSE:[bx].PRPortAddr ; Get address of port
	mov	al,ch			; Set initial register number

RDefNextOut:
	mov	ah,MOUSE:[si]		; Get default value
	cmp	dl,SequencerReg AND 0FFH ; Sequencer?
	jne	@F			 ;  No - skip (SAS 06/09/86)
	cmp	al,SequencerClMReg	; Clock Mode Reg? (SAS 06/09/86)
	je	DontRDefOut		;  Yes - don't write to Clock Mode Reg
					;  (SAS 06/09/86)

@@:
	cmp	dl,GraphicsCtrlAddrReg AND 0FFH ; Graphics Controller?
	jne	@F			        ;  No - skip
	cmp	al,GraphicsMiscReg	; Miscellaneous Register?
	je	DontRDefOut		;  Yes - don't write to Misc. Reg

@@:
	cmp	dl,AttCtrlAddrReg AND 0FFH ; Attribute Control Reg?
	jne	RDefOut			   ;  No - skip
	pushf				; Save interrupt flag state
	push	ax			; Save environment
	mov	dl,byte ptr MOUSE:[PortTable][5 * SIZE PortRec].PRPortAddr ; Initalize
	cli				; Disable interrupts
	in	al,dx			; flip-flop to select address
	IODelay
	pop	ax			; Restore environment
	mov	dl,AttCtrlAddrReg AND 0FFH ; Back to Attribute Control Reg
	out	dx,al			; Send index to the Address Register
	IODelay
	push	ax			; Save index
	mov	al,ah			; Get value to send to register
	out	dx,al			; Send it to the register
	pop	ax			; Restore index
	popf				; Restore interrupt flag state
	jmp	short DontRDefOut	; All done for this register

RDefOut:
	out	dx,ax			; Select desired register

DontRDefOut:
	inc	si			; Move to next 
	inc	ax			; !!!???!!! should this be DEC AX
	loop	RDefNextOut		; Do next register

RDefNotModified:
	add	bx,size PortRec		; Move to next set of port values
	cmp	bx,offset MOUSE:PortTable + (NumPtrData * size PortRec)
	jl	RDefNextPtrData		; Jif more ports to do
	cmp	[SingleRegMod],ch	; Have single regs been changed?
	je	RDEFSinglesOK		;  No - done
	mov	[SingleRegMod],ch	; Flag single regs not changed

;
; Get port address
;
	mov	dl,byte ptr MOUSE:[bx + SIZE PortRec].PRPortAddr
	mov	al,[DefFeatureReg]	; Get Feature reg default value
	mov	[FeatureReg],al		; Make it the current value
	out	dx,al			; Write the value
	IODelay
	mov	dl,0C2H			; Get Miscellaneous reg address
	mov	al,[DefMiscOutReg]	; Get Misc Reg default value
	mov	[MiscOutReg],al		; Make it the current value
	out	dx,al			; Write the value
	IODelay
	mov	al,PaletteAddressSource    ; Keep video enabled
	mov	dl,AttCtrlAddrReg AND 0FFH ; Turn video back on
	out	dx,al			   ; Do it
	IODelay
	mov	dl,byte ptr MOUSE:[PortTable][5 * SIZE PortRec].PRPortAddr
	in	al,dx			; Initialize flip-flop to select address
	IODelay
	cmp	[fVGACode],false	; Do we have a VGA Card?
	jne	RDefSinglesOK		;  Yes - skip
	mov	dl,0CCH			; Get address of Graphics 1 Pos Reg
	mov	al,[DefGR1PosReg]	; Get default value for Grphx 1 Pos
	mov	[GR1PosReg],al		; Make it current value
	out	dx,al			; Write the value
	IODelay
	mov	dl,0CAH			; Get address of Graphics 2 Pos Reg
	mov	al,[DefGR2PosReg]	; Get default value for Grphx 2 Pos
	mov	[GR2PosReg],al		; Make it current value
	out	dx,al			; Write the value

RDefSinglesOK:
	pop	bx			; Restore environment
	pop	cx
	pop	dx
	pop	es
	assume	es:nothing
	pop	di
	ret

RevertDefault	endp

;-----------------------------------------------------------------------
;
; DefineDefault -- Define the default settings of the registers.
;
; Entry: AH = 0F7h
;	 CX = VGA Color Select Flag
;		5448H ('TH'): If user wants to program VGA specific color
;		  select register.  This was added version 1.74.  Only checked
;		  if on a VGA and defining Attribute Controller Register.
;
;	 DX = port number
;		 0h: crtc chip      (3x4h)
;		 8h: sequencer chip (3c4h)
;		10h: graphics chips (3ceh)
;		18h: attribute chip (3c0h)
;		20h: misc out reg   (3c2h)
;		28h: feature reg    (3xah)
;		30h: gr 1 pos reg   (3cch)
;		38h: gr 2 pos reg   (3cah)
;	 ES:BX = pointer to table of default values (all must be present)
;
; Exit: None
;
; Alters: AX, BX, SI
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

DefineDefault	proc	near

	push	di			; Save environment
	push	cx
	mov	di,dx			; DI = Port number
	mov	si,cx			; SI = Possible special VGA code
	xor	ch,ch			; No high byte
	mov	cl,MOUSE:[PortTable][di].prNumRegs ; Get number of registers
	cmp	[fVGACode],ch		; Are we on a VGA?
	je	@F			;  No - skip
	cmp	di,18h			; Is it the attribute controller regs?
	jne	@F			;  No - skip
	cmp	si,'TH'			; Is it code for VGA color select?
	je	@F			;  Yes - skip
	dec	cx			; Don't deal with color select register

@@:
	mov	si,bx			; SI = address of user buffer
	mov	bx,offset MOUSE:PortTable
	mov	MOUSE:[bx][di].PRModFlag,cl	; flag reg has been modified
	mov	[SingleRegMod],cl		; flag single reg modified
	mov	di,MOUSE:[bx][di].PRDefTable	; get pointer to default table

	mov	ax,es
	mov	bx,ds			; ES = DS = Code Segment
	mov	es,bx
	assume	es:MOUSE
	mov	ds,ax			; DS = old ES
	assume	ds:nothing
	shr	cx,1			; Make byte count a word count
	jnc	@F			; Jif even byte count
	movsb				; Move odd byte
	jcxz	DDefSingleReg		; Jif done

@@:
rep	movsw				; Move user values to table

DDefSingleReg:
	mov	es,ax			; ES = orig. ES
	assume	es:nothing
	mov	ds,bx			; DS = orig. DS
	assume	ds:MOUSE
	pop	cx			; Restore environment
	pop	di
	ret

DefineDefault	endp

;-----------------------------------------------------------------------
;
; InquireDriver -- Determines whether mouse driver is present.
;
; Entry: AH = 0FAh
;	 BX = 0
;
; Exit:  BX = 0 if mouse drive not present
;	 ES:BX = pointer to EGA Register Interface version number
;	   if present - Byte 0: Major release number
;			Byte 1: Minor release number
;
; Alters: AX, BX, ES
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

InquireDriver	proc	near

	mov	ax,ds
	mov	es,ax			; ES = DS = Data Segment
	assume	es:MOUSE
	mov	bx,offset MOUSE:EgaStateVars	; ES:BX = pointer to version number
	mov	bx_reg[bp],bx
	mov	es_reg[bp],es
	RET

InquireDriver	endp

;-----------------------------------------------------------------------
;
; JumpInt10 -- Jump to original BIOS INT 10h function
;
; Entry: AH = 0F8h-0F9h
;
; Alters:	None
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

JumpInt10	proc	near		; Very dependant on stack!

	pop	ax			; Get rid of return address
	pop	ax			; Restore original AX
	pop	si			; restore original SI
	mov	byte ptr [bp-3],1	; Flag chain down, don't return
	retf

JumpInt10	endp

DestroyAllVideo label	byte

code	ends

	end
