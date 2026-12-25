;
;	nocrt.asm
;
;	linking with this object file will resolved all the WINSTART externals
;	without bringing in any of the C runtime code, chopping down the size
;	of _TEXT and DGROUP.
;
;	Needless to say, you cannot use any C runtime functions if you do so.
;
;	Created 2-1-89, craigc
;

?PLM = 1
?WIN = 1
memM = 1

.xlist
include cmacros.inc
.list

externFP AllocSelector
externFP FreeSelector
externFP SetSelectorBase
externFP SetSelectorLimit
ExternFP GlobalDOSAlloc
ExternFP GlobalDOSFree

sBegin	data

    PUBLIC _StackerPointer

if 0
public __psp
__psp	dw	?	; winstart assigns this variable to the PSP segment
endif

public DPMICStruc, DPMICeax, DPMICebx, DPMICedx, DPMICecx, DPMICds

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

SYSDEV	       STRUC
SDEVNEXT       DD    ?		    ;POINTER TO NEXT DEVICE HEADER
SDEVATT        DW    ?		    ;ATTRIBUTES OF THE DEVICE
SDEVSTRAT      DW    ?		    ;STRATEGY ENTRY POINT
SDEVINT        DW    ?		    ;INTERRUPT ENTRY POINT
SDEVNAME       DB    '        '	    ;NAME OF DEVICE (ONLY FIRST BYTE USED FOR BLOCK)
SYSDEV	       ENDS

_StackerPointer 	dd	0

sEnd

sBegin  code

assumes CS,CODE

public __setargv
;;public __setenvp
;;public __nmalloc
;;public __cinit

dummy	proc	near
__setargv:		; called to set __argv and __argc
;;__setenvp:		; sets up environment (in DGROUP!)
;;__nmalloc:		; called by myalloc (support for setargv and setenvp)
;;__cinit:
	xor	ax,ax
	ret
dummy	endp

if 0
;
;	_exit -
;
;	called by WINSTART after WinMain returns to exit the task
;	will assemble with a "possible invalid use of nogen" since there's
;	no point in the last half of the stack frame code...
;

public _exit
cProc	_exit, <NEAR,PUBLIC>
	parmW status
cBegin
	mov	ax,status
	mov	ah,4Ch
	int	21h
cEnd	<nogen>

endif

;**	IsSquished	- determine if this is a squished or stacked drive
;
;   ENTRY:
;	drvnum == 0 based drive number
;
;   EXIT:
;	AX nonzero IFF squished drive
;
;   USES:
;	Standard C
;
;   NOTE:
;	Stolen from Swampfile which stole it from Bimbo.
;

assumes cs,code
assumes ds,data

cProc	IsSquished, <FAR, PUBLIC>, <si, di>

    parmW   drvnum

cBegin

    cCall   AllocSelector, <ds>
    or	    ax, ax
    jnz     @F
    jmp     IsSq_exit

@@: mov     si, ax

    xor     dx, dx
    dec     dx
    xor     cx, cx
    RegPtr  MyDWord, cx, dx
    cCall   SetSelectorLimit, <si, MyDWord>

    mov     word ptr DPMICeax, 3200h		; Get DPB
    mov     dx, drvnum
    inc     dx					; 1 based drive number
    mov     word ptr DPMICedx, dx
    xor     ax, ax
    mov     DPMICss, ax
    mov     DPMICsp, ax
    mov     bx, 21h
    mov     ax, 0300h
    lea     di, DPMICstruc
    push    ds
    pop     es
    int     31h
    mov     ax, 0
    jc      IsSq_exit2J                             ; int 31 failed
    cmp     byte ptr DPMICeax, 0
    jz      @F

IsSq_exit2J:
    jmp     IsSq_exit2				; dos call returned non0
@@:

    mov     dx, DPMICds
    sub     cx, cx
rept 4
    shl     dx, 1
    rcl     cx, 1
endm
    cCall   SetSelectorBase, <si, MyDWord>
    mov     es, si
    mov     bx, word ptr DPMICebx

    mov     dx, word ptr es:[bx+21]
    sub     cx, cx
rept 4
    shl     dx, 1
    rcl     cx, 1
endm
    push    word ptr es:[bx+19]
    cCall   SetSelectorBase, <si, MyDWord>
    mov     es, si
    pop     bx

    xor     ax, ax

    cmp     word ptr es:[bx].sdevname[1], 'QS'
    jnz     IsSq_stac
    cmp     word ptr es:[bx].sdevname[3], 'IU'
    jnz     IsSq_stac
    cmp     word ptr es:[bx].sdevname[5], 'HS'
    jnz     IsSq_stac
    cmp     byte ptr es:[bx].sdevname[7], '+'
    jnz     IsSq_stac

    inc     ax
    jmp     IsSq_exit2

IsSq_Stac:
    cmp     word ptr es:[bx].sdevname[1], 'TS'
    jnz     IsSq_exit2
    cmp     word ptr es:[bx].sdevname[3], 'CA'
    jnz     IsSq_exit2
    cmp     word ptr es:[bx].sdevname[5], 'C-'
    jnz     IsSq_exit2
    cmp     byte ptr es:[bx].sdevname[7], 'D'
    jnz     IsSq_exit2

    inc     ax

IsSq_exit2:
    push    ax
    cCall   FreeSelector, <si>
    pop     ax

IsSq_exit:

cEnd

;**	IsStackerLoaded	- determine if stacker is loaded
;
;   ENTRY:
;
;   EXIT: AX = Stacker version * 100 or 0 if not installed
;
;   USES: Standard C
;
;   NOTE: This code comes from Stac Tech Support, and its really gruesome
;
cProc	IsStackerLoaded, <FAR, PUBLIC>, <si, di>

    parmW   paucSwappedDrives
    localD  lp25buf

cBegin
    assumes DS, DATA
    assumes ES, NOTHING
    assumes SS, DATA
    mov     ax, 1024
    cwd
    cCall   GlobalDOSAlloc, <dx, ax>
    or      ax, ax
    jnz     sl_cont
    jmp     sl_exit2
sl_cont:
    mov     word ptr lp25buf[0], 0
    mov     word ptr lp25buf[2], ax
    les     bx, lp25buf
    mov     DPMICes, dx 			; es=ds=real mode buffer
    mov     DPMICds, dx
    mov     DPMICss, bx 			; SS:SP = 0
    mov     DPMICsp, bx
    mov     word ptr DPMICeax, 0CDCDh       ; inv drive number
    mov     word ptr DPMICecx, 1            ; one sector
    mov     word ptr DPMICedx, 0            ; first sector
    mov     word ptr DPMICebx, 0            ; buffer offset 0
    mov     word ptr DPMICebp, 0            ; fix supposed dos3 bug
    mov     es:[bx], bx                     ; set return value
    push    ds
    pop     es
    lea     di, DPMICstruc                  ; set up for real interrupt
    mov     ax, 0300h
    mov     bx, 0025h
    xor     cx, cx
    int     31h                             ; party on!
    jnc     sl_cont2
    jmp     sl_exit

sl_cont2:
    les     bx, lp25buf                     ; ES:BX = buffer

    xor     ax, ax		                ; 0 == no hacker

    cmp     word ptr es:[bx], 0CDCDh	; did stacker hack?
    jz      sl_cont3
    jmp     sl_exit

sl_cont3:
    cmp     word ptr es:[bx+2], 1
    jz      sl_cont4
    jmp     sl_exit

sl_cont4:
    push    es
    push    bx

    xor     ax, ax
    cCall   AllocSelector, <ss>             ; get a selector
    or      ax, ax
    jnz     sl_cont5

    pop     bx
    pop     es
    jmp     sl_exit

sl_cont5:
    mov     si, ax

    xor     dx, dx
    dec     dx
    xor     cx, cx
    RegPtr  MyDWord, cx, dx
    cCall   SetSelectorLimit, <si, MyDWord>

    pop     bx
    pop     es

    mov     dx, word ptr es:[bx+6]          ; pick up seg:offset
    xor     cx, cx
    mov     di, es:[bx+4]
rept 4
    shl     dx, 1
    rcl     cx, 1
endm
    cCall   SetSelectorBase, <si, MyDWord>  ; set it
    mov     es, si                          ; load sel, ES:DI => Stacker

    mov     word ptr _StackerPointer[0], di
    mov     word ptr _StackerPointer[2], es

    xor     ax, ax		                ; Prepare for failure.
    cmp     word ptr es:[di], 0A55Ah
    jnz     sl_exit_free

    mov     ax, es:[di+2]		        ; version number of stacker

    cmp     ax, 200d
    jb      sl_exit_free                    ; If version less then 2.00 we
                                            ;  dont care about swapped drives.
    ;
    ; Sanity Check, make sure 'SWAP' is at es:di+52h
    ;
    cmp     word ptr es:[di+52h],'WS'
    jnz     sl_exit_free                    ; AX contains version.

    cmp     word ptr es:[di+54h],'PA'
    jnz     sl_exit_free                    ; AX contains version.
    ;
    ; Copy swapped drive array.
    push    ds                      ; Save DS


    ;
    ; Source is _StackerPointer + 56h.
    ;
    push    es
    pop     ds
    mov     ax, di
    add     ax, 56h
    mov     si, ax

    push    es
    push    di

    ;
    ; Destination is ss:paucSwappedDrives
    ;
    assumes DS, NOTHING

    mov     di, paucSwappedDrives   ; SwappedDrives array is stack relative.
    push    ss
    pop     es

    mov     cx, 26d                 ; Copy 26 bytes.
    cld
    rep     movsb                   ; Copy array.

    pop     di                      ; Restore _StackerPointer.
    pop     es
    pop     ds                      ; Restore DS

    assumes DS, DATA
    mov     ax, es:[di+2]		; Get version number of stacker, again.

sl_exit_free:
    push    ax
    mov     ax, word ptr _StackerPointer[2] ; StackerPointer selector
    cCall   FreeSelector, <ax>      ; Free StackerPointer selector
    pop     ax

sl_exit:
    push    ax
    mov     ax, word ptr lp25Buf[2]
    cCall   GlobalDOSFree, <ax>
    pop     ax                      ; AX will contain STACKER version.

sl_exit2:
cEnd

sEnd

end
