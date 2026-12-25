TITLE  Pixel.asm
SUBTTL IBM Confidential
page 80,132
;/***************************************************************************
;/* Module Name:
;/*            Pixel.asm
;/* Description:
;/*            This file contains the pixel entry point for the Windows
;/*            v 3.0 expressway device driver
;/* Entry Points:
;/*            Pixel
;/* Publics:
;/*            Pixel
;/* Externals:
;/*  ?
;/* Local Routines:
;/*  ?
;/* Programmer:
;/*            R.J Norris
;/* Date:
;/*            28/2/90
;/* Change Activity:
;/*            1/3/90    reviewed by GT
;/*
;/* <P023< RJN 25/4/90   Swap two lines of code to make mix 16 work
;/* <P049< PRH 10/5/90   Add Waitshort before setting pc_vram_indx
;/* <P052< PRH 16/5/90   Do foreground/background stuff for mono bitmaps
;/*  <D33< PRH  1/6/90   Save/restore 32-bit regs at entry and exit
;/* <MWC<     18/06/90   Critical Section Added
;/*<JTG01< JTG  1/6/91   Modify critical section to allow memory bitmaps
;                        to be handled whether or not the driver is focused
;/***************************************************************************

.286

; include files

.xlist
        include         cmacros.inc
        include         xequ.inc
        include         xmac.inc
        include         xgdidefs.inc
        include         xdata.inc
.list


;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*             Pixel
;/* Routine Type:
;/*             Public
;/* Purpose:
;/*        The pixel function may be called upon to set or return
;/*        the colour of a pixel in either a pc main memory bitmap or the
;/*        device.
;/*        The first section of pixel sets up es:[di] to point to the byte
;/*        containing the pixel of interest.
;/*        Then the masks and shift needed to select a pixel from within that
;/*        byte are calculated.
;/*        Finally the pixel is read or written as required
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*               slpDestDev  = pointer to destination pdevice
;/*               sX          = x coordinate of pixel of interest
;/*               sY          = y coordinate of pixel of interest
;/*               sPhysColour = The physical colour value of type PCOLOR
;/*               slpDrawMode = A long pointer to a structure of type DRAWMODE
;/*                             in which can be found the rop2 parameter and
;/*                             the forground and background colurs
;/* Assumptions:
;/*
;/*               Low level Rop routines only use ax register
;/*               Device bitmap structure is same format as PC bitmap struture
;/*               Segements are 64K long
;/*
;/* Psuedo opp :
;/*            if param lpDrawMode = 0
;/*              return physical colour of pixel at X,Y in bitmap specified
;/*              by lpDestDev.
;/*            else
;/*              Set pixel at X,Y in bitmap specified by lpDestDev according
;/*              the pixel operation detailed by rop2 field in lpDrawMode.
;/*            endif
;/*----------------------------------------------------------------------------

page +
createSeg       _OUTPUT,OutputSeg,word,public,CODE
sBegin          OutputSeg
                .386
assumes         cs,OutputSeg
assumes         ds,Data

;Include low level rop routines in this segment

                include outtable.inc

cProc           Pixel,<FAR,PUBLIC>      ;<D33< save of SI,DI by macro

                ParmD   slpDestDev
                ParmW   sX
                ParmW   sY
                ParmD   sPhysColour
                ParmD   slpDrawMode

cBegin
                winentry                        ;<D33< save 32-bit regs

                les     di, slpDestDev          ;<JTG01< get dest PDEVICE struct
                mov     dx, es:[di].bmType      ;<JTG01< get device type into DX
                cmp     dx, PCBITMAP            ;<JTG01< is dest is a PC bitmap?
                jnz     Pixel_DoCritSec         ;<JTG01< no, only run if focused code
                jmp     Pixel_DontDoCritSec     ;<JTG01< yes, run always

Pixel_DoCritSec:                                ;<JTG01<

                mov     ax,0                    ;<MWC< Set Critical Exit Codes
                mov     dx,8000h                ;
                Start_Critical SectionExit      ;<MWC< Then Declare Section

Pixel_DontDoCritSec:                            ;<JTG01<

                les     di,slpDestDev           ; get lpdevice ptr

; first we must check to see if windows has asked us to work on a pixel
; which falls within the pc bitmap

                mov     ax,sX                   ; check X is not to big
                or      ax,ax                   ; or too small
                js      Pixel_Error
                cmp     ax,word ptr es:[di].bmWidth
                jae     Pixel_Error

                mov     ax,sY                   ; check Y is not to big
                or      ax,ax                   ; or too small
                js      Pixel_Error
                cmp     ax,word ptr es:[di].bmHeight
                jae     Pixel_Error

                cmp     word ptr es:[di],PCBITMAP  ; is it a PC bitmap
                je      Pixel_PcBitmap             ; jump if so

Pixel_DeviceBitmap:

                mov     ax,word ptr [VramWindow] ; set up pc vram window
                mov     es,ax

                movzx   di, BitsPixel           ; Convert srce bpp to index
                shr     di, 1
                mov     cx, ShiftMaskTable[di]  ; Get srce shift/mask data
                                                ;  ch is the mask
                                                ;  cl is the shift factor

                memregbase                      ;<P049<set up GS:BX
                waitshort                       ;<P049<wait until not busy

                mov     al,3
                sub     al,cl                   ; get bpp in hardware format
                or      al,motorola             ; access to motorola
                ioregwrite mem_access_mode,al   ; format

                movzx   ebx, ScreenWidth        ; Get screen width
                shr     ebx, cl                 ; Convert to bytes

                movzx   eax, sY                 ; Get YOffset
                mul     ebx                     ; Convert into byte offset
                movzx   ebx, sX                 ;
                shr     ebx, cl                 ; Convert to bytes
                add     eax, ebx                ; Find address of first byte

                mov     di, ax                  ; Save offset within window
                shr     eax, 16                 ; /64K
                ioregwrite pc_vram_indx, al     ; Set up Window

                mov     dl, BitsPixel           ; Need this later

                jmp     Pixel_SetUp

Pixel_PcBitmap:

;Now we must calculate the Segment:offset of the first byte we want to
;work on. The calculation is as follows:-
;
; Segment = ( mod( YOrg/bmScanSegment ) *  bmSegmentIndex ) + bmBits.Segment
;
; Offset  = ( rem( YOrg/bmScanSegment ) *  bmWidthBytes ) + bmBits.Offset
;
; This assumes that there are Always bmScanSegment scanlines in each segment
; of the bitmap, even the first one.


                mov     ax,es:[di].bmSegmentIndex
                or      ax,ax                   ; if so skip calcs
                jz      SetUpSmallBMap

                mov     ax, sY
                mov     bx,es:[di].bmScanSegment
                cmp     ax,bx
                jl      SetUpSmallBMap

                xor     dx,dx
                div     bx

                mov     cx,dx

                mov     bx,es:[di].bmSegmentIndex
                mul     bx
                add     ax,word ptr es:[di].bmBits+2
                push    ax

                xor     bx,bx

                jmp     SetUpOffset

SetUpSmallBMap:
                mov     ax,word ptr es:[di].bmBits+2
                push    ax

                mov     cx,sY
                mov     bx,word ptr es:[di].bmBits

;Now we need to add the xOrg onto the Offset
;
; Offset = Offset + ( ( xOrg*Bpp ) / 8 )
;

SetUpOffset:

                mov     ax,es:[di].bmWidthBytes
                mul     cx
                add     ax,bx                           ;add in offset
                                                        ;0 if not top segment

                movzx   di, es:[di].bmBitsPixel
                mov     dx, di                         ;save for later
                shr     di, 1
                mov     cx, ShiftMaskTable[di]         ; Get srce shift/mask
                                                       ;  ch is the mask
                                                       ;  cl is shift
                mov     bx, sX                         ;
                shr     bx, cl                         ; Convert to bytes
                add     ax,bx
                mov     di,ax
                pop     es



Pixel_SetUp:

; ch = mask from ShiftMaskTable
; dl = bpp

                cmp     dl,8
                jne     Pixel_Not8

                mov     cl,0                    ; shift
                mov     ch,0ffh                 ; mask
                jmp     Pixel_MaskDone

Pixel_Not8:
                mov     ax, sX                  ; get X addr in pixels
                and     al,ch                   ; keep addr into pixel
                mov     cl,al                   ; into cl for shifts

                cmp     dl,4
                jne     Pixel_Not4

                mov     ch,0f0h                 ;
                shl     cl,2                    ; even pel cl=0,  odd cl=4
                shr     ch,cl                   ; even pel ch=f0, odd ch=0f
                mov     ah,4                    ;
                sub     ah,cl                   ;
                mov     cl,ah                   ; even pel cl=4,  odd cl=0
                jmp     Pixel_MaskDone

Pixel_Not4:
                mov     ch,80h                  ;
                shr     ch,cl                   ; pel0 ch=80  pel7 ch=01
                mov     ah,7                    ;
                sub     ah,cl                   ;
                mov     cl,ah                   ; pel0 cl=7   pel7 cl=0

Pixel_MaskDone:

; When we get here cl=shift and ch=mask


                cmp     Seg_slpDrawMode,0       ; if DrawMode is null
                jz      Pixel_Read              ; this is a read pixel request
                                                ; else write pixel
Pixel_Write:
                lds     si,slpDrawMode          ; get pointer to draw mode

                mov     bx ,word ptr [si]       ; Get Rop2 from Draw Mode
                dec     bx                      ; <P023< get in range 0-15
                and     bx, 0fh                 ; <P023< ensure valid
                shl     bx,1                    ;
                add     bx,offset cs:DrawModeTbl


                mov     al,byte ptr sPhysColour ; get colour
                cmp     dl,1                    ;<P052< are we at 1bpp?
                jne     short Do_Write          ;<P052< no, carry on

OneBpp_Write:
                cmp     byte ptr [si].bkColor,al ;<P052< is this the bg colour?
                mov     al,0FFh                 ;<P052< we'll assume it is
                je      short Do_Write          ;<P052< OK, leave it as bg
                xor     al,al                   ;<P052< else set fg ('00')

Do_Write:
                mov     ah,byte ptr es:[di]     ; get destination byte
                shr     ah,cl                   ; get into bottom of byte
                cCall   cs:[bx]                 ; call rop routine
                                                ; result in al

                shl     al,cl                   ; rotate back to correct place
                and     al,ch

                mov     ah,byte ptr es:[di]     ; get destination byte
                not     ch
                and     ah,ch

                or      al,ah
                mov     byte ptr es:[di],al     ; set destination byte

                xor     dx,dx                   ; return good code
                mov     ax,1                    ; to Windows
                jmp     short Pixel_Exit


Pixel_Read:
                mov     al,byte ptr es:[di]     ; get destination byte
                and     al,ch                   ;
                shr     al,cl                   ;

                cmp     dl,1                    ;<P052< are we at 1bpp?
                jne     short Set_Read_Rtn      ;<P052< no, carry on

OneBpp_Read:
                or      al,al                   ;<P052< test the colour bit
                jz      short Set_Read_Rtn      ;<P052< OK, it's already Black
                mov     al,WriteEnable          ;<P052< else set it to White
                                                ;<P052< (WriteEnable is '0F'at
                                                ;<P052< 4bpp, or 'FF' at 8bpp)

Set_Read_Rtn:
                xor     dx,dx                   ; give good return code
                xor     ah,ah                   ; to Windows
                jmp     short Pixel_Exit

Pixel_Error:
                mov     dx,8000h                ; set up register for error
                xor     ax,ax                   ; return to windows and legit
                stc

Pixel_Exit:


SectionExit:                                    ;<MWC< Critical Section Ends
                End_Critical                    ;

                winexit                         ;<D33< restore 32-bit regs
cEnd


sEnd
                end

