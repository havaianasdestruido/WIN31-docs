PAGE 58,132
;******************************************************************************
TITLE DMREAL.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1991, All Rights Reserved
;
;   Title:	DMREAL.ASM - DOS manager real-mode initialization
;
;		Contains the real-mode intialization segment
;
;		DOSMAPPE.ASM, INT21MAP.ASM, and I21DISK.ASM contain the
;		components of DOSMGR which are responsible for the mapping
;		of DOS software INT calls from Protected Mode (windows).
;
;		FINDINST.ASM contains the DOS instance data location
;		code together with the services for instancing DOS device
;		drivers and adding devices to the device chain.
;
;		DOSPATCH.ASM contains the code which performs needed patches
;		to the DOS code to prevent certain blocking operations which
;		would shut down scheduling, and several other patches to detect
;		incompatible operations, or modify DOS behavior for the WIN386
;		environment.
;
;		DOSTRANS.ASM contains the text strings for the DOSMGR device.
;		These are always put in this file so that the device can be
;		easily translated for use in foreign countries.
;
;   Version:	3.00
;
;   Date:	20-Jun-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   06-Jun-1991 FJ  Split from DOSMGR.ASM
;
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
IFDEF	DBCS
	INCLUDE dbcs.inc
ENDIF	; DBCS
	INCLUDE Arena.Asm
	INCLUDE VMM.Inc
	INCLUDE opttest.inc
	INCLUDE Debug.Inc
	INCLUDE DMLocal.Inc
	INCLUDE DsuSfTst.Inc
	INCLUDE DosTrans.Inc
	.LIST



;******************************************************************************
;******************************************************************************
;
; Real mode initialization code
;
; This code sets up the reference data for the PM device init
;
; 7-Jun-91  FJ	Code checks TSRs for the good, the bad and the ugly
;
;******************************************************************************

VxD_REAL_INIT_SEG

OPTION_ROM	STRUC
ROM_RECOGNITION DW	?		; HOLDS 0AA55 WORD IF REAL OPTION ROM
ROM_LEN 	DB	?		; BYTE HOLDING ROM SIZE / 512
ROM_ENTRY	DB	?		; WHERE CODE STARTS IN OPTION ROM
OPTION_ROM	ENDS

INSTANCEDATA   STRUC
i_offset      dw ?
i_segment     dw ?
i_size	      dw ?
INSTANCEDATA   ENDS
INSTANCEDATASZ	EQU 6

MAX_NUM_ARENAS	EQU 50
MAX_NUM_INST_TSRS   EQU 50
MAX_NUM_NAMES	EQU 50

InstInfoPtr dw	0		; remains 0 if nothing to instance,
				; otherwise pointer to InstList

ROMDOS_pages  dw  MAX_ROMDOS_PAGES+2 dup(0)

Service_Entry	dd  0

;; allocate a list of arenas. To be filled in by fnGetArenas
ArenaList   db	(MAX_NUM_ARENAS * ARENAINFOSZ) dup (0)
InstList    db	(MAX_NUM_INST_TSRS * INSTANCEDATASZ) dup (0)

InstanceTSRs db (TABLE_ENTRY_LENGTH*MAX_NUM_NAMES) dup (0)
UglyTSRs     db (TABLE_ENTRY_LENGTH*MAX_NUM_NAMES) dup (0)
BadTSRs      db (TABLE_ENTRY_LENGTH*MAX_NUM_NAMES) dup (0)

IgnoreBADTSRs	db  False

Extrn	Bad_TSR_msg:byte
Extrn	Bad_TSR_msg_2:byte
Extrn	Bad_TSR_msg_3:byte

Extrn	Section:byte
Extrn	Inst_keyname:byte
Extrn	Ugly_keyname:byte
Extrn	Bad_keyname:byte

Extrn	fnGetArenas:near

BeginProc DOSMGR_init, PUBLIC

	test	bx, Duplicate_Device_ID
	jnz	DOSMGR_NoLoad	    ; don't load if a DOSMGR device has already
				    ; loaded. This allows the DOSMGR to be
				    ; replaced via an INT 2F device load without
				    ; having to modify SYSTEM.INI

	mov	[Service_Entry], ecx ; entry point to loader services

    ; First: check all TSRs in system. They can be:
    ;	- GOOD: TSR is Windows Aware (so do nothing with it)
    ;	- BAD BAD BAD: incompatible with pmode windows - halt loading
    ;	- UGLY: win386 can run, but no DOS apps possible
    ;	- must instance: TSR must be instanced
    ;	- none of the above, do nothing special

    ; get lists of Bad, Ugly and Instance TSRs from System.ini
    pusha
    push    es

    mov     di, offset Bad_Keyname
    mov     bx, offset BadTSRs
    call    GetNames
    mov     di, offset Ugly_Keyname
    mov     bx, offset UglyTSRs
    call    GetNames
    mov     di, offset Inst_Keyname
    mov     bx, offset InstanceTSRs
    call    GetNames

    ; call fnGetArenas to locate all TSRs currently in system
    push    offset InstanceTSRs
    push    offset UglyTSRs
    push    offset BadTSRs
    push    offset ArenaList
    call    fnGetArenas
    add     sp,8

    ; check the flags for each returned arena
    mov     di,offset InstList		; initialize ptr to instance data list
    mov     si,offset ArenaList 	; si -> arena list
    cmp     [si.pArenaSegAddr],0	; Q: are there any arenas?
    jz	    arenas_done 		;   N: oh well - no TSRs is system

arenas_loop:
    mov     bx, WORD PTR [si.wArenaFlags]
    test    bh, ARENA_WIN_AWARE 		; Q: is it Win-Aware?
    jnz     arenas_endloop			;   Y: no further action
						;   N: next test...
    test    bh, ARENA_BAD			; Q: Is it B-A-D ?
    jz	    short arenas_test_ugly		;   N: go to next test
    cmp     [IgnoreBADTSRs], True		; Q: Is user ignoring these?
    je	    arenas_endloop			;   Y: go to next TSR

    ; print a nasty message, and fail windows load
    cmp     BYTE PTR [si.szArenaName], 0	; Q: is name available?
    je	    short bad_TSR_print_msg		;   N: print default message
						;   Y: copy name into message
    push    si
    mov     cx, 8				; prepare to copy max 8 bytes...
    lea     si, [si.szArenaName]		; ...source: TSR name...
    mov     di, offset Bad_TSR_msg_2		; ...into message string
    cld
assemble_msg_loop:
    lodsb
    or	    al, al
    jz	    short assemble_msg_done		; copy up to terminating 0
    stosb
    loop    short assemble_msg_loop

assemble_msg_done:
    mov     al, 13				; terminate message with
    stosb					;    carriage return and
    mov     al, 10				;    line feed, and '$' for
    stosb					;    DOS print string function
    mov     al, '$'
    stosb
    pop     si

bad_TSR_print_msg:
    mov     ah, 9				; DOS print string
    mov     dx, offset Bad_TSR_msg
    int     21h

; prompt user for Abort or Ignore - print the message
prompt_message:
    mov     ah, 9
    mov     dx, offset Bad_TSR_msg_3
    int     21h
; get character from standard I/O with echo
    mov     ah, 1
    int     21h
    push    ax					; save while we clean up display
    mov     ah, 2				; character output
    mov     dl, 13				; carriage return
    int     21h
    mov     dl, 10				; linefeed
    int     21h
    pop     ax
    cmp     al, ABORT_UC
    je	    short bad_TSR_Abort
    cmp     al, ABORT_LC
    je	    short bad_TSR_Abort
    cmp     al, IGNORE_UC
    je	    short bad_TSR_Ignore
    cmp     al, IGNORE_LC
    jne     prompt_message

bad_TSR_Ignore:
    mov     [IgnoreBADTSRs], True
    jmp     short arenas_endloop

bad_TSR_Abort:
    pop     es
    popa
    mov     ax, Abort_Win386_Load OR No_Fail_Message
    jmp     DOSMGR_Fatal2

arenas_test_ugly:
    test    bh, ARENA_DANGER		    ;  Q: Is it Ugly?
    jz	    short arenas_test_inst	    ;	 N: go to next test
    ; pass info to loader, tell Shell it can't execute
    push    si
    lea     si, [si.szArenaName]
    mov     ax, 02h		    ; Set_Ugly_TSR_Name, service #2
    call    cs:[Service_Entry]	    ; call service
    pop     si
    jmp     short arenas_endloop    ; don't bother checking for instance - it's
				    ; ugly anyway, so DOSapps can't run.

arenas_test_inst:
    test    bh, ARENA_MUST_INST 	    ; Q: Must we instance it?
    jz	    short arenas_endloop	    ;	N: no more tests...
    test    bl, ARENA_ENV		    ; Q: is this environment block?
    jnz     short arenas_endloop	    ;	Y: don't bother instancing
    mov     ax,WORD PTR [si.pArenaSegAddr]
    push    es
    mov     es, ax
    mov     dx,WORD PTR es:[arena_size]     ; remember: size is in paragraphs

    test    dh,0F0h			    ; Q: Bigger than 64K?
    jz	    short arenas_smaller_64k	    ;	N: ok, use as is
					    ;	Y: more than 1 segment
    mov     cx,0FFFh			    ; a usefull constant...

arenas_bigger_64K:
    mov     [di.i_size],0FFF0h
    mov     [di.i_segment], ax
    mov     [di.i_offset], 0
    add     di,INSTANCEDATASZ		    ; prepare to use next entry
    sub     dx, cx			    ; decrease remaining size
    add     ax, cx			    ; increment segment
    test    dh,0F0h			    ; Q: next seg. bigger 64K?
    jnz     short arenas_bigger_64K	    ;	Y: repeat operation

arenas_smaller_64k:
    mov     [di.i_segment], ax
    mov     [di.i_offset], 0
    shl     dx,4			    ; size was in paragraphs
    mov     [di.i_size],dx
    add     di,INSTANCEDATASZ
    pop     es

arenas_endloop:
    add     si,ARENAINFOSZ		; next entry
    cmp     [si.pArenaSegAddr],0	; Q: any more TSRs?
    jnz     arenas_loop 		;    Y: go repeat tests
					;    N: done arena-testing code...
arenas_done:
    mov     cx,offset InstList
    cmp     di,cx			; Q: has InstList ptr been used?
    je	    short arenas_really_done	;   N: done
    mov     [InstInfoPtr],cx		;   Y: prepare to return ptr to
					;      instance list
arenas_really_done:
    pop     es
    popa

    ;
    ; The Reference DATA of this device is used to determine if we are running
    ;	under ROMDOS, and the location of the DOS SYSI vars in low memory.
    ;
    ;	bits 16-31 is SYSI vars linear address. NOTE ONLY 16 BITS!
    ;		This address must lie in the first 64K someplace.
    ;	Bits 8-15 is ROMDOS nPages, 0 if not ROMDOS
    ;	Bits 0-7  is ROMDOS Start page, 0 if not ROMDOS
    ;
    ;
    ; Get SYSI vars address
    ;
	mov	AX,5200h
	int	21h
	mov	dx,es
	movzx	edx,dx
	shl	edx,4
	movzx	ebx,bx
	add	edx,ebx
	testreg edx,0FFFF0000h		; Fits?
	jnz	DOSMGR_Fatal		; No
	shl	edx,16			; SYSI vars addr to bits 16-31
    ;
    ; Check for ROMDOS using DOS version call
    ;
	push	edx
	mov	ax,3000h		; Get "normal" DOS version info.
	int	21h
	push	bx			; Save the normal BX return
	xor	bx,bx			; Set these regs to 0 in case subfunc
	xor	cx,cx			; 1 does nothing, Also clear carry
	mov	ax,3001h
	int	21h
	pop	dx			; Normal BX return in DX
	jc	not_ROMDOS		; DOS set carry on us, not ROMDOS
	cmp	bx,dx			; Func 1 did something different?
	je	not_ROMDOS		; No, Sub func 1 returned same info as
					;     sub func 0, NOT ROMDOS
	test	bh,00001000B		; ROMDOS?
	jz	not_ROMDOS		; No
    ;
    ; Have ROMDOS, figure out its size and location, the location is
    ;	encoded down at 70:0
    ;
	mov	ax,70h
	mov	es,ax
	xor	bx,bx
	mov	ax,word ptr es:[bx]	; Get ROMDOS Segment address
	mov	es,ax			; Save here for obtaining size
	or	ax, ax
	jz	short not_ROMDOS	; jump if es = 0
	shr	ax, 8			; convert to a page #, also rounds DOWN
					;   to 4K boundary
	xor	bx,bx
	cmp	es:[bx.ROM_RECOGNITION],0AA55H ;Q: Looks like a ROM?
	jne	DOSMGR_FatalP		;  No, GAG
    ;
    ; Compute checksum over ROM.
    ;
	push	ax			; Save start page #
	cld
	movzx	ecx,es:[bx.ROM_LEN]
	xchg	ch,cl			; CH=byte count/512 (CX=byte count/2)
	shl	ecx,1			; ECX=adjusted byte count.
	push	ecx			; Save size in bytes
	xor	dx,dx			; Checksum starts at 0
	movzx	esi,bx
	cld
	push	ax			; Random push (value doesn't matter)
rs_2:
	lods	byte ptr es:[esi]
	pop	bx			; Discard old flags
	add	dl,al			; Checksum += byte
	pushf				; Save checksum flags
	dec	ecx
	jnz	short rs_2
	popf				; Recover checksum flags
    ; DO NOT MESS WITH FLAGS ZF indicates checksum eval
	pop	ecx			; Size in bytes
	pop	dx			; Start page #
	jnz	DOSMGR_FatalP		; Checksum should be 0, bad if not
    ;
    ; Compute size of ROMDOS
    ;
	add	ecx,15
	shr	ecx,4			; # bytes to # paras rounded up
	mov	ax,es
	movzx	eax,ax
	add	eax,ecx 		; Para AFTER ROMDOS
	add	eax,255 		; Round up to next page
					;   (256 paras in a 4K page)
	shr	eax, 8			; convert to a page #,= pg AFTER ROMDOS
	sub	ax,dx			; Size of ROMDOS in pages
	mov	ah,al			; Size in bits 8-15
	mov	al,dl			; Start page # in bits 0-7
	pop	edx
	mov	dx,ax			; EDX is reference DWORD
	push	cs
	pop	es
    ;
    ; Build the list of ROMDOS pages for exclusion from WIN386 MMGR
    ;
	mov	di, offset ROMDOS_pages
	movzx	cx,dh
	movzx	ax,dl			; First ROMDOS page
	cmp	cx,MAX_ROMDOS_PAGES
	ja	short DOSMGR_Fatal
	cld
SetRPLoop:
	stosw
	inc	ax
	loop	SetRPLoop
	mov	bx, offset ROMDOS_pages
	jmp	short ROMDOS_Exit

not_ROMDOS:
	pop	edx
	xor	bx, bx
	xor	dx, dx
ROMDOS_Exit:
    ;
    ; The DOSMGR needs to "protect" the wraith at the end of DOS land for
    ;	high UMB DOS (DOS 5). In the case where the loader sets up a backfill
    ;	over the wraith, we need to protect the physical page the wraith is
    ;	in so that it still exists when we exit.
    ;
	push	edx
	push	bx
	mov	ax,5100h	    ; Get current PSP (win386 PSP)
	int	21h
	mov	es,bx
	mov	ax,word ptr es:[2]
    ;
    ; Is this address exactly one para short of being on a page boundary?
    ;
	mov	bx,ax
	and	bx,00FFh
	cmp	bx,00FFh	    ; Is it exactly one paragraph short?
	jne	short no_HiArena    ; No, not hi arena
    ;
    ; The end of DOS land is one paragraph short of a page boundary. This
    ;	might be due to a guy like DOS 5 who has a wraith arena here for
    ;	linking in the high memory UMBs. Check if the paragraph contains
    ;	an arena signature and an owner of 8 (magic "system owner").
    ;
	mov	es,ax
	cmp	es:[arena_signature],arena_signature_normal
	jne	short no_HiArena
	cmp	es:[arena_owner],8
	jne	short no_HiArena
    ;
    ; Mark this page as PRIVATE to protect it from the MMGR
    ;
	shr	ax,8		    ; SEG to Page #
	mov	bx,sp
	cmp	word ptr ss:[bx],0
	jne	short SetPg
	mov	word ptr ss:[bx],offset ROMDOS_pages
SetPg:
	mov	di,word ptr ss:[bx]
FndHl:
	cmp	word ptr [di],0
	je	short Doset
	lea	di,[di+2]
	jmp	short FndHl

Doset:
	mov	word ptr [di],ax
No_HiArena:
	pop	bx
	pop	edx
;;;;	    xor     si, si
	mov	si,[InstInfoPtr]
	mov	ax, Device_Load_Ok
	ret

DOSMGR_FatalP:
	pop	edx
DOSMGR_Fatal:
	mov	ax, Abort_Win386_Load
DOSMGR_Fatal2:
	xor	bx, bx
	xor	edx, edx
	xor	si, si
	ret

DOSMGR_NoLoad:
	mov	ax, Abort_Device_Load OR No_Fail_Message
	jmp	short DOSMGR_Fatal2

EndProc DOSMGR_init


;; GetNames - call loader service to get names
;; Entry:
;;	di = offset of keyname string
;;	bx = offset of array to store results

BeginProc   GetNames
    pusha
    xor     ax, ax		    ; Get_Profile_String, service #0

Getnames_1:
    mov     si, offset Section
    call    cs:[Service_Entry]	    ; call service
    jc	    short Getnames_done     ; no match - return

    push    es
    push    ds
    pop     es		    ; exchange es <-> ds
    pop     ds

    mov     si, dx
    cld

    push    di
Getnames_2:
    mov     di, bx	    ; now source is ds:si and dest is es:di
    mov     cx, 8	    ; copy max of 8 bytes
Getnames_loop:		    ; copy bytes over to destination string
    lodsb
    cmp     al, ' '		    ; Q: is it a blank?
    jz	    short Getnames_doneloop ;	Y: skip it - get next byte
    cmp     al, ','		    ; Q: is it a separator?
    jz	    short Getnames_doneloop ;	Y: done copying this entry then
    or	    al, al		    ; Q: zero-terminator?
    jz	    short Getnames_doneparse;	Y: done parsing of string
    jcxz    short Getnames_loop     ; Q: already copied max # chars?
				    ;	Y: don't copy, simply read string
    stosb			    ;	N: we can finally copy this char.
    dec     cx			    ; update counter
    jmp     short Getnames_loop

Getnames_doneloop:
    cmp     cx, 8		    ; Q: did we copy anything?
    je	    short Getnames_loop     ;	N: don't advance pointer; next entry
    add     bx, TABLE_ENTRY_LENGTH  ; advance pointer to next entry
    jmp     short Getnames_2	    ; parse next entry on current line

Getnames_doneparse:
    pop     di
    push    es
    push    ds
    pop     es		    ; exchange es <-> ds
    pop     ds
    cmp     cx, 8		    ; Q: did we copy anything?
    je	    short Getnames_skiplast ;	N: don't advance pointer
    add     bx, TABLE_ENTRY_LENGTH  ; advance pointer to next entry
Getnames_skiplast:
    mov     ax,1		    ; Get_Next_Profile_String, service #1
    jmp     Getnames_1		    ; go get next line from ini file

Getnames_done:
    mov     ax, cs		    ; restore segment registers...
    mov     es, ax
    mov     ds, ax
    popa
    ret

EndProc GetNames

VxD_REAL_INIT_ENDS

	END	DOSMGR_Init
