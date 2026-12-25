;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   UTILS.ASM
;
;   Copyright (c) Microsoft Corporation 1989, 1990. All rights reserved.
;
;   This module contains utility assembler functions for
;   the level 1 sound driver. 
;
;   Revision history:
;
;    1/10/90        First created by NigelT
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        .286

        ?PLM=1  ; pascal call convention
        ?WIN=0  ; Windows prolog/epilog code

        .xlist
        include cmacros.inc
        .list

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   External functions
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   Local data segment
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        sBegin DATA
externB fReEnter
        sEnd DATA

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   Code segment
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        sBegin CODE

        assumes cs, CODE
        assumes ds, DATA

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   Local (private) functions
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;       Public exported functions
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
; @doc INTERNAL
;
; @api void | SpeakerBeep | Makes the speaker go beep!
;
; @rdesc There is no return value
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

cProc SpeakerBeep <NEAR,PUBLIC> <si>

    cBegin

    xor	ax,ax		; indicate failure to beep
    cmp	fReEnter,al	; first time in ?
    jnz SpeakerX

    ; read the current speaker frequency and save it
    mov al,0B6H                 ; timer 2 mode 3
    out 43H,al                  ; define mode
    in al,42H                   ; read lsbyte
    mov ah,al                   ; save it
    in al,42H                   ; read ms byte
    mov si,ax                   ; save old freq in SI

    ; set the freq we want

    mov cx,750                  ; freq we want

    mov al,0B6H                 ; timer 2 mode 3
    out 43H,al                  ; define mode

    mov dx,0012H
    mov ax,3FE0H                ; DX,AX has 1,196,000 (clock rate)
    div cx                      ; AX has divisor we need to set
    out 42H,al                  ; set ls byte
    mov al,ah
    out 42H,al                  ; set ms byte

    ; enable the output

    in al,61H
    or al,03H
    out 61H,al

    ; waste some time

    push cx
    mov cx,0F000H
    loop $
    pop cx

    ; disable the output

    in al,61H
    and al,0FCH
    out 61H,al

    ; reset the old frequency (as if we cared)

    mov al,0B6H                 ; timer 2 mode 3
    out 43H,al                  ; define mode
    mov ax,si                   ; old freq
    out 42H,al                  ; read lsbyte
    mov ah,al                   ; save it
    out 42H,al                  ; read ms byte

SpeakerX:


    cEnd

    sEnd CODE

    end
