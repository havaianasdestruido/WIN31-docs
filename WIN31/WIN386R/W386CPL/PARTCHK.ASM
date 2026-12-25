;****************************************************************************
;
; PartChk.asm - Code to check for "risky" partitions (swiped from Mohan's
;               code for DOS 5 SmartDrv).
;
;****************************************************************************

;
; NOTE that we are actually LARGE model, this decl doesn't actually
; do much of anything in our case.
;
memC equ 1      ; compact model
?PLM equ 0      ; C calling convention
?WIN equ 0	; No Windows prolog / epilog
.286

include cmacros.inc

IFDEF WINAPP

ExternFP	AllocSelector,PASCAL
ExternFP	FreeSelector,PASCAL
ExternFP	GlobalDOSAlloc,PASCAL
ExternFP	GlobalDOSFree,PASCAL
ExternFP	SetSelectorBase,PASCAL

ENDIF

;****************************************************************************

sBegin DATA

IFDEF WINAPP

DPMICStruc	label DWORD
DPMICedi	dd	0
DPMICesi	dd	0
DPMICebp	dd	0
		dd	0
DPMICebx	dd	0
DPMICedx	dd	0
DPMICecx	dd	0
DPMICeax	dd	0
DPMICflags	dw	0
DPMICes 	dw	0
DPMICds 	dw	0
DPMICfs 	dw	0
DPMICgs 	dw	0
DPMICip 	dw	0
DPMICcs 	dw	0
DPMICsp 	dw	0
DPMICss 	dw	0

ENDIF

StartUpFrame    dw      ?

;
; Partition system indicators for disk partitions that we may not work with:
;

RiskyPartitions label   byte

                db      50h, 51h        ; Ontrack's Disk Manager
                db      56h             ; Golden Bow's Vfeature
                db      61h, 63h, 64h, 66h, 71h, 73h, 74h, 76h

SSTORParts      label   byte            ; Storage Dimensions' SpeedStor
                db      0E1h, 0E3h, 0E4h, 0E6h, 0F1h, 0F3h, 0F4h, 0F6h
NUMSSPARTIDS    equ     $-SSTORParts

                db      21h, 23h, 24h, 26h, 31h, 33h, 34h, 36h
                db      0A1h, 0A3h, 0A4h, 0A6h, 0B1h, 0B3h, 0B4h, 0B6h
                        ; HP Volume Expansion (SpeedStor derivative)

                db      45h             ; Priam

NUM_RISKYPARTITIONS     equ     $-RiskyPartitions

                db      05              ; extended DOS partition

EXTNUM_RISKYPARTS       equ     $-RiskyPartitions


VfeatureStr     db      "Vfeature"      ; string used to identify Vfeature
LEN_VFEATURESTR equ     $-VfeatureStr

IFNDEF WINAPP
TRACK_BUFFER    LABEL   BYTE            ; used to read in MBR, etc.
                DB      512 DUP (?)
ENDIF

;
; * DOS stores only up to 4 partition entries in one Master Boot Record
;   (MBR).
; * SpeedStor stores up to 8 partition entries in one MBR.  And there is no
;   way to identify a SpeedStor MBR directly.  SpeedStor uses DOS extended
;   partition ID (05) to chain MBRs.
; * Ontrack stores up to 16 partition entries in the MBR.  Also it stores
;   0aa55h in the word before its partition table to identify Ontrack
;   partition tables.
;
;
;       +----------------------+
;       |                      |
;       |                      |
;       |                      |
;       |                      |
;       |  Boot Code           |
;       |                      |
;       |              +-------|
;       |              | 55AA  |----> Ontrack Signature
;       +----------------------+                        -------+
;       |                      |                               |
;       |                      |                               |
;       |                      |                               |
;       |                      |                               |
;       |                      |                               |
;       |                      |                               |
;       |                      |                               |
;       | Extended partition   |                               |
;       |       entries        |                               |
;       |                      |                               |
;       |                      |                               |
;       |                      |                               |
;       |                      |                               |
;       |                      |                               |
;       |                      |                               |
;       |                      |                               |
;       +----------------------+             ----+             +---> Ontrack
;       |                      |                 |             |   Partition
;       |                      |                 |             |     Table
;       |                      |                 |             |
;       | Extended partition   |                 |             |
;       |       entries        |                 |             |
;       |                      |                 |             |
;       |                      |                 |             |
;       |                      |                 |             |
;       +----------------------+  --+            +---> SSTOR   |
;       |                      |    |            |  Partition  |
;       |                      |    |            |    Table    |
;       |                      |    |            |             |
;       |                      |    +---> DOS    |             |
;       | Normal Partition     |    |   Partition|             |
;       |      entries         |    |      Table |             |
;       |               +------|    |            |             |
;       |               | 55AA |    |            |             |
;       +----------------------+  --+          --+      -------+
;                          |
;                          |
;                          |
;                          V
;                       Master boot record signature
;

_PartitionEntry struc

 PartBoot       db      ?       ; Boot indicator
 PartBeginHead  db      ?       ; Beginning Head
 PartBeginSect  db      ?       ; Beginning Sector
 PartBeginCyl   db      ?       ; Beginning Cylinder
                                ; Above two bytes are in
                                ; INT 13h format bits 8 & 9
                                ; of Cylinder in high 2 bits
                                ; of PartBeginSect
 PartSystemID   db      ?       ; Partition ID
 PartEndHead    db      ?       ; Ending Head
 PartEndSect    db      ?       ; Ending Sector
 PartEndCyl     db      ?       ; Ending Cylinder
                                ; See Comment for PartStartCyl
 PartRelStart   dd      ?       ; Starting Sector (Relative to
                                ; beginning of Disk
 PartNumSects   dd      ?       ; Number of sectors in
                                ; Partition

_PartitionEntry ends

PARTENTRY_SIZE  equ     (SIZE _PartitionEntry)

MBR_SIGNATURE   equ     0aa55h
MBR_SIGLENGTH   equ     2

ONTRACK_SIG     equ     055aah
ONTRACK_SIGLEN  equ     2
ONTRACK_NUMPARTS equ    16
ONTRACK_PARTSIZE equ    (ONTRACK_NUMPARTS * PARTENTRY_SIZE)
SSTOR_NUMPARTS  equ     8
DOS_NUMPARTS    equ     4

MAXMBRCODESIZE  equ     (512 - ONTRACK_PARTSIZE - MBR_SIGLENGTH - ONTRACK_SIGLEN)

__MBR           struc

 MBR_Code       db      MAXMBRCODESIZE dup (?)
 MBR_OnTrkSig   dw      ?
 MBR_OnTrkPart  db      ((ONTRACK_NUMPARTS - SSTOR_NUMPARTS) * (PARTENTRY_SIZE)) dup (?)
 MBR_SStorPart  db      ((SSTOR_NUMPARTS - DOS_NUMPARTS) * (PARTENTRY_SIZE)) dup (?)
 MBR_DOSPart    db      (DOS_NUMPARTS * PARTENTRY_SIZE) dup (?)
 MBR_Sign       dw      ?

__MBR		ends

externB DrvNumINT13Array

sEnd DATA

;****************************************************************************

IFDEF WINAPP

createSeg _SCODE,SCODE,BYTE,PUBLIC,CODE

sBegin	SCODE

assumes CS, SCODE

ELSE

sBegin	CODE

assumes CS, CODE

ENDIF

;----------------------------------------------------------------------------
;
; int AnyRiskyPartitions(void);
;
; Grovels the system's hard disks looking for partitioning schemes that are
; incompatible with Swapfile.  This will only run in real mode.
;
; Arguments:    void
;
; Returns:      int - 1 if an incompatible partitioning schmeme is detected,
;                     0 if not.
;
; Globals:      none
;
;----------------------------------------------------------------------------

cProc AnyRiskyPartitions, <PUBLIC>, <DS,SI,ES,DI>

LocalW	GlobalDosSEL
LocalW	GlobalDosSEG
LocalW	PartySEL

cBegin
assumes DS, DATA
assumes ES, NOTHING
assumes SS, NOTHING

        ; Save the stack pointer so we can be careless about sticking extra
        ; stuff on the stack.  This is a grim concession so we can leave the
        ; DOS 5 SmartDrive code largely unaltered...
        mov     StartUpFrame, sp

	xor	ax,ax
	mov	GlobalDosSEL,ax
	mov	GlobalDosSEG,ax
	mov	PartySEL,ax
IFDEF WINAPP
	cCall	AllocSelector,<ds>
	or	ax,ax
	jz	RiskyPartitionJ 	; Since we couldn't check, assume worst case
	mov	PartySEL,ax
	mov	ax,512+32
	xor	dx,dx
	regptr	Sz13,dx,ax
	cCall	GlobalDOSAlloc,<Sz13>
	mov	cx,ax
	or	cx,dx
	jnz	GotBuff
RiskyPartitionJ:
	jmp	RiskyPartition		; Since we couldn't check, assume worst case

GotBuff:
	mov	GlobalDOSSEL,ax
	mov	GlobalDOSSEG,dx
ENDIF
;
; 3.5  Check for dangerous disk partitions.
;
        push    ds
        pop     es
assumes ES, DATA

;       Determine number of drives through BIOS GetParams call.
;
;       This may not work correctly with some systems (some Compaq's?)
;       that return only the number of drives attached to the corresponding
;       controller.  MS-DOS has decided to support the IBM approach,
;       which returns the total number of hard drives for any GetParams call.
IFDEF WINAPP
	mov	[DPMICss],0
	mov	[DPMICsp],0
	mov	byte ptr [DPMICedx],80h ; DL = physical drive number
	mov	byte ptr [DPMICeax.1],8 ; AH = 'Get Drive Parameters'
	xor	cx,cx
	mov	di,dataoffset DPMICStruc
	mov	bx,0013h
	mov	ax,0300h
	int	31h
	jnc	I13OK1
	jmp	RiskyPartition		; Since we couldn't check, assume worst case

I13OK1:
	test	[DPMICflags],0001H	; Carry set?
	jz	Wkd1
	jmp	PartitionCheckDone	; Yes, no hard drives - give up

Wkd1:
	mov	dx,word ptr [DPMICedx]	; DL = # of hard disks
ELSE
	mov	dl, 80h 		; DL = physical drive number
	mov	ah, 8			; AH = 'Get Drive Parameters'
	int	13h			; call BIOS
	jnc	@F
	jmp	PartitionCheckDone	; no hard drives? - give up
@@:
ENDIF

;       DL = number of drives

        xor     dh, dh                  ; DX = number of drives
        mov     cx, dx                  ; CX = number of drives

        mov     dl, 80h                 ; DL = physical drive number

GetPartitionTable:
    ;
    ;	First check and make sure that this drive is in DrvNumINT13Array
    ;	This protects us from bogus BIOS's that don't work, like RussellJ's
    ;	NorthGate!
    ;
	push	bx
	xor	bx, bx
@@:
	cmp	DrvNumINT13Array[bx], dl
	jz	@F
	inc	bx
	cmp	bx, 26
	jb	@B

	;
	;   couldn't find drive... skip this drive!
	;
	inc	dl
	pop	bx
	loop	GetPartitionTable
	jmp	PartitionCheckDone

@@:	pop	bx

    ; Here's one of the evil, stack-corrupting "PUSH CX" instructions
    ; that doesn't have a corresponding "POP CX" along some code paths.
        push    cx                      ; save number of drives remaining

IFDEF WINAPP
	mov	[DPMICss],0
	mov	[DPMICsp],0
	xor	dh,dh
	mov	word ptr [DPMICedx],dx	  ; DH = head = 0 DL = drive
	mov	word ptr [DPMICeax],0201h ; AX = function/#secs = READ/1
	mov	word ptr [DPMICecx],1	  ; CX = cylinder/sector = 0/1
	mov	word ptr [DPMICebx],0
	mov	ax,GlobalDOSSEG
	mov	[DPMICes],ax		  ; ES:BX = ptr to buffer
	or	[DPMICflags],0001H	  ; STC
	xor	cx,cx
	mov	di,dataoffset DPMICStruc
	mov	bx,0013h
	mov	ax,0300h
	int	31h
	jnc	I13OK2
	jmp	RiskyPartition		; Since we couldn't check, assume worst case

I13OK2:
	test	[DPMICflags],0001H	; Carry set?
	jnz	PartitionCheckDone	; BIOS is jerking us around - give up
ELSE
        mov     bx, offset Track_Buffer ; ES:BX = ptr to buffer
        mov     dh, 0                   ; DH = head = 0
        mov     cx, 1                   ; CX = cylinder/sector = 0/1
        mov     ax, 0201h               ; AX = function/#secs = READ/1
        stc
        int     13h                     ; call BIOS disk services

        jc      PartitionCheckDone      ; BIOS is jerking us around - give up
ENDIF

        mov     bx, MBR_DOSPart         ; BX = offset of partition table
        mov     cx, DOS_NUMPARTS        ; CX = # partition entries in table

NextPartitionEntry:
        push    cx                      ; save partition entry count
IFDEF WINAPP
	push	es
	mov	es, GlobalDOSSEL
	mov	al, es:[bx].PartSystemID; AL = partition system indicator
	pop	es
ELSE
        mov     al, Track_Buffer[bx].PartSystemID
                                        ; AL = partition system indicator
ENDIF
        mov     di, offset RiskyPartitions
                                        ; ES:DI = ptr to list of risky
                                        ;  partition system indicators
        mov     cx, NUM_RISKYPARTITIONS ; CX = length of list
        cld
        repne   scasb                   ; scan list for match
        pop     cx                      ; CX = partition entry count again
;       je      RiskyPartition          ; found a risky partition

        jne     @f
        jmp     RiskyPartition
@@:
        add     bx, PARTENTRY_SIZE      ; BX = offset of next partition entry
        loop    NextPartitionEntry

;
;       Look for Extended MBR partition entries SPEEDSTOR has 4 more
;       entries but no signature in the MBR. Ontrack has 12 more entries
;       but will have signature AA55 at offset FC.
;
;       Speedstor uses system indicator 05 (DOS extended partition ID) also.
;       So if we find a 05 partition system indicator in partition entries
;       5 thru 8 we assume that it is a Speeed Stor MBR.
;

        mov     bx, MBR_OnTrkPart       ; Setup regs for Ontrack disk scan
        mov     cx, (ONTRACK_NUMPARTS-DOS_NUMPARTS)
        mov     si, NUM_RISKYPARTITIONS
IFDEF WINAPP
	push	es
	mov	es,GlobalDOSSEL
	cmp	word ptr es:[MBR_OnTrkSig], ONTRACK_SIG
	pop	es
ELSE
        cmp     word ptr Track_Buffer[MBR_OnTrkSig], ONTRACK_SIG
ENDIF
                                        ; Is it an OnTrack Master boot record ?
        je      NextExtPartEntry        ; yes

        mov     bx, MBR_SStorPart       ; setup regs for SSTOR disk type
        mov     cx, (SSTOR_NUMPARTS-DOS_NUMPARTS)
        mov     si, EXTNUM_RISKYPARTS   ; This includes DOS extended partition
                                        ; system indicator 5 also, since
                                        ; SppedStor uses this ID also.

NextExtPartEntry:
IFDEF WINAPP
	push	es
	mov	es,GlobalDOSSEL
	mov	al, es:[bx].PartBoot
	pop	es
ELSE
        mov     al, Track_Buffer[bx].PartBoot
ENDIF
        and     al, 7fh
        or      al, al                  ; partition boot indicator should
                                        ;  be either 0 or 80h
                                        ;  else we assume that it is an
                                        ;  invalid partition entry
        jnz     next_entry

        mov     di, offset RiskyPartitions
IFDEF WINAPP
	push	es
	mov	es,GlobalDOSSEL
	mov	al, es:[bx].PartSystemID; AL = partition system indicator
	pop	es
ELSE
        mov     al, Track_Buffer[bx].PartSystemID
                                        ; AL = partition system indicator
                                        ; ES:DI = ptr to list of risky
                                        ;  partition system indicators
ENDIF

        push    cx                      ; save partition entry count
        mov     cx, si                  ; CX = length of list

        cld
        repne   scasb                   ; scan list for match
        pop     cx                      ; CX = partition entry count again
        jne     next_entry
        jmp     RiskyPartition          ; found a risky partition
next_entry:
        add     bx,PARTENTRY_SIZE       ; BX = offset of next partition entry
        loop    NextExtPartEntry

NoExtPartCheck:
        inc     dl                      ; DL = next drive number
        pop     cx                      ; CX = number of drives remaining
	dec	cx
	jz	PartitionCheckDone
	jmp	GetPartitionTable

PartitionCheckDone:
;
;       Chain thru the Extended partitions (id == 05) and make sure that
;       there are no Speedstor partitions within them.
;
IFDEF WINAPP
	mov	[DPMICss],0
	mov	[DPMICsp],0
	mov	byte ptr [DPMICedx],80h   ; DL = physical drive number
	mov	byte ptr [DPMICeax.1],8   ; AH = 'Get Drive Parameters'
	xor	cx,cx
	mov	di,dataoffset DPMICStruc
	mov	bx,0013h
	mov	ax,0300h
	int	31h
	jnc	I13OK3
	jmp	RiskyPartition		; Since we couldn't check, assume worst case

I13OK3:
	mov	dx,word ptr [DPMICedx]	; DL = # of hard disks
	test	[DPMICflags],0001H	; Carry set?
	jz	RdItOk
ELSE
        mov     dl, 80h                 ; DL = physical drive number
        mov     ah, 8                   ; AH = 'Get Drive Parameters'
        int     13h                     ; call BIOS
	jnc	RdItOk
ENDIF
ExtPartitionCheckDoneJ:
	jmp	ExtPartitionCheckDone	; no hard drives? - give up

RdItOk:

;       DL = number of drives

        xor     dh, dh                  ; DX = number of drives
        mov     cx, dx                  ; CX = number of drives

        mov     dl, 80h                 ; DL = physical drive number

ExtGetPartitionTable:
    ;
    ;	First check and make sure that this drive is in DrvNumINT13Array
    ;	This protects us from bogus BIOS's that don't work, like RussellJ's
    ;	NorthGate!
    ;
	push	bx
	xor	bx, bx
@@:
	cmp	DrvNumINT13Array[bx], dl
	jz	@F
	inc	bx
	cmp	bx, 26
	jb	@B

	;
	;   couldn't find drive... skip this drive!
	;
	inc	dl
	pop	bx
	loop	ExtGetPartitionTable
	jmp	ExtPartitionCheckDone

@@:	pop	bx

        ; Here's another evil, stack-corrupting "PUSH CX" instruction that
        ; doesn't have a corresponding "POP CX" along some code paths.
        push    cx                      ; save number of drives remaining

IFDEF WINAPP
	mov	[DPMICss],0
	mov	[DPMICsp],0
	xor	dh, dh			  ; DH = head = 0, DL = drive
	mov	word ptr [DPMICedx],dx
	mov	word ptr [DPMICeax],0201h ; AX = function/#secs = READ/1
	mov	word ptr [DPMICecx],1	  ; CX = cylinder/sector = 0/1
	mov	word ptr [DPMICebx],0
	mov	ax,GlobalDOSSEG
	mov	[DPMICes],ax		  ; ES:BX = ptr to buffer
	or	[DPMICflags],0001H	  ; STC
	xor	cx,cx
	mov	di,dataoffset DPMICStruc
	mov	bx,0013h
	mov	ax,0300h
	int	31h
	jnc	I13OK4
RiskyPartitionJ3:
	jmp	RiskyPartition		; Since we couldn't check, assume worst case

I13OK4:
	test	[DPMICflags],0001H	; Carry set?
	jnz	ExtPartitionCheckDoneJ	; BIOS is fucking with us - give up
ELSE
        mov     bx, offset Track_Buffer ; ES:BX = ptr to buffer
        mov     dh, 0                   ; DH = head = 0
        mov     cx, 1                   ; CX = cylinder/sector = 0/1
        mov     ax, 0201h               ; AX = function/#secs = READ/1
        push    dx                      ; save drive number
        stc
        int     13h                     ; call BIOS disk services
        pop     dx                      ; DL = drive number
        jc      ExtPartitionCheckDone   ; BIOS is fucking with us - give up
ENDIF

NextExtMBR:
        mov     bx, MBR_DOSPart         ; BX = offset of partition table
        mov     cx, DOS_NUMPARTS        ; CX = # partition entries in table
NextExtPart:
        push    cx                      ; save partition entry count
IFDEF WINAPP
	push	es
	mov	es,GlobalDOSSEL
	mov	al, es:[bx].PartSystemID; AL = partition system indicator
	pop	es
ELSE
        mov     al, Track_Buffer[bx].PartSystemID
					; AL = partition system indicator
ENDIF

        mov     di, offset SSTORParts   ; point to Speedstor partn IDs
                                        ; ES:DI = ptr to list of risky
                                        ;  partition system indicators
        mov     cx, NUMSSPARTIDS        ; CX = number of SpeedStor partn IDs
        cld
        repne   scasb                   ; scan list for match
        pop     cx                      ; CX = partition entry count again
IFDEF WINAPP
	je	RiskyPartitionJ3	; found a risky partition
ELSE
	je	RiskyPartition		; found a risky partition
ENDIF
        add     bx, PARTENTRY_SIZE      ; BX = offset of next partition entry
        loop    NextExtPart

;
;       scan and find the extended partition entry (if there is one)
;
        mov     bx, MBR_DOSPart
        mov     cx, DOS_NUMPARTS
Next05:
IFDEF WINAPP
	push	es
	mov	es,GlobalDOSSEL
	cmp	byte ptr es:[bx] + 4, 05	; Extended partition?
	pop	es
ELSE
        cmp     Track_Buffer[bx] + 4, 05        ; Extended partition?
ENDIF
        je      ReadExtendedMBR
        add     bx, PARTENTRY_SIZE
        loop    Next05

;
;       No more extended partition, try the next drive.
;
        jmp     short NextExtMBRDrv

;
;       Found one extended partition entry.
;       Track_Buffer[bx] == pointer to the extended partition entry.
;
ReadExtendedMBR:
IFDEF WINAPP
	push	es
	mov	es,GlobalDOSSEL
	mov	cx, word ptr es:[bx].PartBeginSect
	mov	dh, es:[bx].PartBeginHead
	pop	es
	mov	[DPMICss],0
	mov	[DPMICsp],0
	mov	word ptr [DPMICedx],dx	  ; DH = head number, DL = drive
	mov	word ptr [DPMICecx],cx	  ; CX = cylinder/sector number
	mov	word ptr [DPMICeax],0201h ; AX = function/#secs = READ/1
	mov	word ptr [DPMICebx],0
	mov	ax,GlobalDOSSEG
	mov	[DPMICes],ax		  ; ES:BX = ptr to buffer
	or	[DPMICflags],0001H	  ; STC
	xor	cx,cx
	mov	di,dataoffset DPMICStruc
	mov	bx,0013h
	mov	ax,0300h
	int	31h
	jnc	I13OK5
	jmp	RiskyPartition		; Since we couldn't check, assume worst case

I13OK5:
	test	[DPMICflags],0001H	; Carry set?
	jnz	NextExtMBRDrv		; give up on this drive in case of err
	push	es
	mov	es,GlobalDOSSEL
	cmp	word ptr es:[MBR_Sign], MBR_SIGNATURE
                                        ; valid boot ?
	pop	es
	jne	NextExtMBRDrv
	jmp	NextExtMBR		; start scanning for Speedstor
                                        ; partitions in the newly read in MBR
ELSE
        mov     ax, 201h                ; read one sector
        mov     cx, word ptr Track_Buffer[bx].PartBeginSect
					; CX = cylinder/sector number
        mov     dh, Track_Buffer[bx].PartBeginHead
                                        ; DH = head number
        mov     bx, offset Track_Buffer ; into Track_Buffer
        stc
        int     13h
        jc      NextExtMBRDrv           ; give up on this drive in case of err
        cmp     word ptr Track_Buffer[MBR_Sign], MBR_SIGNATURE
                                        ; valid boot ?
        je      NextExtMBR              ; start scanning for Speedstor
                                        ; partitions in the newly read in MBR
ENDIF

NextExtMBRDrv:
        inc     dl
        pop     cx
IFDEF WINAPP
	dec	cx
	jz	ExtPartitionCheckDone
	jmp	ExtGetPartitionTable
ELSE
        loop    ExtGetPartitionTable
        jmp     short ExtPartitionCheckDone
ENDIF

RiskyPartition:
;       We found a partition that is on our list of at-risk systems.

        mov     ax, 1                   ; Found a risky partition.
        jmp     Exit

ExtPartitionCheckDone:
assumes ES, NOTHING

IFDEF WINAPP
;       All the partition system indicators looked ok.
;       Vfeature Deluxe (Golden Bow Systems) could still be out there.
;       Scan the device chain for their device driver.
;       Look at offset 0Bh from each device header for the string "Vfeature".

	mov	ax,PartySEL
	or	ax,ax
	jz	RiskyPartition		; Since we couldn't check, assume worst case
	mov	[DPMICss],0
	mov	[DPMICsp],0
	mov	word ptr [DPMICeax],5200h ; AH = 'Get Sysinit Variables'
	xor	cx,cx
	push	ds
	pop	es
	mov	di,dataoffset DPMICStruc
	mov	bx,0021h
	mov	ax,0300h
	int	31h
	jc	RiskyPartition		; Since we couldn't check, assume worst case
	mov	ax,[DPMICes]
	xor	dx,dx
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	add	ax,word ptr [DPMICebx]
	adc	dx,0
	add	ax, 22h 		; DX:AX = Lin addr of NUL device header
	adc	dx,0
	regptr	NewBase,dx,ax
	cCall	SetSelectorBase,<PartySEL,NewBase>
	mov	es,PartySel
ELSE
	mov	ax,5200h		; AH = 'Get Sysinit Variables'
	int	21h
	add	bx, 22h 		; ES:BX = ptr to NUL device header
ENDIF
NextVfeatureCheck:
IFDEF WINAPP
	xor	bx, bx
ENDIF
        mov     di, bx                  ; ES:DI = ptr to device header
        add     di, 0Bh                 ; ES:DI = ptr to possible "Vfeature"
        mov     si, offset VfeatureStr  ; DS:SI = ptr to "Vfeature" constant
        mov     cx, LEN_VFEATURESTR     ; CX = string length
        cld
        repe    cmpsb                   ; compare the strings
	je	RiskyPartitionJ2	; they're the same - go abort
	cmp	word ptr es:[bx], 0FFFFh
	je	VfeatureCheckDone
IFDEF WINAPP
	mov	ax,word ptr es:[bx+2]
	xor	dx,dx
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	shl	ax,1
	rcl	dx,1
	add	ax,word ptr es:[bx]
	adc	dx,0
	regptr	NewBase,dx,ax
	cCall	SetSelectorBase,<PartySEL,NewBase>
	mov	es,PartySEL		; ES:0 = ptr to next device header
ELSE
	les	bx,dword ptr es:[bx]
ENDIF
	jmp	short NextVfeatureCheck ; not last device - check the next one

RiskyPartitionJ2:
	jmp	RiskyPartition

VfeatureCheckDone:
        mov     ax, 0                   ; All partitions ok.

NoRisk:
Exit:
        ; Restore the stack pointer so we get rid of any rubbish we've left
        ; on the stack.  (There are a couple of "PUSH CX" instructions that
        ; don't have a corresponding "POP CX" along some code paths.  Ick.)
        mov     sp, StartUpFrame
IFDEF WINAPP
	push	ax
	xor	ax,ax
	mov	es,ax
	xor	ax,ax
	mov	GlobalDosSEG,ax
	xchg	ax,GlobalDosSEL
	or	ax,ax
	jz	SkipFre1
	cCall	GlobalDOSFree,<ax>
SkipFre1:
	xor	ax,ax
	xchg	ax,PartySEL
	or	ax,ax
	jz	SkipFre2
	cCall	FreeSelector,<ax>
SkipFre2:
	pop	ax
ENDIF
cEnd

IFDEF WINAPP

sEnd SCODE

ELSE

sEnd CODE

ENDIF

;****************************************************************************

End
