PAGE 58,132
;******************************************************************************
TITLE DOSUMB.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990, All Rights Reserved
;
;   Title:	DOSUMB.ASM - DOS manager device
;
;		Break UMB init code out from DOSMGR.ASM
;
;   Version:	3.10
;
;   Date:	18-Oct-1991
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   18-Oct-1991 ARR Break off from DOSMGR.ASM
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE Arena.Asm
	INCLUDE VMM.Inc
	INCLUDE opttest.inc
	INCLUDE Debug.Inc
	INCLUDE DMLocal.Inc
	INCLUDE shell.inc
	INCLUDE v86mmgr.inc
	INCLUDE ebios.inc
	INCLUDE loader.inc
	.LIST

VxD_CODE_SEG

VxD_CODE_ENDS

VxD_ICODE_SEG

VxD_ICODE_ENDS

VxD_IDATA_SEG

Extrn	INILocHiDOS:byte

VxD_IDATA_ENDS


VxD_DATA_SEG

Extrn Next_Base_DOS_Arena_Seg:dword
Extrn DM_CB_Offset:dword

	public HiDOSUMB_ProtPg,HiDosFlags,HiDOSTable,HiDOSTableCnt
	public HiDOSTotalPgs,PerVmWraithData,PerVmWraith,WantLocalHiDOS

HiDosFlags		dd	0
HiDOSUMB_ProtPg 	dd	0

HiDOSTable	db	(HIDOSMAXCNT * (SIZE HiDOSBlock)) dup (0)

HiDOSTableCnt	dd	0
HiDOSTotalPgs	dd	0

PerVmWraithData 	db	16 dup (0)

PerVmWraith		db	0		; != 0 if per VM wraith arena

WantLocalHiDOS		db	0		; != 0 if LOCAL Hi DOS

VxD_DATA_ENDS

VxD_IDATA_SEG

	public		HiDOSMemList

HiDOSCurrPgOff		dd	0
HiDOSMemList		dd	0

VxD_IDATA_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;   NAME:
;	DOSUMB_Sys_Critical_Init
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = SYS VM handle
;	EBP = Client PTR for EBX
;
;   EXIT:
;       CF set if error
;
;   USES:
;       Flags
;
;------------------------------------------------------------------------------

BeginProc DOSUMB_Sys_Critical_Init, PUBLIC

    ;
    ; Determine the way we want to manage high DOS memory (LOCAL or for WIN386)
    ;	Determine those areas which will not meet page alignment constraints
    ;	and add them as Global V86 Data areas.
    ;
	mov	edi,offset32 INILocHiDOS
	xor	esi, esi
	xor	eax,eax 			; Default value is FALSE

	VMMCall Get_Profile_Boolean

	mov	[WantLocalHiDOS],al
	xor	ecx,ecx 		; Function 0

	VMMCall Get_Next_Arena

	mov	[HiDosFlags],ecx
	mov	[Next_Base_DOS_Arena_Seg],eax
	mov	[HiDOSMemList],edx
	or	edx,edx
IFDEF DEBUG
	jnz	short DSID10
	debug_out "No Hi DOS region list??? DOSUMB_Sys_Critical_Init"
DSID10:
ENDIF
	jz	DM_SI_NoHiDOS
	cmp	dword ptr [edx],0
.erre (SIZE Common_Memory_struc) EQ 4
	jz	DM_SI_NoHiDOS

	VMMCall _GetLastV86Page

	mov	edi,eax
	shl	edi,12
	mov	esi,4096 - (16 * 2)	; Min possible size for LOCAL Hi DOS
	cmp	[WantLocalHiDOS],0
	jne	short DM_SI_AnalHiDOS
	mov	esi,4096		; For non LOCALHIDOS block must
					;   be at least a page in size
DM_SI_AnalHiDOS:
	cmp	dword ptr [edx],0
	jz	DM_SI_NoHiDOS
	movzx	ecx,[edx.CM_size]
	movzx	eax,[edx.CM_seg]
	shl	eax,4			; Seg to laddr
	shl	ecx,4			; Size in paras to size in bytes
	cmp	eax,edi
IFDEF DEBUG
	ja	short DSID20
	debug_out "Hi DOS region #EAX starts below Last V86 Page DOSUMB_Sys_Critical_Init"
DSID20:
ENDIF
	jbe	DM_SI_NextHiDOS
	cmp	ecx,esi 		; Any hope for something other than
					;   Global V86 data area?
	jb	DM_SI_MkGlbl		; No
	cmp	[HiDOSTableCnt],HIDOSMAXCNT  ; Room in table?
IFDEF DEBUG
	jb	short DSID25
	debug_out "HIDOSMAXCNT reached, table full DOSUMB_Sys_Critical_Init"
DSID25:
ENDIF
	jae	DM_SI_MkGlbl		; No room, make it Glob V86
    ;
    ; For Hi DOS -> V86MMGR (no LOCAL Hi DOS) there are two forms for block
    ;
    ;			  +-------------+
    ;			  | Next Arena, |
    ;			  |  WRAITH or	|
    ;			  |  GLOBAL Mem |
    ;			  |   block	|
    ;	    Page boundary +-------------+
    ;			  |		|
    ;			  |		|
    ;			  |  Memory of	|
    ;			  |    BLOCK	|
    ;			  |    arena	|
    ;			  |		|
    ;	    Page boundary +-------------|
    ;			  |   Arena of	|
    ;			  | LOCAL Block |
    ;			  | which is not|
    ;			  |	last	|
    ;			  +-------------|
    ;
    ;
    ;	    Page boundary +-------------+
    ;			  |		|
    ;			  |		|
    ;			  |  Memory of	|
    ;			  |    BLOCK	|
    ;			  |    arena	|
    ;			  |		|
    ;	    Page boundary +-------------|
    ;			  |   Arena of	|
    ;			  | LOCAL Block |
    ;			  | which is	|
    ;			  |	last	|
    ;			  +-------------|
    ;
    ; For Hi DOS LOCAL There are three forms of a LOCAL Hi DOS arena blocks:
    ;
    ;			  +-------------+
    ;			  | Next Arena, |
    ;			  |  WRAITH or	|
    ;			  |  GLOBAL Mem |
    ;			  |   block	|
    ;	    Page boundary +-------------+
    ;			  |		|
    ;			  |		|
    ;			  |  Memory of	|
    ;			  |    LOCAL	|
    ;			  |    arena	|
    ;			  |		|
    ;			  +-------------+
    ;			  |   Arena of	|
    ;			  | LOCAL Block |
    ;			  | which is not|
    ;			  |	last	|
    ;	    Page boundary +-------------|
    ;
    ;
    ;	    Page boundary +-------------+
    ;			  | Next Arena, |
    ;			  |  WRAITH or	|
    ;			  |  GLOBAL Mem |
    ;			  |   block	|
    ;			  +-------------+
    ;			  |		|
    ;			  |		|
    ;			  |  Memory of	|
    ;			  |    LOCAL	|
    ;			  |    arena	|
    ;			  |		|
    ;			  +-------------+
    ;			  |   Arena of	|
    ;			  | LOCAL Block |
    ;			  | which is not|
    ;			  |	last	|
    ;	    Page boundary +-------------|
    ;
    ;
    ;	    Page boundary +-------------+
    ;			  |		|
    ;			  |		|
    ;			  |		|
    ;			  |		|
    ;			  |  Memory of	|
    ;			  |    LOCAL	|
    ;			  |    arena	|
    ;			  |		|
    ;			  |		|
    ;			  |		|
    ;			  |		|
    ;			  +-------------+
    ;			  |   Arena of	|
    ;			  | LOCAL Block |
    ;			  |   which is	|
    ;			  |	last	|
    ;	    Page boundary +-------------|
    ;
	enter	28,0

	push	esi
	push	edi
	push	edx
	push	eax
	push	ecx

DMSIFragFlags		equ	dword ptr [ebp-4]
DMSIGlblFrntStart	equ	dword ptr [ebp-8]
DMSIGlblFrntSize	equ	dword ptr [ebp-12]
DMSIGlblBackStart	equ	dword ptr [ebp-16]
DMSIGlblbackSize	equ	dword ptr [ebp-20]
DMSIPgPrtStart		equ	dword ptr [ebp-24]
DMSIPgPrtSize		equ	dword ptr [ebp-28]

DMSIesi        equ     dword ptr [ebp-32]
DMSIedi        equ     dword ptr [ebp-36]
DMSIedx        equ     dword ptr [ebp-40]
DMSIMstrPtr    equ     dword ptr [ebp-40]
DMSIeax        equ     dword ptr [ebp-44]
DMSIBlkStrtLin equ     dword ptr [ebp-44]
DMSIecx        equ     dword ptr [ebp-48]
DMSIBlkSizeByt equ     dword ptr [ebp-48]

;
; Bits of DMSIFragFlags
;
DMSIIsLast		EQU	00000000000000000000000000000001B
DMSIHasTrl		EQU	00000000000000000000000000000010B
DMSFragAtFrnt		EQU	00000000000000000000000000000100B
DMSFragAtBack		EQU	00000000000000000000000000001000B
DMSFragAtFrntTooSmall	EQU	00000000000000000000000000010000B
DMSFragAtBackTooSmall	EQU	00000000000000000000000000100000B
DMSFragAtFrntPgUped	EQU	00000000000000000000000001000000B
DMSFragAtBackPgDowned	EQU	00000000000000000000000010000000B

.erre DMSIIsLast		EQ	HD_F_IsLast
.erre DMSIHasTrl		EQ	HD_F_HasTrail
.erre DMSFragAtFrnt		EQ	HD_F_FragFrnt
.erre DMSFragAtBack		EQ	HD_F_FragBack
.erre DMSFragAtFrntTooSmall	EQ	HD_F_FragFrntSml
.erre DMSFragAtBackTooSmall	EQ	HD_F_FragBackSml
.erre DMSFragAtFrntPgUped	EQ	HD_F_FragFrntUped
.erre DMSFragAtBackPgDowned	EQ	HD_F_FragBackDowned

	Begin_Touch_1st_Meg
    ;
    ; Init frame vars
    ;
	xor	ebx,ebx
	mov	DMSIFragFlags,ebx
	mov	DMSIGlblFrntStart,ebx
	mov	DMSIGlblFrntSize,ebx
	mov	DMSIGlblBackStart,ebx
	mov	DMSIGlblbackSize,ebx
	mov	DMSIPgPrtStart,eax
	mov	DMSIPgPrtSize,ecx
    ;
    ; Point at next hi dos entry in HiDOSTable
    ;
	mov	esi,offset32 HiDOSTable
	mov	eax,[HiDOSTableCnt]
	mov	ebx,SIZE HiDOSBlock
	mul	ebx
	lea	esi,[esi.eax]
	mov	eax,DMSIPgPrtStart
    ;
    ; If Local LoadHigh, make arena adjustments
    ;
	add	ecx,eax 		; Pointer to byte after block
	cmp	[WantLocalHiDOS],0
	je	short DM_SI_NoArAdj
	sub	eax,16			; Point at arena
	mov	DMSIPgPrtStart,eax
	cmp	[eax.arena_signature],arena_signature_end ; Last arena?
	jne	short DM_SI_ArAdj	; No
	setflag DMSIFragFlags,DMSIIsLast
	jmp	short DM_SI_NoArAdj	; Yes, no end adjust

DM_SI_ArAdj:
	mov	ebx,ecx
	and	ebx,00000FFFh		; End on page bound?
	jz	short DM_SI_NoArAdj	; Yes, no end adjust
	cmp	ebx,1000h -16		; Trail arena gets us to page bound?
	jne	short DM_SI_NoArAdj	; No, no end adjust
	add	ecx,16
	mov	DMSIPgPrtSize,ecx
	sub	DMSIPgPrtSize,eax
	setflag DMSIFragFlags,DMSIHasTrl
DM_SI_NoArAdj:
	testreg eax,00000FFFh		; Start on page bound?
	jz	NoFragAtFront		; Yes, no partial at front
	setflag DMSIFragFlags,DMSFragAtFrnt
	mov	ebx,eax
	add	ebx,4096 - 1
	and	ebx,0FFFFF000h		; Next page bound
	sub	ebx,eax 		; bytes to page boundary
    ;
    ; Two Cases here
    ;	For Local Hi DOS
    ;
    ;			  +-------------+  ==>		      +-------------+
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      +-------------+
    ;			  |		|  ==>		      |   Arena of  |
    ;			  |		|  ==>		      | LOCAL Block |
    ;			  |  Memory of	|  ==>		      | 	    |
    ;			  |    block	|  ==>		      | 	    |
    ;	    Page boundary |		|  ==>	Page boundary +-------------+
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      |  Frag Block |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  +-------------+  ==>		      +-------------+
    ;			  |   Arena of	|  ==>		      |   Arena of  |
    ;			  |	Block	|  ==>		      |     frag    |
    ;			  |		|  ==>		      |     block   |
    ;			  |		|  ==>		      | 	    |
    ;	    EAX --------> +-------------+  ==>	EAX --------> +-------------+
    ;
    ;
    ;	For NOT Local Hi DOS
    ;
    ;			  +-------------+  ==>		      +-------------+
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |  Memory of	|  ==>		      | 	    |
    ;			  |    block	|  ==>		      | 	    |
    ;	    Page boundary |		|  ==>	Page boundary +-------------+
    ;			  |		|  ==>		      |   Arena of  |
    ;			  |		|  ==>		      | LOCAL Block |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      +-------------+
    ;			  |		|  ==>		      | 	    |
    ;	    EAX --------->|		|  ==>	EAX---------->| Frag block  |
    ;			  +-------------+  ==>		      +-------------+
    ;			  |   Arena of	|  ==>		      |   Arena of  |
    ;			  |	Block	|  ==>		      |    frag     |
    ;			  |		|  ==>		      |    block    |
    ;			  |		|  ==>		      | 	    |
    ;			  +-------------+  ==>		      +-------------+
    ;
    ; In either case, the MIN allowable distance between EAX and the page
    ; boundary is two paragraphs so that the resultant frag block is at least
    ; one pagagraph in size
    ;
	cmp	ebx,16 * 2		; Frag Block has to be at least this big
	jb	short SetNofragAtFront	; No Global V86 data area from frag
DMSIUpFragSz:
	cmp	[WantLocalHiDOS],0
	je	short DMSINoLocFF
	add	eax,16			; Skip over arena
DMSINoLocFF:
	sub	ebx,16			; Sub off size for arena
	mov	DMSIGlblFrntStart,eax
	mov	DMSIGlblFrntSize,ebx
	jmp	short SetfragAtFront

SetNofragAtFront:
	cmp	[WantLocalHiDOS],0
	je	short NofragAtFrontOK
    ;
    ; A local Hi DOS block MUST work out properly because we have to create
    ;	the block with DOS ALLOC calls. Thus in this case we must move up
    ;	to the NEXT page boundary in order to be able to fragment properly.
    ;
    ; For NON Local Hi DOS we can simply ignore the little fragment.
    ;
	add	ebx,4096
	setflag DMSIFragFlags,DMSFragAtFrntPgUped
	jmp	short DMSIUpFragSz

NofragAtFrontOK:
	setflag DMSIFragFlags,DMSFragAtFrntTooSmall
SetfragAtFront:
	mov	eax,DMSIPgPrtStart
	mov	ecx,DMSIPgPrtSize
	add	ecx,eax
	add	eax,4096 - 1
	testmem DMSIFragFlags,DMSFragAtFrntPgUped
	jz	short Noup
	add	eax,4096
Noup:
	and	eax,0FFFFF000h		 ; Next page bound
	mov	DMSIPgPrtStart,eax
	sub	ecx,eax
	jbe	DM_SI_MkGlblP
	mov	DMSIPgPrtSize,ecx
	cmp	ecx,4096
	jb	DM_SI_MkGlblP
NoFragAtFront:
	mov	eax,DMSIPgPrtStart
	mov	ecx,DMSIPgPrtSize
	add	ecx,eax
	testreg ecx,00000FFFh		; End on page bound?
	jz	short NoFragAtBack	; Yes, no partial at back, block is
					;   page align
	setflag DMSIFragFlags,DMSFragAtBack
    ;
    ; Two cases here:
    ;
    ;	For Local Hi DOS
    ;
    ;	    ECX --------> +-------------+  ==>	ECX --------> +-------------+
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      |  Frag Block |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      +-------------+
    ;			  |		|  ==>		      |  Arena of   |
    ;			  |		|  ==>		      |  Frag Block |
    ;			  |		|  ==>		      | 	    |
    ;	    Page boundary |		|  ==>	Page boundary +-------------+
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | LOCAL Block |
    ;			  |  Memory of	|  ==>		      | 	    |
    ;			  |    block	|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  +-------------+  ==>		      +-------------+
    ;			  |   Arena of	|  ==>		      |   Arena of  |
    ;			  |	Block	|  ==>		      |     Local   |
    ;			  |		|  ==>		      |     Block   |
    ;			  |		|  ==>		      | 	    |
    ;	    EAX --------> +-------------+  ==>	EAX --------> +-------------+
    ;
    ;
    ;	For Not Local Hi DOS
    ;
    ;	    ECX --------> +-------------+  ==>	ECX --------> +-------------+
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      |  Frag Block |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      +-------------+
    ;			  |		|  ==>		      |  Arena of   |
    ;			  |		|  ==>		      |  Frag Block |
    ;			  |		|  ==>		      | 	    |
    ;	    Page boundary |		|  ==>	Page boundary +-------------+
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | LOCAL Block |
    ;			  |  Memory of	|  ==>		      | 	    |
    ;			  |    block	|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;			  |		|  ==>		      | 	    |
    ;	    EAX --------> +-------------+  ==>	EAX --------> +-------------+
    ;			  |   Arena of	|  ==>		      |   Arena of  |
    ;			  |	Block	|  ==>		      |     Local   |
    ;			  |		|  ==>		      |     Block   |
    ;			  |		|  ==>		      | 	    |
    ;			  +-------------+  ==>		      +-------------+
    ;
    ; Note that the only difference between these two cases is where EAX points
    ; which we don't care about for doing the computation.
    ;
    ; Again, the MIN distance between the page boundary and ECX is two
    ; paragraphs
    ;
	mov	edx,ecx
	mov	ebx,ecx
	and	ebx,0FFFFF000H		; Down to page boundary
	sub	edx,ebx
	cmp	edx,16 * 2		; Frag Block has to be at least this big
	jb	short SetNofragAtBack
DMSIUpFragSzBk:
	mov	ebx,ecx
	sub	edx,16			; Subtract off arena size
	sub	ebx,edx
	mov	DMSIGlblBackStart,ebx
	mov	DMSIGlblbackSize,edx
	jmp	short SetfragAtBack

SetNofragAtBack:
	cmp	[WantLocalHiDOS],0
	je	short NofragAtBackOK
    ;
    ; A local Hi DOS block MUST work out properly because we have to create
    ;	the block with DOS ALLOC calls. Thus in this case we must move down
    ;	to the NEXT page boundary in order to be able to fragment properly.
    ;
    ; For NON Local Hi DOS we can simply ignore the little fragment.
    ;
	add	edx,4096
	setflag DMSIFragFlags,DMSFragAtBackPgDowned
	jmp	short DMSIUpFragSzBk

NofragAtBackOK:
	setflag DMSIFragFlags,DMSFragAtBackTooSmall
SetfragAtBack:
	mov	ecx,DMSIPgPrtSize
	shr	ecx,12
	testmem DMSIFragFlags,DMSFragAtBackPgDowned
	jz	short NoDwn
	or	ecx,ecx
	jz	DM_SI_MkGlblP
	dec	ecx
NoDwn:
	shl	ecx,12			; If non-zero, is >= 4096
	mov	DMSIPgPrtSize,ecx
	or	ecx,ecx
	jz	DM_SI_MkGlblP
NoFragAtBack:
	mov	eax,DMSIPgPrtStart
	mov	ecx,DMSIPgPrtSize
IFDEF DEBUG
	test	eax,00000FFFh
	jz	short DstsrtOk
	debug_out "Page aligned Hi DOS region doesn't start on page DOSUMB_Sys_Critical_Init"
DstsrtOk:
	test	ecx,00000FFFh
	jz	short DszOk
	debug_out "Page aligned Hi DOS region isn't 4k granular DOSUMB_Sys_Critical_Init"
DszOk:
ENDIF
	mov	ebx,DMSIFragFlags
	and	ebx,HD_F_IsLast+HD_F_HasTrail+HD_F_FragFrnt+HD_F_FragBack+HD_F_FragFrntSml+HD_F_FragBackSml
	mov	[esi.HiDOSBFlags],bx
	cmp	[WantLocalHiDOS],0
	je	short DM_SI_NoArAdj2
	add	eax,16			; Adjust for arena at start of block
	sub	ecx,16
	testreg ebx,HD_F_HasTrail
	jz	short DM_SI_NoArAdj2
	sub	ecx,16			; Adjust for arena at end of block
DM_SI_NoArAdj2:
	shr	eax,4			; Ladd to SEG
	shr	ecx,4			; Size bytes to size paras
	mov	[esi.HiDOSSeg],ax
	mov	[esi.HiDOSSize],cx
	mov	ebx,DMSIMstrPtr
	mov	[esi.HiDOSInitBlkPnt],ebx
	mov	ebx,[HiDOSCurrPgOff]
	mov	[esi.HiDOSHandPgOff],ebx
    ;
    ; Put arena sizes back for pages computation
    ;
	add	ecx,16			; Lead arena
	testmem [esi.HiDOSBFlags],HD_F_HasTrail
	jz	short DM_SI_NoArAdj3
	add	ecx,16			; Trail arena
DM_SI_NoArAdj3:
	shr	ecx,8			; Size in paras to Size in pages
	inc	[HiDOSTableCnt]
	add	[HiDOSTotalPgs],ecx
	add	[HiDOSCurrPgOff],ecx
	xor	ecx,ecx
	mov	DMSIBlkSizeByt,ecx
	cmp	DMSIGlblFrntSize,0
	je	short DMSISkipFragFrnt

	VMMCall _Add_Global_V86_Data_Area, <DMSIGlblFrntStart,DMSIGlblFrntSize,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short DSID30
	debug_out "_Add_Global_V86_Data_Area failed 1 DOSUMB_Sys_Critical_Init"
DSID30:
ENDIF

DMSISkipFragFrnt:
	cmp	DMSIGlblBackSize,0
	je	short DM_SI_MkGlblP

	VMMCall _Add_Global_V86_Data_Area, <DMSIGlblBackStart,DMSIGlblBackSize,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short DSID40
	debug_out "_Add_Global_V86_Data_Area failed 2 DOSUMB_Sys_Critical_Init"
DSID40:
ENDIF

DM_SI_MkGlblP:
	End_Touch_1st_Meg
	pop	ecx
	pop	eax
	pop	edx
	pop	edi
	pop	esi
	leave
DM_SI_MkGlbl:
	jecxz	DM_SI_NextHiDOS
	push	edx

	VMMCall _Add_Global_V86_Data_Area, <eax,ecx,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short DSID50
	debug_out "_Add_Global_V86_Data_Area failed 3 DOSUMB_Sys_Critical_Init"
DSID50:
ENDIF

	pop	edx
DM_SI_NextHiDOS:
	add	edx,SIZE Common_Memory_struc
	jmp	DM_SI_AnalHiDOS


DM_SI_NoHiDOS:
	clc
	ret

EndProc DOSUMB_Sys_Critical_Init


;******************************************************************************
;
;   DOSUMB_Device_Init_First
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = SYS VM Handle
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	ALL but SEGS
;
;==============================================================================

BeginProc DOSUMB_Device_Init_First

	Begin_Touch_1st_Meg
    ;
    ; Set up the hi dos arena stuff
    ;
	mov	eax,[Next_Base_DOS_Arena_Seg]
    ;
    ; Question, do we have a "wraith" arena right at the end of LastV86Page?
    ;	if so, need to set up a per VM copy of this wraith arena. Also set
    ;	HiDOSUMB_ProtPg to the page number this is in if this page is not
    ;	being managed by EBIOS (page was "protected by our real mode init").
    ;
	or	eax,eax
	jz	short NoWraith
	mov	edx,eax
	and	eax,000000FFh
	cmp	eax,000000FFh		; Arena right below page boundary?
	jne	short NoWraith		; No

	VMMCall _GetLastV86Page

	shr	edx,8			; Segment to page
	cmp	edx,eax 		; Arena IN LastV86Page?
IFDEF DEBUG
	jae	short DDID05
	debug_out "Next DOS arena is below LastV86Page DOSMGR_Device_Init"
DDID05:
ENDIF
	jne	short NoWraith		; Nope
	push	edx

	VxDCall EBIOS_Get_Version

    ; EDX is page #
    ; ECX is # of pages
	pop	eax
	jc	short SetProtPg 	; No EBIOS device
	add	ecx,edx
	cmp	eax,ecx
	jae	short SetProtPg
	cmp	eax,edx
	jae	short NoProtPg		; Arena overlaps EBIOS
SetProtPg:
	mov	[HiDOSUMB_ProtPg],eax
NoProtPg:
	inc	[PerVmWraith]
	mov	esi,[Next_Base_DOS_Arena_Seg]
	shl	esi,4			; Seg to linear address
	mov	edi,offset32 PerVmWraithData
	mov	ecx,16/4
	cld
	rep	movsd			; Save the wraith arena data
NoWraith:
	End_Touch_1st_Meg
	clc
	ret

EndProc DOSUMB_Device_Init_First

;******************************************************************************
;
;   DOSUMB_Device_Init_Second
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = SYS VM Handle
;
;   EXIT:
;	Carry set if error
;
;   USES:
;	ALL but SEGS
;
;==============================================================================

BeginProc DOSUMB_Device_Init_Second

    ;
    ; Initialize the Hi DOS stuff if approp.
    ;
    ; NOTE that we rely on the fact that the LOADER leaves the hi arenas
    ;	linked in.
    ;
    ; For Hi DOS LOCAL arenas, the SYS VM accesses the REAL arenas. All other
    ;	VMs get copies. This way we don't have to do any reset work at exit
    ;	time. We return the current SYS VM state back to real mode.
    ;
    ; We have built the Hi DOS information into the HiDOSTable array at
    ;	SYS_Critical_Init, now we just have to process it.
    ;
    ; For LOCAL Hi DOS, we have to make the DOS ALLOC calls to set up the
    ; blocks on the proper boundaries, and finish initing the data structures.
    ;
    ; For NON LOCAL Hi DOS, we just have to call up the V86MMGR and tell him
    ; about these blocks that are available. We leave all Hi DOS alloced, which
    ; prevents these areas from being used in any VM
    ;
	VMMCall Get_Cur_VM_Handle

	Push_Client_State
	VMMCall Begin_Nest_Exec

	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame
	mov	esi,offset32 HiDOSTable
	mov	ecx,[HiDOSTableCnt]
	or	ecx,ecx
	jz	DDISetSYSVMLinkState
	cmp	[WantLocalHiDOS],0
	je	DoNonLocalHiDOS
DoLocalHiDOS:
    ;
    ; Set up the LOCAL Hidos arenas by processing the HiDOSTable and
    ;	making DOS calls to set up the arenas.
    ;
    ; NOTE THAT WE MUST BE VERY VERY CAREFUL NOT TO TOUCH THE FRAG BLOCK
    ; MEMORY WE SET UP IN SYS_Critical_Init AS THEY HAVE BEEN GIVEN OVER
    ; TO GLOBAL V86 DATA AREAS!
    ;
    ; NOTE THAT WE RELY ON THE FACT THAT THE LOADER LEAVES THE HIGH ARENAS
    ; LINKED IN WHEN IT STARTS PROTECTED MODE.
    ;
    ; What goes on here is:
    ;
    ;	For All Hi Dos LOCAL Blocks
    ;	    If (region has lead frag block)
    ;		SetBlock local region down to Frag Block
    ;		Alloc balance of block back
    ;	    If (region has trail frag block)
    ;		SetBlock local region down to local Block
    ;		Alloc balance of block to frag block
    ;	    If region has trail arena
    ;		HeapAlloc arena storage
    ;		Copy trail Arena
    ;	For All Hi Dos LOCAL Blocks
    ;	    Free Local Block
    ;
DISetFragBlocks:
	push	ecx
	testmem [esi.HiDOSBFlags],HD_F_FragFrnt
	jz	DEBFAR DINoFragFront
	mov	edx,[esi.HiDOSInitBlkPnt]
	movzx	ecx,[esi.HiDOSSeg]
	dec	ecx			; Account for arena
	movzx	eax,[edx.CM_seg]
	mov	[ebp.Client_ES],ax
	sub	ecx,eax 		; Size in paras of front frag
	mov	[ebp.Client_AX], 4A00h
	mov	[ebp.Client_BX], cx
	mov	eax, 21h

	VMMCall Exec_Int
IFDEF DEBUG
	testmem [ebp.Client_EFLAGS],CF_MASK
	jz	short DDID30
	debug_out "Unexpected failure of lead frag resize DOSMGR_Device_Init"
DDID30:
ENDIF
	mov	[ebp.Client_AX], 4800h
	mov	[ebp.Client_BX], 0FFFFh
	mov	eax, 21h

	VMMCall Exec_Int
IFDEF DEBUG
	testmem [ebp.Client_EFLAGS],CF_MASK
	jnz	short DDID32
	debug_out "Unexpected success of lead frag get size DOSMGR_Device_Init"
DDID32:
ENDIF
	mov	[ebp.Client_AX], 4800h
	mov	eax, 21h

	VMMCall Exec_Int
IFDEF DEBUG
	testmem [ebp.Client_EFLAGS],CF_MASK
	jz	short DDID34
	debug_out "Unexpected failure of lead frag realloc DOSMGR_Device_Init"
DDID34:
	movzx	eax,[ebp.Client_AX]
	cmp	ax,[esi.HiDOSSeg]
	je	short DDID35
	debug_out "lead frag realloc returned different SEG addr DOSMGR_Device_Init"
DDID35:
ENDIF
DINoFragFront:
	testmem [esi.HiDOSBFlags],HD_F_FragBack
	jz	DEBFAR DINoFragBack
	movzx	eax,[esi.HiDOSSeg]
	movzx	edx,[esi.HiDOSSize]
	testmem [esi.HiDOSBFlags],HD_F_HasTrail
	jz	short DISzOk			; Should ALWAYS take this jump
	debug_out "Odd, back frag with trail arena? DOSMGR_Device_Init"
	dec	edx
DISzOk:
	mov	[ebp.Client_ES],ax
	mov	[ebp.Client_AX],4A00h
	mov	[ebp.Client_BX],dx
	mov	eax, 21h

	VMMCall Exec_Int
IFDEF DEBUG
	testmem [ebp.Client_EFLAGS],CF_MASK
	jz	short DDID36
	debug_out "Unexpected failure of back frag resize DOSMGR_Device_Init"
DDID36:
ENDIF
	mov	[ebp.Client_AX], 4800h
	mov	[ebp.Client_BX], 0FFFFh
	mov	eax, 21h

	VMMCall Exec_Int
IFDEF DEBUG
	testmem [ebp.Client_EFLAGS],CF_MASK
	jnz	short DDID38
	debug_out "Unexpected success of back frag get size DOSMGR_Device_Init"
DDID38:
ENDIF
	mov	[ebp.Client_AX], 4800h
	mov	eax, 21h

	VMMCall Exec_Int
IFDEF DEBUG
	testmem [ebp.Client_EFLAGS],CF_MASK
	jz	short DDID39
	debug_out "Unexpected failure of back frag realloc DOSMGR_Device_Init"
DDID39:
	movzx	ecx,[esi.HiDOSSize]
	movzx	eax,[esi.HiDOSSeg]
	add	ecx,eax
	inc	ecx			; Plus arena of back frag
	testmem [esi.HiDOSBFlags],HD_F_HasTrail
	jz	short DDID39a
	dec	ecx
DDID39a:
	cmp	cx,[ebp.Client_AX]
	je	short DDID39b
	debug_out "back frag realloc returned wrong SEG addr DOSMGR_Device_Init"
DDID39b:
ENDIF
DINoFragBack:
	mov	[esi.HiDOSTrailArena],0
	testmem [esi.HiDOSBFlags],HD_F_HasTrail
	jz	short DINoTrail

	VMMCall _HeapAllocate,<16,0>

	or	eax,eax
IFDEF DEBUG
	jnz	short DDID90
	debug_out "Couldn't HeapAllocate Trail arena block DOSMGR_Device_Init"
DDID90:
ENDIF
	jz	DIBadBlock
	mov	[esi.HiDOSTrailArena],eax
	mov	edi,eax
	push	esi
	movzx	ecx,[esi.HiDOSSeg]
	movzx	esi,[esi.HiDOSSize]
	add	esi,ecx
	dec	esi			; Point to arena at end
	shl	esi,4
	add	esi, [ebx.CB_High_Linear]
	mov	ecx,4
	cld
	rep	movsd
	pop	esi
DINoTrail:
	movzx	eax,[esi.HiDOSSeg]
	movzx	ecx,[esi.HiDOSSize]
;;;;	    shl     eax,4		    ; SEG to Laddr
;;;;	    shr     eax,12		    ; Laddr to page #
;;;; COMBINE above inst
	shr	eax,8
;;;;	    shl     ecx,4		    ; Size paras to size bytes
;;;;	    shr     ecx,12		    ; Size bytes to size pages
;;;; COMBINE above inst
	shr	ecx,8
	push	ecx
	push	eax

	VxDCall V86MMGR_Get_Version

	cmp	eax,030Ah
IFDEF DEBUG
	jae	short DDID110
	debug_out "V86MMGR version #EAX does not have V86MMGR_GetPgStatus service DOSMGR_Device_Init"
DDID110:
ENDIF
	pop	ecx			; Start page #
	pop	edx			; page Count
	push	ebx
	push	ecx			; Start page #
	push	edx			; page Count
	jb	short DIGrbPgs		; Hmm, bad V86MMGR
	xor	ebx,ebx
DIChkNext:

	VxdCall V86MMGR_GetPgStatus

	testreg eax,V86PS_UMB
	jz	short DIGrbPgs
	testreg eax,V86PS_MAP + V86PS_EMM
	jnz	DIBadHiDOS1
	testreg eax,V86PS_XMS
	jz	DIBadHiDOS2
	inc	ecx
	dec	edx
	jnz	short DIChkNext
	pop	edx			; page Count
	pop	ecx			; Start page #
	pop	ebx
	or	[esi.HiDOSBFlags],HD_F_IsUMB
	jmp	short DIPgsSet

DIGrbPgs:
	cmp	edx,dword ptr [esp]
	jne	DIBadHiDOS4
	pop	edx		; page Count
	pop	ecx		; Start page #
	pop	ebx
	push	edx		; Save page count

	VMMCall _Assign_Device_V86_Pages,<ecx,edx,0,0>

	pop	edx		; Page count
	or	eax,eax
IFDEF DEBUG
	jnz	short DDID130
	debug_out "_Assign_Device_V86_Pages of hi dos block failed DOSMGR_Device_Init"
DDID130:
ENDIF
	jz	DEBFAR DIBadHiDOS5
DIPgsSet:
    ;
    ; Set TRUE HD_F_IsLast, this can't be done till after all DOS alloc
    ;	calls for this block have been made
    ;
	clrflag [esi.HiDOSBFlags],HD_F_IsLast
	movzx	eax,[esi.HiDOSSeg]
	dec	eax			; Point to arena
	shl	eax,4			; SEG to Laddr
	push	ebx

	VMMCall Get_Cur_VM_Handle

	add	eax, [ebx.CB_High_Linear]
	pop	ebx
	cmp	[eax.arena_signature],arena_signature_end
	jne	short DINotLast
	setflag [esi.HiDOSBFlags],HD_F_IsLast
IFDEF DEBUG
	jmp	short DINotLast2
ENDIF
DINotLast:
IFDEF DEBUG
	cmp	[eax.arena_signature],arena_signature_normal
	je	short DDID70
	debug_out "Hi DOS Block at #EAX has bad arena sig DOSMGR_Device_Init"
DDID70:
ENDIF
DINotLast2:
	pop	ecx
	add	esi,SIZE HiDOSBlock
	dec	ecx
	jnz	DISetFragBlocks
    ;
    ; Now free the LOCAL Hi DOS blocks.
    ;
DIFreeHiDOS:
	mov	esi,offset32 HiDOSTable
	mov	ecx,[HiDOSTableCnt]
	or	ecx,ecx
	jz	DEBFAR DDISetSYSVMLinkState
DIFreeHiDOSLp:
	testmem [esi.HiDOSBFlags],HD_F_IsBad
	jnz	short DIFreeNext
	mov	dx,[esi.HiDOSSeg]
	mov	[ebp.Client_ES],dx
	mov	[ebp.Client_AX],4900h
	mov	eax, 21h

	VMMCall Exec_Int

IFDEF DEBUG
	testmem [ebp.Client_EFLAGS],CF_MASK
	jz	short DDID100
	debug_out "Unexpected failure of HI DOS free call block #DX DOSMGR_Device_Init"
DDID100:
ENDIF
DIFreeNext:
	add	esi,SIZE HiDOSBlock
	loop	DIFreeHiDOSLp
	jmp	DEBFAR DDISetSYSVMLinkState

DIBadBlock:
	setflag [esi.HiDOSBFlags],HD_F_IsBad
	jmp	short DINotLast2

DIBadHiDOS4:
IFDEF DEBUG
	debug_out "Hi DOS blk spans V86MMGR boundary DOSMGR_Device_Init"
	jmp	short DIBadHiDOS3
ENDIF
DIBadHiDOS1:
IFDEF DEBUG
	debug_out "Pg #ECX is EMM, MAP owned pg, also Hi DOS page DOSMGR_Device_Init"
	jmp	short DIBadHiDOS3
ENDIF
DIBadHiDOS2:
	debug_out "#ECX is UMB pg not XMS owned, also Hi DOS page DOSMGR_Device_Init"
DIBadHiDOS3:
	pop	edx
	pop	ecx
	pop	ebx
DIBadHiDOS5:
	pop	ecx

	VMMCall End_Nest_Exec
	Pop_Client_State

	jmp	DEBFAR DDUFatal

DoNonLocalHiDOS:
    ; ESI -> HiDOSTable
    ; ECX =  HiDOSTableCnt ALREADY CHECKED != 0
    ;
    ; NOTE that here we just leave the blocks allocated. All we have to do
    ;	is call up the V86MMGR to tell him that these blocks are available.
    ;
    ; Since in this case, we just ignore any frag blocks all we have to do
    ;	is suck the page aligned block data out of HiDOSTable and make the
    ;	calls.
    ;
SetNonLocHiDOS:
	push	ecx
	movzx	eax,[esi.HiDOSSeg]
	movzx	ecx,[esi.HiDOSSize]
;;;;	    shl     eax,4		    ; SEG to Laddr
;;;;	    shr     eax,12		    ; Laddr to page #
;;;; COMBINE above inst
	shr	eax,8
;;;;	    shl     ecx,4		    ; Size paras to size bytes
;;;;	    shr     ecx,12		    ; Size bytes to size pages
;;;; COMBINE above inst
	shr	ecx,8
	push	ecx
	push	eax

	VxDCall V86MMGR_Get_Version

	cmp	eax,030Ah
IFDEF DEBUG
	jae	short DDID120
	debug_out "V86MMGR version #EAX does not have V86MMGR_SetAvailMapPgs service DOSMGR_Device_Init"
DDID120:
ENDIF
	pop	eax			; Start page #
	pop	ecx			; page Count
	jb	short SetNonLocSkip	; Hmm, bad V86MMGR

	VxDCall V86MMGR_SetAvailMapPgs
IFDEF DEBUG
	jnc	short DDID140
	debug_out "V86MMGR_SetAvailMapPgs failed DOSMGR_Device_Init"
DDID140:
ENDIF
SetNonLocSkip:
	add	esi,SIZE HiDOSBlock
	pop	ecx
	loop	SetNonLocHiDOS
    ;
    ; Set the initial Hi DOS link state in the SYS VM. We must do this here
    ;	because this call will touch the PerVMWraith Arena if there is
    ;	one, so we need to do this before it disappears (as we reclaim it).
    ;
    ; Note that arenas are already linked in, so if initial state is linked,
    ;	just need to set the control block status bit.
    ;
DDISetSYSVMLinkState:
	testmem [HiDosFlags],GNA_IsHighDOS
	jz	short DDIPClient
	testmem [HiDosFlags],GNA_HiDOSLinked
	jz	short DDINotLnkd
	mov	edx,[DM_CB_Offset]
	setflag [ebx.edx.DM_CB_Flags],DM_CB_F_HiDosMap
	jmp	short DDIPClient

DDINotLnkd:
	mov	[ebp.Client_AX],5803h
	mov	[ebp.Client_BX],0
	mov	eax, 21h

	VMMCall Exec_Int

DDIPClient:

	VMMCall End_Nest_Exec
	Pop_Client_State

	clc
	ret

DDUFatal:
	VMMcall Fatal_Memory_Error

EndProc DOSUMB_Device_Init_Second

VxD_ICODE_ENDS

VxD_CODE_SEG

;******************************************************************************
;
;   DOSMGR_Create_VM
;
;   DESCRIPTION:
;	Make sure we can allocate local Hi DOS memory.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	Carry clear
;	    OK
;	Carry Set
;	    Do not create VM
;
;   USES:
;	ALL but SEGS EBP EBX ESI EDI
;
;==============================================================================

BeginProc DOSMGR_Create_VM

	cmp	[HiDOSTableCnt],0
	je	short DCV_DoneOK		; Carry clear if jump
	cmp	[WantLocalHiDOS],0
	je	short DCV_DoneOK		; Carry clear if jump
	mov	ecx,[HiDOSTotalPgs]
	jecxz	DCV_DoneOK			; Carry still clear if jump
    ;
    ; Allocate LOCKED to make sure that mapping is possible.
    ;

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,PageLockedIfDP>

	or	eax,eax
	jz	short DCV_DoneErr
	mov	esi,[DM_CB_Offset]
	mov	[ebx.esi.DM_VM_LocHiDOSHnd],eax

	VMMCall _PageUnlock,<eax,[HiDOSTotalPgs],0,PageLockedIfDP>

DCV_DoneOK:
	clc
DCV_Done:
	ret

DCV_DoneErr:
	debug_out "Could not allocate memory for Local Hi DOS DOSMGR_Create_VM"
	mov	eax,GSDVME_InsMemV86Hi
	xor	edx,edx
	xor	ecx,ecx
	xor	ebx,ebx
	inc	ecx

	VMMCall GetSetDetailedVMError		; Set Error

	stc
	jmp	short DCV_Done

EndProc DOSMGR_Create_VM

;******************************************************************************
;
;   DOSMGR_VM_Init
;
;   DESCRIPTION:
;	Set up the initial LOCAL HiDOS block state. NOTE that we MUST
;	wait til VM_Init to do this. The reason is that the V86MMGR XMS
;	driver sets up his UMB import state at VM_Critical_Init and V86MMGR
;	is initialized after the DOSMGR. We must wait till AFTER the V86MMGR
;	sets the UMB state because we are going to alter it.
;
;	Initialize UMB link state in the new VM
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	FLAGS,EAX,EDX
;
;==============================================================================

BeginProc DOSMGR_VM_Init

    ;
    ; Set up the Initial Local Hi DOS state if appropriate
    ;
	cmp	[HiDOSTableCnt],0
	je	VMINoHiDOS
	cmp	[WantLocalHiDOS],0
	je	VMINoHiDOS

	VMMCall Test_SYS_VM_Handle		; SYS VM has real Hi DOS arenas
						; So he is all ready
	je	DVIDoneOK
	cmp	[HiDOSTotalPgs],0
	je	VMINoHiDOS
    ;
    ; Figure out if Hi DOS memory should be locked when VM is runable
    ;

	VxDCall SHELL_Get_Version

	cmp	eax,030Ah
IFDEF DEBUG
	jae	short VMID10
	debug_out "Old Shell version #EAX DOSMGR_VM_Init"
VMID10:
ENDIF
	jb	short VMIChkLnk

	VxDCall SHELL_GetVMInfo

	testreg eax,SGVMI_V86_Lock
	jz	short VMIChkLnk
	mov	edx,[DM_CB_Offset]
	setflag [ebx.edx.DM_CB_Flags],DM_CB_F_V86Locked
    ;
    ; PageLockedIfDP is NOT proper here, it is supposed to be LOCKED, period.
    ;
	xor	eax,eax
	jmp	short VMILockIt

VMIChkLnk:
	testmem [HiDosFlags],GNA_HiDOSLinked
	jz	short VMINoLock
	mov	eax,PageLockedIfDP
	mov	edx,[DM_CB_Offset]
VMILockIt:

	VMMCall _PageLock,<[ebx.edx.DM_VM_LocHiDOSHnd],[HiDOSTotalPgs],0,eax>

	or	eax,eax
IFDEF DEBUG
	jnz	short VMID20
	debug_out "Could not lock Local Hi DOS DOSMGR_VM_Init"
VMID20:
ENDIF
	jz	VMIFail
    ;
    ; Set up the Local HI DOS areas. We will set these up as pageable V86
    ;	areas and map the handle in.
    ;
VMINoLock:
	mov	esi,offset32 HiDOSTable
	mov	ecx,[HiDOSTableCnt]
VMISetBlocks:
	push	ecx
	movzx	eax,[esi.HiDOSSeg]
	dec	eax				; Lead arena
	shr	eax,8				; Seg to Page#
	movzx	ecx,[esi.HiDOSSize]
	inc	ecx				; Lead arena
	testmem [esi.HiDOSBFlags],HD_F_HasTrail
	jz	short VMINoTrl
	inc	ecx				; Trail arena
VMINoTrl:
	shr	ecx,8				; Para cnt to page cnt
	push	ecx
	push	eax
	mov	edx,[DM_CB_Offset]
	testmem [esi.HiDOSBFlags],HD_F_IsBad
	jnz	short VMISetArenas
	testmem [ebx.edx.DM_CB_Flags],DM_CB_F_V86Locked
	jnz	short VMISetArenas
    ;
    ; Local block is not hard locked. Set the pages it uses as pageable
    ;	V86 pages so that the following MapIntoV86 will not LOCK the
    ;	memory (lock associated with mapping) so that the mem is left
    ;	pageable. We will then park on the DOS link/Unlink UMB call
    ;	and turn various pages pageability on and off as the memory
    ;	gets allocated.
    ;

	VMMCall _SetResetV86Pageable,<ebx,eax,ecx,PageSetV86Pageable>

IFDEF DEBUG
	or	eax,eax
	jnz	short VMID23
	debug_out "Unexpected failure of SetResetV86Pageable DOSMGR_VM_Init"
VMID23:
ENDIF
VMISetArenas:
    ;
    ; Initialize the arenas at the beginning and end of the block
    ;
	mov	edx,[DM_CB_Offset]

	VMMCall _PageGetSizeAddr,<[ebx.edx.DM_VM_LocHiDOSHnd],0>

	or	eax,eax
IFDEF DEBUG
	jnz	short VMID25
	debug_out "Unexpected failure of _PageGetSizeAddr DOSMGR_VM_Init"
VMID25:
ENDIF
	jz	VMIFailP
	mov	edi,edx
	mov	eax,[esi.HiDOSHandPgOff]
	shl	eax,12
	add	edi,eax
	mov	al,arena_signature_normal
	testmem [esi.HiDOSBFlags],HD_F_IsLast
	jz	short VMISetMark1
	mov	al,arena_signature_end
VMISetMark1:
	mov	[edi.arena_signature],al
	testmem [esi.HiDOSBFlags],HD_F_IsBad
	jz	short VMISetNmOw
	mov	[edi.arena_owner],0008		; Bogus owner
	jmp	short VMIOwnSet

VMISetNmOw:
	mov	[edi.arena_owner],arena_owner_system	; Free
VMIOwnSet:
	movzx	eax,[esi.HiDOSSize]
	mov	[edi.arena_size],ax
	testmem [esi.HiDOSBFlags],HD_F_HasTrail ; Trail arena at end of block?
	jz	short VMINoTl2			; No
	mov	eax,dword ptr [esp+4]		; Size in pages of block
	shl	eax,12				; To size in bytes
	sub	eax,10h 			; Arena at end of last page
	add	edi,eax 			; Point at trail arena
	push	esi
	mov	esi,[esi.HiDOSTrailArena]
	or	esi,esi
	jz	short VMINoTl2P
	mov	ecx,4				; 10h bytes
	cld
	rep	movsd
VMINoTl2P:
	pop	esi
VMINoTl2:
    ;
    ; Map the block into the VM.
    ;
	mov	edx,[DM_CB_Offset]
	pop	eax
	pop	ecx

	VMMCall _MapIntoV86,<[ebx.edx.DM_VM_LocHiDOSHnd],ebx,eax,ecx,[esi.HiDOSHandPgOff],0>

	pop	ecx
	or	eax,eax
IFDEF DEBUG
	jnz	short VMID30
	debug_out "_MapIntoV86 failed DOSMGR_VM_Init"
VMID30:
ENDIF
	jz	short VMIFail
VMINxtBlk:
	add	esi,SIZE HiDOSBlock
	dec	ecx
	jnz	VMISetBlocks
VMINoHiDOS:
	testmem [HiDosFlags],GNA_IsHighDOS
	jz	short DVIDoneOK

	Push_Client_State
	VMMCall Begin_Nest_Exec

	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame
	mov	[ebp.Client_AX],5803h
	mov	[ebp.Client_BX],0
	testmem [HiDosFlags],GNA_HiDOSLinked
	jz	short DSVINotLnkd
	mov	edx,[DM_CB_Offset]
	setflag [ebx.edx.DM_CB_Flags],DM_CB_F_HiDosMap
	inc	[ebp.Client_BX]
DSVINotLnkd:
	mov	eax, 21h

	VMMCall Exec_Int

	VMMCall End_Nest_Exec
	Pop_Client_State

DVIDoneOK:
	clc
DVIDone:
	ret

VMIFailP:
	add	esp,4*3
VMIFail:
	mov	eax,GSDVME_InsMemV86Hi
	xor	edx,edx
	xor	ecx,ecx
	inc	ecx

	VMMCall GetSetDetailedVMError		; Set Error

	stc
	jmp	short DVIDone

EndProc DOSMGR_VM_Init

;******************************************************************************
;
;   DOSMGR_Resume_VM
;
;   DESCRIPTION:
;	Lock the Local Hi DOS memory block if appropriate
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;	Carry clear
;	Carry Set
;	    Couldn't Resume
;
;   USES:
;	EAX,EDX,ECX,EDI,FLAGS
;
;==============================================================================

BeginProc DOSMGR_Resume_VM

	mov	edi,[DM_CB_Offset]
	testmem [ebx.edi.DM_CB_Flags],DM_CB_F_V86Locked
	jz	short RVMNoWrth
	cmp	[ebx.edi.DM_Wraith_Page_Hand],0
	je	short RVMNoWrth

	VMMCall _PageLock,<[ebx.edi.DM_Wraith_Page_Hand],1,0,0>

	or	eax,eax
	jz	short RVMFail
RVMNoWrth:
	cmp	[HiDOSTableCnt],0
	je	short RVMNoHiDOS	; Carry clear if jump
	cmp	[WantLocalHiDOS],0
	je	short RVMNoHiDOS	; Carry clear if jump
	cmp	[HiDOSTotalPgs],0
	je	short RVMNoHiDOS	; Carry clear if jump
	bts	[ebx.edi.DM_CB_Flags],DM_CB_F_IResumeBit
	jnc	short RVMNoHiDOS	; Carry clear if jump
	xor	eax,eax
	testmem [ebx.edi.DM_CB_Flags],DM_CB_F_V86Locked
	jnz	short RVMLockIt
	mov	eax,PageLockedIfDP
	testmem [ebx.edi.DM_CB_Flags],DM_CB_F_HiDosMap
	jz	short RVMNoHiDOS	; Carry clear if jump
RVMLockIt:

	VMMCall _PageLock,<[ebx.edi.DM_VM_LocHiDOSHnd],[HiDOSTotalPgs],0,eax>

	or	eax,eax
	jz	short RVMFailUnLockWr
RVMNoHiDOS:
	ret

RVMFailUnLockWr:
	testmem [ebx.edi.DM_CB_Flags],DM_CB_F_V86Locked
	jz	short RVMFail
	cmp	[ebx.edi.DM_Wraith_Page_Hand],0
	je	short RVMFail

	VMMCall _PageUnlock,<[ebx.edi.DM_Wraith_Page_Hand],1,0,0>

RVMFail:
	trace_out "PageLock failed, DOSMGR_Resume_VM"
	stc
	jmp	short RVMNoHiDOS

EndProc DOSMGR_Resume_VM

;******************************************************************************
;
;   DOSMGR_Suspend_VM
;
;   DESCRIPTION:
;	Unlock the Local Hi DOS memory block if appropriate
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	EAX,EDX,ECX,EDI,FLAGS
;
;==============================================================================

BeginProc DOSMGR_Suspend_VM

	mov	edi,[DM_CB_Offset]
	cmp	[HiDOSTableCnt],0
	je	short SVMNoHiDOS	; Carry clear if jump
	cmp	[WantLocalHiDOS],0
	je	short SVMNoHiDOS	; Carry clear if jump
	cmp	[HiDOSTotalPgs],0
	je	short SVMNoHiDOS	; Carry clear if jump
	xor	eax,eax
	testmem [ebx.edi.DM_CB_Flags],DM_CB_F_V86Locked
	jnz	short SVMUnLockIt
	mov	eax,PageLockedIfDP
	testmem [ebx.edi.DM_CB_Flags],DM_CB_F_HiDosMap
	jz	short SVMNoHiDOS	; Carry clear if jump
SVMUnLockIt:

	VMMCall _PageUnlock,<[ebx.edi.DM_VM_LocHiDOSHnd],[HiDOSTotalPgs],0,eax>

IFDEF DEBUG
	or	eax,eax
	jnz	short SVMD10
	debug_out "PageUnlock failed?? DOSMGR_Suspend_VM"
SVMD10:
ENDIF
SVMNoHiDOS:
	testmem [ebx.edi.DM_CB_Flags],DM_CB_F_V86Locked
	jz	short SVMNoWrth
	cmp	[ebx.edi.DM_Wraith_Page_Hand],0
	je	short SVMNoWrth

	VMMCall _PageUnlock,<[ebx.edi.DM_Wraith_Page_Hand],1,0,0>

SVMNoWrth:
	clc
	ret

EndProc DOSMGR_Suspend_VM

VxD_CODE_ENDS

	END
