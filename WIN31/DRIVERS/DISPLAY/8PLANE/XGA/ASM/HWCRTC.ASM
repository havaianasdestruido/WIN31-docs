;******************************************************************************
;
; NAME: HWCRTC.ASM
;
; FUNCTION: XGA hardware register initialization routines.
;
; HISTORY:
;
; <20>     21/03/90 RJN Fixed Palette
;                   Now loads palette from copy in data segment
;                   No longer sets up PhysicalIndexTable
; <01<     05/04/90 GT  Only write Green value to mono monitor's palette
; <02<     10/04/90 RJN Made CrtcInit a NEAR proc
; <P003<   19/04/90 RJN Removed code to setup palette mask
;                       this is now in Clearscreen to avoid flash
; <D31<    27/05/90 MWC Vdd Code Requires Driver Co-operation
; <KJE03>  06Nov91  KJE Added DMQS support for XGA hardware initialization.
;
;******************************************************************************
name HWCRTC
page 60,132

.286

;***************************************************************************
; Includes
;***************************************************************************
include cMacros.inc
include xdata.inc
include xequ.inc
include xmac.inc
include dmqsdata.inc
include dmqsinit.inc

;***************************************************************************
; Structure definitions
;***************************************************************************
SpringCollection struc
  Horizontal       dw ?
  Vertical         dw ?
  Table            dw ?
  Leng             dw ?
SpringCollection ends

;***************************************************************************
; Data Segment
;***************************************************************************
sBegin Data

;===========================================================================
; XGA 640x480 Register mode setting data
;===========================================================================
CRTC_640 label byte
;Reset Stuff
        db  disp_mode1,          00000001b ; Apply reset
        db  disp_mode1,          00000000b ; Remove reset
;Horizontal Scan Units
        db  horiz_total,         99        ;
        db  horiz_display_end,   79        ;
        db  horiz_blank_start,   79        ;
        db  horiz_blank_end,     99        ;
        db  horiz_sync_start,    85        ;
        db  horiz_sync_end1,     97        ;
        db  horiz_sync_end2,     00h       ;
        db  horiz_skew,          00h       ;
;Vertical Scan Units
        db  vert_total_lo,       0Ch       ; 524=
        db  vert_total_hi,       2h        ;
        db  vert_display_end_lo, 0DFh      ; 479
        db  vert_display_end_hi, 1h        ;
        db  vert_blank_start_lo, 0DFh      ; 479
        db  vert_blank_start_hi, 1h        ;
        db  vert_blank_end_lo,   0Ch       ; 524
        db  vert_blank_end_hi,   2h        ;
        db  vert_sync_start_lo,  0EAh      ; 490
        db  vert_sync_start_hi,  1h        ;
        db  vert_sync_end,       0ECh      ; 492 (bot 5 bits)
        db  vert_line_comp_lo,   0FFh      ;
        db  vert_line_comp_hi,   0FFh      ;
;Clock
        db  clock_sel,           000h      ;
        db  disp_mode2,          00000011b ; 8bpp, vx1, hx1
        db  disp_mode1,          11000111b ; Non-interlaced, clock too
                                           ;  slow.

CRTC_640L EQU (($-CRTC_640)/2)

;===========================================================================
; XGA 1024x768 Register mode setting data
;===========================================================================
CRTC_1024 label byte
;Reset Stuff
        db  disp_mode1,          00000001b ; Apply reset
        db  disp_mode1,          00000000b ; Remove reset
;Horizontal Scan Units
        db  horiz_total,         157       ;
        db  horiz_display_end,   127       ;
        db  horiz_blank_start,   127       ;
        db  horiz_blank_end,     157       ;
        db  horiz_sync_start,    135       ;
        db  horiz_sync_end1,     156       ;
        db  horiz_sync_end2,     40h       ;
        db  horiz_skew,          04h       ;
;Vertical Scan Units
        db  vert_total_lo,       030h      ; 816
        db  vert_total_hi,       3h        ;
        db  vert_display_end_lo, 0FFh      ; 767
        db  vert_display_end_hi, 2h        ;
        db  vert_blank_start_lo, 0FFh      ; 767
        db  vert_blank_start_hi, 2h        ;
        db  vert_blank_end_lo,   030h      ; 816
        db  vert_blank_end_hi,   3h        ;
        db  vert_sync_start_lo,  000h      ; 767
        db  vert_sync_start_hi,  3h        ;
        db  vert_sync_end,       008h      ; 771 (bot 5 bits)
        db  vert_line_comp_lo,   0FFh      ;
        db  vert_line_comp_hi,   0FFh      ;
;Clock
        db  clock_sel,           00001101b ; 3rd osc, 40-80Mhz
        db  disp_mode2,          00000011b ; 8bpp, vx1, hx1
        db  disp_mode1,          00001111b ; Interlaced, clock too slow.

CRTC_1024L EQU (($-CRTC_1024)/2)

;===========================================================================
; Table to choose modes that are available for the XGA.
;===========================================================================
Choice label word
                 ;<Horz,  Vert, Table,     Len        >
 SpringCollection <640,   480,  CRTC_640,  CRTC_640L  >
 SpringCollection <1024,  768,  CRTC_1024, CRTC_1024L >
 SpringCollection <0>

sEnd

;***************************************************************************
; Code segment
;***************************************************************************
CreateSeg _INIT, InitSeg, WORD PUBLIC, CODE

sBegin  InitSeg
assumes cs,InitSeg
.386

;***************************************************************************
; FUNCTION
;
; NOTE - Created this function from pre-DMQS initialization code. <KJE03>
;
;***************************************************************************
assumes  ds,Data
cProc  CrtcModeInit,<FAR>
cBegin

      push    ds

      mov     ax, SEG ScreenWidth
      mov     ds, ax

      mov     ax, ScreenWidth               ; Get Desired Width
      mov     cx, ScreenHeight              ; and Height
      mov     bx, OFFSET Choice             ; Load Table Ponter

NextChoice:

      cmp     WORD PTR [bx],0               ; End Of Choice ?
      je      ErrorFound                    ; Then We Have An Error
      cmp     WORD PTR [bx].Horizontal, ax  ; Else Compare Horizontal
      jne     StepOver                      ; If Not the same step onto next
      cmp     WORD PTR [bx].Vertical, cx    ; Else Compare The Vertical
      je      FoundChoice                   ; If Equal We Have Found It

StepOver:                                   ; Prepare For Next Entry

      add     bx,size SpringCollection      ; Jump Over This Entry
      jmp     NextChoice                    ; Doit again

ErrorFound:

      mov     ax,-1
      jmp     CrtcModeExit

FoundChoice:

      mov     si, WORD PTR [bx].Table
      mov     cx, WORD PTR [bx].Leng

      cld

OutputNextRegister:

      lodsw
      ioregwrite index,ax
      loop       OutputNextRegister

CrtcModeExit:

      pop     ds
cEnd

;***************************************************************************
; FUNCTION
;***************************************************************************
assumes  ds,Data
cProc  CrtcInit,<FAR,PUBLIC>
  ParmW  SkipInitPalette
cBegin

      mov     ax, SEG ScreenWidth
      mov     ds, ax

      ;=======================================================================
      ; Disable page translation
      ;=======================================================================
      xor          ax, ax
      IoRegWrite   virt_mem_ctrl, ax   ; Reg Offset 6h <- 0h

      ;========================================================================
      ; START DMQS Service Code. <KJE03>
      ;========================================================================

      ;=======================================================================
      ; Perform Monitor Mode specific CRTC initialization based on mode
      ; selected.
      ;=======================================================================
      cmp     DMQSIsSupported, TRUE
      je      InitCRTCWithDMQS

      cCall   CrtCModeInit             ; Moved old code into a routine that
                                       ;  is called from here. <KJE03>

      cmp     ax, -1
      jne     SetGenXGARegisters

      jmp     CrtcInitEnd

InitCRTCWithDMQS:

      cCall   DMQSInitXGAModeRegs <BestDMQSIndex>

SetGenXGARegisters:

      ;========================================================================
      ; END DMQS Service Code. <KJE03>
      ;========================================================================

      ;=======================================================================
      ; Set the start address to zero.
      ;=======================================================================
      mov          ax, start_addr_lo         ; ah=0, al-> start lo addr
      ioregwrite   index, ax
      mov          al, start_addr_mi
      ioregwrite   index, ax
      mov          al, start_addr_hi
      ioregwrite   index, ax

      ;=======================================================================
      ; buffer pitch = ( ScreenWidth >> crtc_granularity) * CardBitsPixel
      ;=======================================================================
      mov          bx, [ScreenWidth]
      shr          bx, Crtc_Granularity      ; div by granularity
      mov          cl, [CardBitsPixel]
      shl          bx, cl                    ; * bits per pixel
      mov          ah, bl                    ; ah = (calc value) Low
      mov          al, buffer_pitch_lo
      ioregwrite   index, ax

      mov          ah, bh                    ; ah = (calc value) High
      mov          al, buffer_pitch_hi
      ioregwrite   index, ax

      ;=======================================================================
      ; Set hardware serialiser display format = CardBitsPixel. This is
      ; a common setting for all monitor resolution modes.
      ;=======================================================================
      mov          al, disp_mode2
      ioregwrite   index, al
      ioregread    al, dataio                ; get old value
      and          al, not 07h               ; remove old pixel format
      mov          bl, [CardBitsPixel]
      and          bl, 07h                   ; remove motorola bit
      or           al, bl
      ioregwrite   dataio, al                ; write it back

      mov          cx, SkipInitPalette       ; <D31< Want to init palette?
      jcxz         PerformLoadPalette        ; If 0 then we do.
      jmp          SkipLoadPalette

PerformLoadPalette:

      ;=======================================================================
      ; Set hardware palette display mask = 0 (blank while load the palette)
      ;=======================================================================
      mov          al, palette_mask
      mov          ah, 0
      ioregwrite   index, ax

      ;=======================================================================
      ; Set hardware palette sequence register = RGB
      ;=======================================================================
      mov          ax, palette_rgb
      ioregwrite   index, ax

      ;=======================================================================
      ; Set hardware palette write index register = 0
      ;=======================================================================
      mov          al, palette_index_lo
      mov          ah, 0
      ioregwrite   index, ax
      mov          al, palette_index_write_hi
      ioregwrite   index, ax

      ;=======================================================================
      ; Set hardware index to palette data register
      ;=======================================================================
      mov          al, palette_data
      ioregwrite   index, al

      mov     si,DataOFFSET Palette   ;<20< now DS:SI points at our palette
      mov     cx, [PaletteColors]     ;<20< either 256 or 16
      cCall   LoadPaletteEntries      ;<20< load whole Palette

      ;=======================================================================
      ; Now for general hardware state
      ;=======================================================================
      MemRegBase

      ;=======================================================================
      ; Set hardware MapA Base = VramBase
      ;=======================================================================
      memregwrite     pi_map_index, mapa
      mov             eax, [VramBase]
      memregwrite     pi_map_base_ptr, eax

      ;=======================================================================
      ; Set hardware MapA Width = ScreenWidth -1
      ;=======================================================================
      mov             ax, [ScreenWidth]
      dec             ax
      memregwrite     pi_map_width, ax

      ;=======================================================================
      ; Set hardware MapA Height= ScreenHeight -1
      ;=======================================================================
      mov             ax, [ScreenHeight]
      dec             ax
      memregwrite     pi_map_height, ax

      ;=======================================================================
      ; Set hardware MapA Format = CardBitsPixel
      ;=======================================================================
      mov             al, [CardBitsPixel]
      memregwrite     pi_map_format, al

      ;=======================================================================
      ; Set hardware update enable = WriteEnable
      ;=======================================================================
      xor             ax, ax
      mov             al, [WriteEnable]
      memregwrite     plane_mask, ax

      ;=======================================================================
      ; Set hardware colour compare value = 0
      ;=======================================================================
      memregwrite     colour_comp_colour, 0

      ;=======================================================================
      ; Set hardware colour compare function = inhibit
      ;=======================================================================
      memregwrite     colour_comp_fun, inhibit

      ;=======================================================================
      ; Set hardware carry chain mask = default_carry_chain
      ;=======================================================================
      mov             ax, default_carry_chain
      memregwrite     carry_chain_mask, ax

SkipLoadPalette:                            ; <D31< Int2f No Reload Palette!

      ;=======================================================================
      ; Now Reset Driver Variables To Force Co-routines To Initialise
      ; Themselves <D31< Block Moved From HwSetUp.
      ;=======================================================================
      mov    CursorTurnedOn, FALSE          ; <06< Indicate no cursor yet
      mov    SystemFontCached, FALSE
      mov    SecondaryFontHeight, 0

      mov    ScreenBitmapSaved, FALSE       ; <01< invalidate SaveScreen
                                            ; <01< data area
      ;=======================================================================
      ; Indicate Success
      ;=======================================================================
      xor ax,ax

CrtcInitEnd:

cEnd

;***************************************************************************
; FUNCTION
;***************************************************************************
assumes ds,Data
cProc LoadPaletteEntries
cBegin

       ;=======================================================================
       ; Set hardware palette write index register = 0
       ;=======================================================================
       mov          ah, 0
       mov          al, palette_index_lo
       ioregwrite   index, ax
       mov          ah,0
       mov          al, palette_index_write_hi
       ioregwrite   index, ax

       ;=======================================================================
       ; Set hardware index to palette data register
       ;=======================================================================
       mov          al, palette_data
       ioregwrite   index, al

       ;=======================================================================
       ; Set up dx to dataio register
       ;=======================================================================
       mov          dx,[IoRegBase]
       add          dx,dataio

       ;=======================================================================
       ; <01< When using a mono monitor kill R & B values to stop
       ; <01< modulation => better output
       ; <01< Keep palette entries normal for dithering purposes
       ;=======================================================================

Public LoadPalette
LoadPalette:

       push    bx                      ; <01< Save register just in case
       mov     bx, 0FFFFh              ; <01< Set colour mask
       cmp     ColourMonitor, true     ; <01< ds access assumed
       je      ENPaletteLoadLoop       ; <01< Set mask differently if mono
       mov     bx, 0FF00h              ; <01< Set mono mask

ENPaletteLoadLoop:

       lodsw                           ; get red & green  (DS:SI = Palette)
       and     ax, bx                  ; <01< Mask off R value IF mono
       out     dx, ax

       lodsb                           ; get blue
       and     al, bl                  ; <01< Mask off B value IF mono
       out     dx, al
       loop    ENPaletteLoadLoop

       pop     bx                      ; <01< Restore register just in case
cEnd

sEnd
end
