page 55,132
;******************************************************************************
; IBM Confidential
;
; Copyright IBM Corporation 1989
;
; Module Name: TextOut
;
; Entry Points: ExtTextOut
;               StrBlt
;
; Publics:
;
; Externals: AdapterStrBlt              (in StrBlt.Asm)
;            MemoryStrBlt               (in StrMem.Asm)
;            PrepareStrBlt              (in StrPrep.Asm
;            GetStringxExtent           (in StrExt.Asm)
;            TranslateDrawMode          (in TBINIT.Asm)
;            PStrMem                    (in monotext\pstrmem.asm) <JTG01<
;
; Local Routines:
;
; Programmer: P.R.Hardman
;
; Version 1.10
;
; Date: 5 March 1990
;
; Change Activity: 1.01 7/2/90  More local variables set up for MemoryStrBlt
;                  1.02 12/2/90 sBanding flag added and set to 'false'
;                  1.03 14/2/90 Code segment changed to _TEXT
;                  1.04 16/2/90 Count negated before calling GetStringxExtent,
;                               corrected parameter load for MemoryIsDest
;                  1.05 20/2/90 Set up GS:BX before calling AdapterStrBlt
;                               Convert BitsPixel to Eway fmt for MemoryStrBlt
;                  1.06 21/2/90 Colours are translated here for AdapterStrBlt
;                               instead of calling TranslateDrawMode.
;                  1.07 22/2/90 Tidy up.
;                  1.08 5/3/90  Get bmScanSegment for MemoryStrBlt.
;                  1.09 19/3/90 Bulk of extents code moved to StrExt.
;                  1.10 6/4/90  sBitmapEnd computed for MemoryStrBlt.
;                  1.11 10/4/90 Moved code to segment ETOCODE. Fixed bug in
;                               ETOMemoryIsDest if FillBytes = 0
;         <D31> PRH 22/5/90 Save EDI/ESI because the Grabber code for Win3
;                           assumes they are preserved (undocumented feature!).
;         <D33< PRH  1/6/90 Save/restore 32-bit regs at entry and exit (this
;                           replaces the change for D31).
;         <MWC< MWC 18/6/90 Critical Section Coding
;        <P133< PRH  3/7/90 Correct the test of PaletteFlags
;       <JTG01< JTG  1/6/91 Handle monochrome memory bitmaps with code ported
;                           from the 8514 driver when the driver is not focused
;******************************************************************************

.286            ;make 16-bit segments
.xlist
include         cmacros.inc
include         xdata.inc
include         xequ.inc
include         xmac.inc
include         xgdidefs.inc
.list

;-----------------------------------------------------------------------------
;
;  Externals for this module etc.
;

externFP    PStrMem                     ;<JTG01< in monotext\Pstrmem.asm
                                        ;<JTG01< put in the _PROTECT segment    

createSeg   _ETOCODE, tCode, word, public, CODE

sBegin  tCode
assumes cs,tCode
assumes ds,Data

externNP    AdapterStrBlt               ;in StrBlt.Asm
externNP    MemoryStrBlt                ;in StrMem.Asm
externNP    PrepareStrBlt               ;in StrPrep.Asm
externNP    StringExtents               ;in StrExt.Asm

;------------------------------------------------------------------------------
;
; Code Area
;
.386                                    ;allow use of 80386 register set

;******************************************************************************
;
; Routine Name: StrBlt
;
; Routine Type: Windows Entry Point
;
; Purpose: This routine is included for compatibility with Windows 1.X.
;          It adds the extra parameters required by ExtTextOut to the stack
;          and then jumps to ExtTextOut. The code is taken straight from the
;          Windows 3.0 DDK
;
; Variables: None
;
; Stack Variables: None
;
; Assumptions: Microsoft published the code right in the DDK.
;
;*****************************************************************************

cProc           StrBlt,<FAR,PUBLIC>     ;<D33< save of SI,DI by macro (done by
                                        ;ExtTextOut)

        parmD   lpDstDev
        parmW   DstxOrg
        parmW   DstyOrg
        parmD   lpClipRect
        parmD   lpString
        parmW   Count
        parmD   lpFont
        parmD   lpDrawMode
        parmD   lpTextForm

cBegin  <nogen>                         ;don't let Cmacros fool with the stack
                                        ;until we get to ExtTextOut

;First, we must save our caller's far return address. Use CX & BX for this.

        pop     cx
        pop     bx

;Now dummy up null parameters for the extra parameters needed by ExtTextOut:

        xor     ax,ax
        push    ax                      ;push a dword for lpCharWidths
        push    ax
        push    ax                      ;push a dword for lpOpaqueRect
        push    ax
        push    ax                      ;push a word for Options
        push    bx                      ;push the caller's return address
        push    cx
        jmp     short ExtTextOut        ;now go do the StrBlt using ExtTextOut!

cEnd    <nogen>                         ;don't generate exit code


;******************************************************************************
;
; Routine Name: ExtTextOut
;
; Routine Type: Windows Entry Point
;
; Purpose: This routine determines what sort of action has to be taken for
;          this call, and what the destination of the blit is. The actual
;          work is done by one of three pieces of code depending on the
;          destination and action to be taken.
;
; Variables: None
;
; Stack Variables: None
;
; Assumptions: None
;
;******************************************************************************

cProc   ExtTextOut, <FAR,PUBLIC,WIN,PASCAL>     ;<D33< save of SI,DI by macro

        include  textout.inc            ;stack frame definitions

cBegin
        winentry                        ;<D33< save 32-bit regs


;==============================================================================
; Part 0.5:
; If the request is for a monochrome memory bitmap, then handle it with
; the 8514 code.  Only handle it if the driver is in the background.
;
        assumes ds,Data                 ;<JTG01<

        cmp     Driver_Focused, 1       ;<JTG02< is the driver focused?
        jz      ETOCantUse8514MonoCode  ;<JTG02< yes, don't use 8514 mono code

        les     di, lpDestDev           ;<JTG01< ES:DI -> PDEVICE

        mov     dx, es:[di].bmType      ;<JTG01< get device type into DX
        cmp     dx, PCBITMAP            ;<JTG01< is dest a PC bitmap?
        jnz     ETOCantUse8514MonoCode  ;<JTG01< no, can't use 8514 mono code

        mov     dl, es:[di].bmBitsPixel ;<JTG01< get bits/pixel into BL
        cmp     dl, 1                   ;<JTG01< is dest using 1bpp?
        jnz     ETOCantUse8514MonoCode  ;<JTG01< no, can't use 8514 mono code

ETOUse8514MonoCode:
        arg     lpDestDev               ;<JTG01< setup call to 8514 mono code
        arg     DestxOrg                ;<JTG01<
        arg     DestyOrg                ;<JTG01<
        arg     lpClipRect              ;<JTG01<
        arg     lpString                ;<JTG01<
        arg     Count                   ;<JTG01<
        arg     lpFont                  ;<JTG01<
        arg     lpDrawMode              ;<JTG01<
        arg     lpTextForm              ;<JTG01<
        arg     lpCharWidths            ;<JTG01<
        arg     lpOpaqueRect            ;<JTG01<
        arg     Options                 ;<JTG01<

Public ETOCallPMode8514Code
ETOCallPMode8514Code:
        cCall   <FAR PTR PStrMem>       ;<JTG01< call protect mode function
        jmp     ETOExitNotCritical      ;<JTG01< and exit

;==============================================================================
; Part 1:
; Look at the Count and Options parameters to see what action we should take.
;

Public ETOCantUse8514MonoCode
ETOCantUse8514MonoCode:
        assumes ds,Data                 ;<JTG01<

        cld                             ;set direction forward
        mov     ax,Count                ;get Count
        cmp     ax,0                    ; Check count
        jl      short ETOStringExtents  ;if Count < 0 return string extent

        xor     ax,ax                   ;<MWC< Set Critical Exit Values
        xor     dx,dx                   ;<MWC<
        Start_Critical SectionExit      ;<MWC< Then Declare Section

        mov     ax,Count                ;<MWC< get Count
        cmp     ax,0                    ;<MWC< Check count
        jg      short ETOTestDestination ;if Count > 0 test destination


        test    Options,02h             ;Count = 0 :- draw Opaque rect?
        jnz     short ETOTestDestination ;yes, go to test destination
        xor     dx,dx                   ;no, set high return code to zero

ETOQuickExit:
        xor     ax,ax                   ;set low return code of zero
        jmp     ETOExit                 ;and exit

ETOStringExtents:
        cCall   StringExtents           ;get the y-x extent of the string in
                                        ;DX:AX
        jmp     ETOExitNotCritical      ;and exit

;==============================================================================
; Part 2:
; Test the destination PDEVICE structure byte 1 to find out where to do the
; blt to, then call the appropriate routine.
;

ETOTestDestination:
        mov     sBanding,FALSE          ;assume we will not be banding the blit
        les     di,lpDestDev            ;get the destination PDEVICE
        mov     al,es:[di].high_byte    ;get the device type
        or      al,al                   ;is it the screen?
        jnz     ETOScreenIsDest         ;yes, then go to blit to the screen

                                        ;otherwise it's a blit to memory

;******************************************************************************
; Part 4:
;
; Routine Name: ETOMemoryIsDest
;
; Routine Type: Local
;
; Purpose: This routine does some preprocessing by calling PrepareStrBlt,
;          and then calls MemoryStrBlt to do the actual blit to the screen.
;
; Variables:
;
;
; Stack Variables: OurPixelOp
;
; Assumptions: BitMap segments are always 64K bytes long.
;
;******************************************************************************

Public ETOMemoryIsDest
ETOMemoryIsDest:

;------------------------------------------------------------------------------
; Get the variables we need from the DestDev structure
;
        mov     eax,es:[di].bmBits         ;get pointer to bitmap
        mov     slpBitMap,eax

        mov     al,es:[di].bmBitsPixel     ;get the number of bits per pixel
        bsf     ax,ax                      ;convert to right format for Eway
        mov     sBitsPixel,al

        mov     ax,es:[di].bmSegmentIndex  ;get the segment index
        mov     sSegmentIndex,ax

        mov     ax,es:[di].bmWidthBytes    ;get the bytes per raster line
        mov     sWidthBytes,ax

        mov     ax,es:[di].bmScanSegment   ;get the number of scan lines per
        mov     sScanSegment,ax            ;segment

        mov     ax,es:[di].bmFillBytes     ;get the extra bytes per segment
        neg     ax                         ;convert to last valid byte address
        jc      short ETOSaveSegmentEnd    ;is segment end = 0?
        not     ax                         ;yes, convert it to a silly number

ETOSaveSegmentEnd:
        mov     sSegmentEnd,ax

;------------------------------------------------------------------------------
; Do the pre-processing
;

        mov     cx,es:[di].bmWidth      ;set bitmap width for clip
        mov     dx,es:[di].bmHeight     ;set bitmap height for clip

        cCall   PrepareStrBlt           ;do some preliminary work
        jc      short ETOQuickExit      ;get out now if fatal error

        mov     sOurPixelOp,MAP_B_BLIT  ;initialise to blit to Eway Map B

        cCall   MemoryStrBlt            ;call the PC memory blit code
        jmp     ETOExit                 ;and exit on return



;******************************************************************************
;
; Routine Name: ETOScreenIsDest
;
; Routine Type: Local
;
; Purpose: This routine does a lot of pre-processing for a string blit to the
;          adapter. It then calls AdapterStrBlt to do the actual blit of the
;          string.
;          First TranslateDrawMode is called to translate logical colours to
;          Physical colours. Then PrepareStrBlt is called to do the
;          pre-processing common to both adapter and memory blits.
;          Then AdapterStrBlt is called to do all the adapter related stuff
;          and to blit the string to the screen.
;
; Variables: ScreenWidth
;            ScreenHeight
;
; Stack Variables: sOurPixelOp
;                  lpDrawMode
;
; Assumptions: Map A is set to the display screen
;
;******************************************************************************

ETOScreenIsDest:
        mov     cx,ScreenWidth          ;Set screen width
        mov     dx,ScreenHeight         ;Set screen height

        cCall   PrepareStrBlt           ;do some preliminary work
        jc      ETOQuickExit            ;get out now if fatal error

        test    PaletteFlags,BITBLTACCELERATE ;<P133<must we xlate the colours?
        jz      short ETOSSetPixelOp          ;<P133<no, then don't do it

        lea     bx,TranslateTable       ;get offset of table
        mov     ax,sBackgroundColour
        xlatb                           ;translate the background colour
        mov     sBackgroundColour,ax
        mov     ax,sForegroundColour
        xlatb                           ;translate the foreground colour
        mov     sForegroundColour,ax

ETOSSetPixelOp:
        mov     sOurPixelOp,MAP_A_BLIT  ;initialise to blit to Eway Map A

        memregbase                      ;load GS:BX

        cCall   AdapterStrBlt           ;then go to do the string blt


;******************************************************************************
; This is the exit point for ExtTextOut.
;

ETOExit:

SectionExit:                            ;<MWC< Critical Section Completed
        End_Critical                    ;<MWC<



ETOExitNotCritical:
        winexit                         ;<D33< restore 32-bit regs
cEnd                                    ; end of ExtTextOut

sEnd    tCode
end
