page   60,132
TITLE  Control - Perform various GDI control functions
SUBTTL IBM Confidential
;/***************************************************************************
;/* Module Name:        Control.asm
;/*
;/* Description:        support for the display driver escapes
;/*
;/*
;/* Entry Points:
;/* Publics:            Control
;/*
;/*
;/*
;/*
;/* Externals:          NONE
;/*
;/* Local Routines:     NONE
;/*
;/*
;/*
;/* Programmer:         Roger Campbell
;/*
;/* Date:               10-Jan-90
;/*
;/* Change Activity:
;/*
;/*    <20<    26/3/90  RJN  Fixed Palette
;/*    <P030<  30/4/90  GT   Fix set palette code!
;/*    <D33<   1/6/90   PRH  Save/restore 32-bit regs at entry and exit
;/*    <P096<  13/6/90  GT   Prevent exceptions from 'bad' calls
;/*    <MWC<   18/6/90  MWC  Critical Section Coding
;/*    <P154<  23/07/90 RJN  Fix for PTR152 sprite flash - prematurely closed!
;/*   <P0032<  13/08/91 OPG  popf in Control is replaced by RestoreInterrupt
;/*                          macro. This macro is in XMAC.INC
;/*   <D006    11/25/91 MOH  Remove support for SetColourTable
;/*
;/***************************************************************************
.286
.xlist
include CMACROS.INC
include xequ.inc
include xdata.inc
include xmac.inc
.list

subttl  Code Area
sBegin  Code
assumes cs,Code
assumes ds,Data

page +
;/*----------------------------------------------------------------------------
;/* Routine Name:       Control
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Provides an entry point for device dependent operations
;/*                     mapped from the GDI Escape call.
;/*
;/* Variables:          NONE
;/*
;/*
;/* Stack Variables:    lpDevice        dword   points to PDEVICE structure
;/*                     Function        word    index of operation to perform
;/*                     lpInData        dword   points to input data
;/*                     lpOutData       dword   points to optional output data
;/*
;/* Assumptions:
;/*
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*         NONE
;/*
;/* Exit:
;/*      <register>     <description>
;/*          AX         0 if error
;/*                     1 if success
;/*
;/* Used:    BX,CX,DX,ES
;/*
;/* Code:
;/*
;/*
;/*
;/*
;/*
;/*----------------------------------------------------------------------------
;/*     Device Driver Escapes   (page 5.26 of DDK)
;/*
;/*     Function Number         Description
;/*
;/*             4               SetColourTable
;/*             5               GetColourTable
;/*             8               QueryEscapeSupport
;/*
;/*----------------------------------------------------------------------------
cProc   Control,<FAR,PUBLIC>           ;<D33< save of SI,DI by macro

        parmD   lpDevice
        parmW   Function
        parmD   lpInData
        parmD   lpOutData

cBegin
.386
        winentry                        ;<D33< save 32-bit regs
        mov     dx, ds                  ;  save DS (= Data)
        assumes ds, nothing

          ; <P096< DON'T look at any input data yet: there may be none!

        xor     ax, ax                  ; assume we have a bad func code passed


;<D006   cmp     Function, 4             ; does he want to set the colour table
;<D006   je      short SetColourTable    ; yes! go do it


        cmp     Function, 5             ; does he want to get the colour table
        je      short GetColourTable    ; yes! go do it


        cmp     Function, 8             ; does he want to know which escapes
        je      short QueryEscapeSupport ; yes, go do it
;
ExitControlNode:
        jmp     ExitControl             ; nope, return error (AX = 0)


;/***************************************************************************
; QueryEscapeSupport
;       check if function number supported. Return AX = 1 if supported
;                                                  AX = 0 if not
;
; AX contains 0
; BX has the control number that he wants to inquire about:
;/***************************************************************************

QueryEscapeSupport:
        lds     si, lpInData            ; <P096< Point DS:SI at input data
        lodsw                           ; <P096< Get the index into BX
        mov     bx, ax                  ; <P096<
        xor     ax, ax                  ; <P096<

        inc     ax                      ; assume we support the function
;<D006  cmp     bx, 4                   ; is it a set colour table?
;<D006  je      ExitControl             ; yes, return success!
        cmp     bx, 5                   ; is it a get colour table?
        je      ExitControl             ; yes, return success!
        cmp     bx, 8                   ; is it an Inquire Control Capability?
        je      ExitControl             ; yes, return success!
        dec     ax                      ; otherwise, return 0 (failure)
        jmp     ExitControl


;/***************************************************************************
GetColourTable:
;
;       Copy the RGB values indexed by BX from the palette to the output
;       data area
;
;/***************************************************************************

        cmp     seg_lpOutData, 0
        je      ExitControl

        lds     si, lpInData            ; <P096< Point DS:SI at input data
        lodsw                           ; <P096< Get the index into BX
        mov     bx, ax                  ; <P096<
        xor     ax, ax                  ; <P096<

        les     di, lpOutData
                                ; now ES:DI points to return data

        mov     ds, dx          ; get back DS (= Data)
        assumes ds, Data
        mov     si, DataOFFSET Palette
                                ; now DS:SI points to base of table
        add     si, bx          ; point to colour table entry (there are 3 bytes
        add     si, bx          ; per entry in PALETTE)
        add     si, bx          ;
        movsw                   ; get the RED and the GREEN values
        movsb                   ; get the BLUE value
        xor     ax, ax          ; and return a 0 in the high byte of RGB dword
        stosb                   ;
        inc     ax              ; return a 1 success code
        jmp     ExitControl     ; and we're done

;/***************************************************************************
SetColourTable:
;
; If BX == FFFFH then we are to assume all colours are indexes
; If BX == FFFEH then we are to assume all colours are RGB values
;
;/***************************************************************************

        mov  ax,-1                      ;<MWC< Set Result For Critical Failure
        Start_Critical  Section_Exit    ;<MWC< Do Or Die?

        assumes ds, nothing
        assumes es, Data


        mov     es, dx                  ; make ES = Data
        lds     si, lpInData            ; <P096< Point DS:SI at input data
        lodsw                           ; <P096< Get the index into BX
        mov     bx, ax                  ; <P096<
        xor     ax, ax                  ; <P096<

IFDEF WIN3                             ; <20<
        or      bx,bx                   ; <20< is the value FFFF or FFFE
        jns     SCTSetPalette           ; <20< jump if not to set palette entry
        cmp     bx,0ffffh               ; <20< if FFFF use index, else use RGB
        sete    es:[AssumeIndex]        ; <20< AssumeIndex = 1 (work in indexes)
                                        ; <20< AssumeIndex = 0 (work in RGB)
        mov     ax,1                    ; <20< return success
        jmp     short ExitControl       ; <20< we're done
                                        ; <20<
ENDIF                                   ; <20<


SCTSetPalette:

; Now we must update our palette data to reflect the change in colour in case
; some old app comes along.  We want to be able to restore with the change!

        mov     di, DataOFFSET Palette  ; point at the beginning of the palette
        add     di, bx                  ; point at correct entry in PALETTE
        add     di, bx                  ; (each entry is 3 bytes long)
        add     di, bx                  ;
        lodsw                           ; get RED in AL, GREEN in AH
        stosw                           ; save it in our palette
        mov     cx, ax                  ; save these colours in CX
        lodsb                           ; get the BLUE in AL
        stosb                           ; save it in our palette
        mov     bh, al                  ; save this colour in BH
        assumes es, nothing
        les     di, lpOutData           ; now fill up the return area
        mov     es:[di+2], al           ; return BLUE
        mov     ax, cx                  ;
        stosw                           ; return RED+GREEN
;/***************************************************************************
; At this point:
;        BL has the colour index to define.
;        BH has the BLUE value.
;        CL has the RED value.
;        CH has the GREEN value.
;/***************************************************************************
        assumes ds, Data
        mov     ds,dx                    ; restore ds = Data
        pushf                            ; don't let anyone disturb us
        cli
        mov     al, palette_index_lo
        mov     ah, bl                   ; select palette data location (index)
        ioregwrite  index,ax             ; write it to index reg
        mov     al, palette_index_write_hi
        mov     ah, 0                    ; palette location hi byte (0)
;       ioregwrite  index,ax             ; <P154< don't write it to index

        mov     al, palette_data         ; load data port address
        ioregwrite  index,al             ; index => palette data

PaletteDataOut:
        mov     al, cl                  ; <P030< Get R value
        ioregwrite  dataio, al          ; <P030< Write out to port
        mov     al, ch                  ; <P030< Get G value
        ioregwrite  dataio, al          ; <P030< Write out to port
        mov     al, bh                  ; <P030< Get B value
        ioregwrite  dataio, al          ; <P030< Write out to port

;<P0032<        popf                             ; reenable interrupts
        RestoreInterrupt a              ; <P0032< use register ax
        mov     ax, 1                    ; set return code good


Section_Exit:                   ;<MWC< Skip Critical Section Target
        End_Critical            ;<MWC< Critical Section Complete Code


ExitControl:
        winexit                         ;<D33< restore 32-bit regs
cEnd    Control

sEnd    Code
end