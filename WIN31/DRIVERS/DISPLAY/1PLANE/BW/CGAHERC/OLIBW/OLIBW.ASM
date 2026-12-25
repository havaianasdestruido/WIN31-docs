
         page    ,132
;-----------------------------Module-Header-----------------------------;
; Module Name:  OLIBW.ASM
;
;   This module contains functions and definitions specific to
;   the Olivetti 640 x 400 Monochrome Display Driver.
;
; Created: 19-Aug-1987
; Author:  Walt Moore [waltm]
;
; Copyright (c) 1984-1987 Microsoft Corporation
;
; Exported Functions:   none
;
; Public Functions:     physical_enable
;                       physical_disable
;
; Public Data:
;               PHYS_DEVICE_SIZE                info_table_base
;               BW_THRESHOLD                    physical_device
;               COLOR_FORMAT                    interlace_adjust
;               SCREEN_W_BYTES                  rot_bit_tbl
;               SCREEN_WIDTH                    color_table
;               SCREEN_HEIGHT                   ScreenSelector
;               COLOR_TBL_SIZE                  BlueMoonSeg_colo_table
;               Y_SHIFT_COUNT                   PixelSeg_interlace_adjust
;               EVEN_SCAN_INC                   LineSeg_interlace_adjust
;               ODD_SCAN_INC                    ScanlineSeg_interlace_adjust
;               TOGGLE_EVEN_ODD                 BlueMoonSeg_interlace_adjust
;               INTERLACE_WRAP                  BlueMoonSeg_color_table
;               SCAN_INC_PLUS_WRAP              mode
;               DEB_DRIVER                      devicetype
;               DEB_HARDWARE                    forecolor
;               PVC_POSMON                      backcolor
;               DEB_DRV_AND_HW
;
;               HYPOTENUSE
;               Y_MAJOR_DIST
;               X_MAJOR_DIST
;               Y_MINOR_DIST
;               X_MINOR_DIST
;               MAX_STYLE_ERR
;
;               HERCULES_DEFINED
;
;                H_HATCH_BR_0, H_HATCH_BR_1, H_HATCH_BR_2, H_HATCH_BR_3
;                H_HATCH_BR_4, H_HATCH_BR_5, H_HATCH_BR_6, H_HATCH_BR_7
;                V_HATCH_BR_0, V_HATCH_BR_1, V_HATCH_BR_2, V_HATCH_BR_3
;                V_HATCH_BR_4, V_HATCH_BR_5, V_HATCH_BR_6, V_HATCH_BR_7
;               D1_HATCH_BR_0,D1_HATCH_BR_1,D1_HATCH_BR_2,D1_HATCH_BR_3
;               D1_HATCH_BR_4,D1_HATCH_BR_5,D1_HATCH_BR_6,D1_HATCH_BR_7
;               D2_HATCH_BR_0,D2_HATCH_BR_1,D2_HATCH_BR_2,D2_HATCH_BR_3
;               D2_HATCH_BR_4,D2_HATCH_BR_5,D2_HATCH_BR_6,D2_HATCH_BR_7
;               CR_HATCH_BR_0,CR_HATCH_BR_1,CR_HATCH_BR_2,CR_HATCH_BR_3
;               CR_HATCH_BR_4,CR_HATCH_BR_5,CR_HATCH_BR_6,CR_HATCH_BR_7
;               DC_HATCH_BR_0,DC_HATCH_BR_1,DC_HATCH_BR_2,DC_HATCH_BR_3
;               DC_HATCH_BR_4,DC_HATCH_BR_5,DC_HATCH_BR_6,DC_HATCH_BR_7
;
; General Description:
;
;       Windows 2.0 display driver for Olivetti and AT&T 640 x 400
;       monochrome displays, and for monochrome display on the Olivetti
;       EGC or AT&T DEB with color CRT.
;
;       This also handles the Olivetti Positive Video Controller;
;       changes to support this are:
;
;               1.  Removal of 'gotdeb' variable.
;               2.  New byte variable 'devicetype' (replacing gotdeb).
;               3.  New device bits defined.
;               4.  Specific check for PVC made in init segment.
;               5.  Modification of enable/disable for PVC
;               6.  Change to action if DEB device handle fails
;                   to close.
;
; Restrictions:
;
; History:
;       15 sep 87       peterbel        Olivetti PVC enhancement from whall.
;-----------------------------------------------------------------------;
STOP_IO_TRAP    equ 4000h               ; stop io trapping
START_IO_TRAP   equ 4007h               ; re-start io trapping

if1
%out Olivetti indigenous monochrome or PVC display driver
endif

;       Definitions for DEB and PVC controllers:

DEB_DRIVER      =       00000001b       ; MS-DOS Deb driver loaded
DEB_HARDWARE    =       00000010b       ; Deb hardware present
PVC_POSMON      =       00000100b       ; Positive Video Controller
DEB_DRV_AND_HW  =       DEB_DRIVER + DEB_HARDWARE

incDevice = 1                           ;Include control for gdidefs.inc

        .xlist
        include cmacros.inc
        include cursor.inc
        include gdidefs.inc
        include display.inc
        include macros.mac
        .list


        externFP GetProfileInt          ;WIN.INI routines
        externFP GetProfileString       ;  used for DEB color
        externFP WriteProfileString     ;  initialization.


        public  HERCULES_DEFINED

        public  PHYS_DEVICE_SIZE        ;Number of bytes in physical device
        public  BW_THRESHOLD            ;Black/white threshold
        public  COLOR_FORMAT            ;Color format
        public  SCREEN_W_BYTES          ;Screen width in bytes
        public  SCREEN_WIDTH            ;Screen width in pixels
        public  SCREEN_HEIGHT           ;Screen height in scans
        public  COLOR_TBL_SIZE          ;Number of entries in color table

        public  physical_enable         ;Enable routine
        public  physical_disable        ;Disable

        public  physical_device         ;Physical device descriptor
        public  info_table_base         ;GDIInfo table base address

        public  mode
        public  forecolor
        public  backcolor
        public  devicetype

        public  DEB_DRIVER
        public  DEB_HARDWARE
        public  PVC_POSMON
        public  DEB_DRV_AND_HW

        public  Y_SHIFT_COUNT
        public  INTERLACE_WRAP
        public  SCAN_INC_PLUS_WRAP
        public  ODD_SCAN_INC
        public  EVEN_SCAN_INC
        public  TOGGLE_EVEN_ODD

        public  HYPOTENUSE
        public  Y_MAJOR_DIST
        public  X_MAJOR_DIST
        public  Y_MINOR_DIST
        public  X_MINOR_DIST
        public  MAX_STYLE_ERR

        public  BlueMoonSeg_color_table ;Table of physical colors

        public   H_HATCH_BR_0, H_HATCH_BR_1, H_HATCH_BR_2, H_HATCH_BR_3
        public   H_HATCH_BR_4, H_HATCH_BR_5, H_HATCH_BR_6, H_HATCH_BR_7
        public   V_HATCH_BR_0, V_HATCH_BR_1, V_HATCH_BR_2, V_HATCH_BR_3
        public   V_HATCH_BR_4, V_HATCH_BR_5, V_HATCH_BR_6, V_HATCH_BR_7
        public  D1_HATCH_BR_0,D1_HATCH_BR_1,D1_HATCH_BR_2,D1_HATCH_BR_3
        public  D1_HATCH_BR_4,D1_HATCH_BR_5,D1_HATCH_BR_6,D1_HATCH_BR_7
        public  D2_HATCH_BR_0,D2_HATCH_BR_1,D2_HATCH_BR_2,D2_HATCH_BR_3
        public  D2_HATCH_BR_4,D2_HATCH_BR_5,D2_HATCH_BR_6,D2_HATCH_BR_7
        public  CR_HATCH_BR_0,CR_HATCH_BR_1,CR_HATCH_BR_2,CR_HATCH_BR_3
        public  CR_HATCH_BR_4,CR_HATCH_BR_5,CR_HATCH_BR_6,CR_HATCH_BR_7
        public  DC_HATCH_BR_0,DC_HATCH_BR_1,DC_HATCH_BR_2,DC_HATCH_BR_3
        public  DC_HATCH_BR_4,DC_HATCH_BR_5,DC_HATCH_BR_6,DC_HATCH_BR_7




;       The following label provides some error checking at link time
;       as to whether a module was compiled for the CGA or for the
;       Hercules card (or a card using the hercules interleaving).
;       This label enables extern statements which the linker will
;       catch in case of incorrect target adapters.

        externA ScreenSelector          ; an import from the kernel
        externA WinFlags                ; in protected mode or not
        externFP AllocSelector          ; create a new selector
        externFP FreeSelector           ; free the selector
        externFP AllocCSToDSAlias       ; CS -> DS (new)


HERCULES_DEFINED = 1



;-----------------------------------------------------------------------;
;       The hatched brush pattern definitions
;-----------------------------------------------------------------------;

H_HATCH_BR_0    equ     00000000b       ;Horizontal Hatched brush colors
H_HATCH_BR_1    equ     00000000b
H_HATCH_BR_2    equ     00000000b
H_HATCH_BR_3    equ     00000000b
H_HATCH_BR_4    equ     11111111b
H_HATCH_BR_5    equ     00000000b
H_HATCH_BR_6    equ     00000000b
H_HATCH_BR_7    equ     00000000b

V_HATCH_BR_0    equ     00001000b       ;Vertical Hatched brush colors
V_HATCH_BR_1    equ     00001000b
V_HATCH_BR_2    equ     00001000b
V_HATCH_BR_3    equ     00001000b
V_HATCH_BR_4    equ     00001000b
V_HATCH_BR_5    equ     00001000b
V_HATCH_BR_6    equ     00001000b
V_HATCH_BR_7    equ     00001000b

D1_HATCH_BR_0   equ     10000000b       ;\ diagonal brush colors
D1_HATCH_BR_1   equ     01000000b
D1_HATCH_BR_2   equ     00100000b
D1_HATCH_BR_3   equ     00010000b
D1_HATCH_BR_4   equ     00001000b
D1_HATCH_BR_5   equ     00000100b
D1_HATCH_BR_6   equ     00000010b
D1_HATCH_BR_7   equ     00000001b

D2_HATCH_BR_0   equ     00000001b       ;/ diagonal hatched brush colors
D2_HATCH_BR_1   equ     00000010b
D2_HATCH_BR_2   equ     00000100b
D2_HATCH_BR_3   equ     00001000b
D2_HATCH_BR_4   equ     00010000b
D2_HATCH_BR_5   equ     00100000b
D2_HATCH_BR_6   equ     01000000b
D2_HATCH_BR_7   equ     10000000b

CR_HATCH_BR_0   equ     00001000b       ;+ hatched brush colors
CR_HATCH_BR_1   equ     00001000b
CR_HATCH_BR_2   equ     00001000b
CR_HATCH_BR_3   equ     00001000b
CR_HATCH_BR_4   equ     11111111b
CR_HATCH_BR_5   equ     00001000b
CR_HATCH_BR_6   equ     00001000b
CR_HATCH_BR_7   equ     00001000b

DC_HATCH_BR_0   equ     10000001b       ;X hatched brush colors
DC_HATCH_BR_1   equ     01000010b
DC_HATCH_BR_2   equ     00100100b
DC_HATCH_BR_3   equ     00011000b
DC_HATCH_BR_4   equ     00011000b
DC_HATCH_BR_5   equ     00100100b
DC_HATCH_BR_6   equ     01000010b
DC_HATCH_BR_7   equ     10000001b


;-----------------------------------------------------------------------;
;       Line style definitions
;
;       Since the style update code in the line DDA checks for a sign,
;       the values chosen for distances, HYPOTENUSE, and MAX_STYLE_ERR
;       must not be bigger than 127+min(X_MAJOR_DIST,Y_MAJOR_DIST).  If
;       this condition is met, then the sign bit will always be cleared
;       on the first subtraction after every add-back.
;-----------------------------------------------------------------------;



HYPOTENUSE      =       78              ;Distance moving X and Y
Y_MAJOR_DIST    =       60              ;Distance moving Y only
X_MAJOR_DIST    =       50              ;Distance moving X only
Y_MINOR_DIST    =       HYPOTENUSE-X_MAJOR_DIST
X_MINOR_DIST    =       HYPOTENUSE-Y_MAJOR_DIST
MAX_STYLE_ERR   =       HYPOTENUSE*2    ;Max error before updating
                                        ;  rotating bit mask



;-----------------------------------------------------------------------;
;       The black/white threshold is used to determine the split
;       between black and white when summing an RGB Triplet
;-----------------------------------------------------------------------;


BW_THRESHOLD    equ     (3*0FFh)/2
page

sBegin  Data

globalW ScratchSel,0                    ;have a scratch selector
globalW ssb_mask,<not RC_SAVEBITMAP>    ;Mask for save screen bitmap bit
globalB enabled_flag,0                  ;Display is enabled if non-zero
globalW is_protected,WinFlags           ;not in protected mode

;       variables for AT&T DEB (Olivetti EGC) foreground/background
;       setting, and device type (mono/DEB/PVC) identification.

mode            db      0               ;temp mode save
forecolor       db      0               ;foreground color save
backcolor       db      0               ;background color save
devicetype      dw      0               ;device type flag -- flags DEB, PVC


;       Display mode on first entry to Windows:

oldmode         db      0               ;Video mode at boot time

sEnd    Data
page


createSeg _INIT,InitSeg,word,public,CODE
sBegin  InitSeg
assumes cs,InitSeg


SCREEN_W_BYTES  equ     SCAN_BYTES*1    ;Screen width in bytes
COLOR_FORMAT    equ     0101h


;-----------------------------------------------------------------------;
;       PhysDeviceSize is the number of bytes that the enable routine
;       is to copy into the passed PDevice block before calling the
;       physical_enable routine.  For this driver, the length is the
;       size of the bitmap structure.
;-----------------------------------------------------------------------;

PHYS_DEVICE_SIZE equ    size BITMAP



;-----------------------------------------------------------------------;
;       Allocate the physical device block for the Olivetti display card.
;       For this driver, physical devices will be in the same format
;       as a normal bitmap descriptor.  This is very convienient since
;       it simplifies the structures that the code must work with.
;
;       The bmWidthPlanes field will be set to zero to simplify some
;       of the three plane code.  By setting it to zero, it can be
;       added to a memory bitmap pointer without changing the pointer.
;       This allows the code to add this in regardless of the type of
;       the device.
;
;       The actual physical block will have some extra bytes stuffed on
;       the end (IntPhysDevice structure), but only the following is static
;-----------------------------------------------------------------------;



;       The following constants keep the parameter list to BITMAP within
;       view on an editing display 80 chars wide.

SCRSEL          equ     ScreenSelector
P               equ      COLOR_FORMAT AND 000FFh        ;# color planes
B               equ     (COLOR_FORMAT AND 0FF00h) SHR 8 ;# bits per pixel
H               equ     SCREEN_HEIGHT                   ;new display height
W               equ     SCREEN_WIDTH                    ;display width, pels
WB              equ     SCREEN_W_BYTES                  ;display width, bytes

physical_device BITMAP <SCRSEL,W,H,WB,P,B,0B8000000H,0,0,0,0,0,0,0>




;       The GDIInfo data Structure.  The specifics of the Display
;       card are passed to GDI via this structure.


info_table_base label byte


	dw	30Ah			;Version = 3.10
        errnz   dpVersion

        dw      DT_RASDISPLAY           ;Device classification
        errnz   dpTechnology-dpVersion-2

        dw      215                     ;Horizontal size in millimeters
        errnz   dpHorzSize-dpTechnology-2

        dw      161                     ;Vertical size in millimeters
        errnz   dpVertSize-dpHorzSize-2

        dw      SCREEN_WIDTH            ;Horizontal width in pixels
        errnz   dpHorzRes-dpVertSize-2

        dw      SCREEN_HEIGHT           ;Vertical width in pixels
        errnz   dpVertRes-dpHorzRes-2

        dw      1                       ;Number of bits per pixel
        errnz   dpBitsPixel-dpVertRes-2

        dw      1                       ;Number of planes
        errnz   dpPlanes-dpBitsPixel-2

        dw      65+6+6                  ;Number of brushes the device has
        errnz   dpNumBrushes-dpPlanes-2 ;  (Show lots of brushes)

        dw      10                      ;Number of pens the device has
        errnz   dpNumPens-dpNumBrushes-2;  (2 colors * 5 styles)

        dw      0                       ;Reserved

        dw      0                       ;Number of fonts the device has
        errnz   dpNumFonts-dpNumPens-4

        dw      2                       ;Number of colors in color table
        errnz   dpNumColors-dpNumFonts-2

        dw      size int_phys_device    ;Size required for device descriptor
        errnz   dpDEVICEsize-dpNumColors-2

        dw      CC_NONE                 ;Curves capabilities
        errnz   dpCurves-dpDEVICEsize-2

        dw      LC_POLYLINE+LC_STYLED   ;Line capabilities
        errnz   dpLines-dpCurves-2

        dw      PC_SCANLINE             ;Polygonal capabilities
        errnz   dpPolygonals-dpLines-2

        dw      TC_CP_STROKE+TC_RA_ABLE ;Text capabilities
        errnz   dpText-dpPolygonals-2

        dw      CP_NONE                 ;Clipping capabilities
        errnz   dpClip-dpText-2

                                        ;BitBlt capabilities
        dw      RC_BITBLT+RC_BITMAP64+RC_GDI20_OUTPUT+RC_DI_BITMAP+RC_DIBTODEV
        errnz   dpRaster-dpClip-2

        dw      X_MAJOR_DIST            ;Distance moving X only
        errnz   dpAspectX-dpRaster-2

        dw      Y_MAJOR_DIST            ;Distance moving Y only
        errnz   dpAspectY-dpAspectX-2

        dw      HYPOTENUSE              ;Distance moving X and Y
        errnz   dpAspectXY-dpAspectY-2

        dw      MAX_STYLE_ERR           ;Length of segment for line styles
        errnz   dpStyleLen-dpAspectXY-2


        errnz   dpMLoWin-dpStyleLen-2   ;Metric  Lo res WinX,WinY,VptX,VptY
        dw      2150                    ;  HorzSize * 10
        dw      1613                    ;  VertSize * 10
        dw      640                     ;  HorizRes
        dw      -400                    ;  -VertRes


        errnz   dpMHiWin-dpMLoWin-8     ;Metric  Hi res WinX,WinY,VptX,VptY
        dw      21500                   ;  HorzSize * 100
        dw      16125                   ;  VertSize * 100
        dw      640                     ;  HorizRes
        dw      -400                    ;  -VertRes


        errnz   dpELoWin-dpMHiWin-8     ;English Lo res WinX,WinY,VptX,VptY
        dw      5375                    ;  HorzSize * 1000 scaled (/40)
        dw      3225                    ;  VertSize * 1000 scaled (/50)
        dw      4064                    ;  HorizRes * 254  scaled (/40)
        dw      -2032                   ;  -VertRes * 254 scaled (/50)


        errnz   dpEHiWin-dpELoWin-8     ;English Hi res WinX,WinY,VptX,VptY
        dw      26875                   ;  HorzSize * 10000 scaled (/80)
        dw      16125                   ;  VertSize * 10000 scaled (/100)
        dw      2032                    ;  HorizRes * 254 scaled (/80)
        dw      -1016                   ;  -VertRes * 254 scaled (/100)


        errnz   dpTwpWin-dpEHiWin-8     ;Twips          WinX,WinY,VptX,VptY
        dw      9675                    ;  HorzSize * 14400 scaled (/320)
        dw      23220                   ;  VertSize * 14400 scaled (/100)
        dw      508                     ;  HorizRes * 254 scaled (/320)
        dw      -1016                   ;  -VertRes * 254   scaled (/100)


        dw      96                      ;Logical Pixels/inch in X
        errnz   dpLogPixelsX-dpTwpWin-8

        dw      72                      ;Logical Pixels/inch in Y
        errnz   dpLogPixelsY-dpLogPixelsX-2

        dw      DC_IgnoreDFNP           ;dpDCManage
        errnz   dpDCManage-dpLogPixelsY-2

        dw      0                       ;Reserved fields
        dw      0
        dw      0
        dw      0
        dw      0
	dw	0
	dw	0
	dw	0

        errnz   <(offset $)-(offset info_table_base)-(size GDIINFO)> 
page

;       Constants and macro for changing the screen mode of the display

SET_MODE        equ     0

video_io        macro   func,arg
        mov     ah,func
        ifnb    <arg>
                mov     al,arg
        endif
        int     10h
endm
page

;---------------------------Public-Routine------------------------------;
; physical_enable
;
;   Olivetti 640x400 monochrome graphics mode is enabled.  Foreground
;   and background colors are handled for the DEB, and foreground
;   and background colors are set to 'normal' mode if the PVC is
;   installed.
;
; Entry:
;       ES:DI --> ipd_format in our pDevice
;       DS: = Data
; Returns:
;       AX = non-zero to show success
; Error Returns:
;       AX = 0
; Registers Preserved:
;       BP
; Registers Destroyed:
;       AX,BX,CX,DX,SI,DI,ES,DS,FLAGS
; Calls:
;       INT 10h
; History:
;       Tue 15-Sep-1987 15:00:00 -by-  Peter Belew [peterbel], code by
;       Bill Hall -- Changed to detect PVC, and set normal mode (white
;       on black) if it's installed.
;
;       Thu 26-Feb-1987 13:45:58 -by-  Walt Moore [waltm]
;       Created.
;-----------------------------------------------------------------------;


        assumes ds,Data
        assumes es,nothing

physical_enable proc near

;       AT&T code for setting mode 64, and also setting the foreground
;       and background colors if a DEB and DEB driver is installed.
;       (From Bill Hall's version).
;       15 Sep 87: updated to handle Olivetti PVC.

;----------------------------------------------------------------------------;
; allocate the scratch selector here                                         ;
;----------------------------------------------------------------------------;

        push    es
        xor     ax,ax
        cCall   AllocSelector,<ax>      ; get a free selector
        pop     es
        mov     ScratchSel,ax           ; save it

;-----------------------------------------------------------------------------;
        mov     al,[oldmode]            ; get mode saved in InitSystem
        stosb                           ; save in structure

; set up the display

        cmp     [devicetype],DEB_HARDWARE+DEB_DRIVER    ; both must be present
        jne     indset                  ; not found, so set indigenous board
        mov     ax,0042h                ; set DEB to 16 color mode
        mov     [mode],al               ; save the mode for later
        int     10h
        mov     ax,0b00h                ; set foreground/background colors
        mov     bh,0                    ; set palette position 0
        mov     bl,[forecolor]
        int     10h
        mov     ax,0b00h
        mov     bh,8                    ; set palette position 8
        mov     bl,[backcolor]
        int     10h
        jmp short checkmode

indset:
        test    [devicetype],PVC_POSMON ; PVC with Positive Monitor?
        jz      noPVC

        mov     dx,03deh                ; enable write to port 3dfh
        mov     al,80h                  ; bit 7 does the enable
        out     dx,al
        jmp     $+2                     ; for 286 settling
        inc     dx                      ; point to 3dfh
        mov     al,1                    ; bit 0 sets PVC to black background
        out     dx,al
        jmp     $+2
        dec     dx                      ; now disable write to 3dfh
        mov     al,00h                  ; bit 7 set to zero disables the port
        out     dx,al

noPVC:
        mov     ax,0040h                ; set up 400 line monochrome
        mov     [mode],al
        int     10h
        mov     ax,0b00h                ; set palette position 0
        mov     bh,0
        mov     bl,[backcolor]
        int     10h

checkmode:
        push    es                      ; check the mode.  Again save es:di
        push    di
        mov     ah,0fh
        int     10h
        pop     di
        pop     es
        xor     bx,bx
        cmp     al,[mode]
        jne     init1
        not     bx
        mov     enabled_flag,bl         ;Show enabled
init1:
        mov     ax,bx
        push    ax                      ;save return value
;----------------------------------------------------------------------------;
; at this point notify kernel that driver is cable of doing a save/restore   ;
; of its state registers and kernel should stop I/O trapping.                ;
; Do this only if we are in protected mode.                                  ;
;----------------------------------------------------------------------------;

        test    is_protected,1          ;will be set if in protected mode
        jz      phys_enable_ok          ;not in protectde mode
        mov     ax,STOP_IO_TRAP
        int     2fh

phys_enable_ok:
;----------------------------------------------------------------------------;
        pop     ax                      ;get back return value
        ret

physical_enable endp
page
;---------------------------Public-Routine------------------------------;
; physical_disable
;
;   Olivetti 640x400 graphics mode is exited.  The text mode of the
;   controller is restored.
;   If the Olivetti PVC is installed, 'positive video' is enabled.
;
; Entry:
;       DS:SI --> int_phys_device
;       ES:    =  Data
; Returns:
;       AX = non-zero to show success
; Error Returns:
;       None
; Registers Preserved:
;       BP
; Registers Destroyed:
;       AX,BX,CX,DX,SI,DI,ES,DS,FLAGS
; Calls:
;       INT 10h
; History:
;       Tue 15-Sep-1987 15:00:00 -by-  Peter Belew [peterbel], code by
;       Bill Hall -- Changed to restore PVC positive mode
;
;       Tue 18-Aug-1987 18:09:00 -by-  Walt Moore [waltm]
;       Added enabled_flag
;
;       Thu 26-Feb-1987 13:45:58 -by-  Walt Moore [waltm]
;       Created.
;-----------------------------------------------------------------------;


;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

        assumes ds,nothing
        assumes es,Data

physical_disable proc near

        test    [devicetype],PVC_POSMON ; Positive Video Controller?
        jz      NormalDisable

        mov     dx,03deh                ; Yes, restore Positive Video
        mov     al,80h                  ; (Black text on white background)
        out     dx,al
        jmp     $+2
        inc     dx                      ; port DF
        mov     al,0
        out     dx,al
        jmp     $+2
        dec     dx                      ; port DE
        mov     al,00h
        out     dx,al

NormalDisable:

        mov     al,[si].ipd_format
        video_io SET_MODE               ;restore original mode
        mov     ax,1
        mov     enabled_flag,ah         ;Show disabled
;----------------------------------------------------------------------------;
; at this point as the kernel to do the io trapping again, provided we are in;
; protected mode.                                                            ;
;----------------------------------------------------------------------------;

        test    is_protected,1          ;will be set if we are in prot mode
        jz      phys_disable_ret        ;we are in real mode
        mov     ax,START_IO_TRAP
        int     2fh                     ;start i/o trapping
phys_disable_ret:
;----------------------------------------------------------------------------;
        mov     ax,1                    ;show success
        ret

physical_disable endp
page

; ====================================================================
; Color initialization code from AT&T monochrome driver by Bill Hall.
; (note use of variables set here in physical_enable).
;
; This stuff looks for something in win.ini under the name given by the
; variable 'Display' below.  If nothing is there, it writes out default
; value for foreground and backgrond colors.
; Otherwise it reads win.ini and records the foreground and background
; colors given by the user.  These are used by the enable routine above.
; If the deb is being used as a monochrome driver, then the user can
; select foreground and background colors using win.ini.
; If the display is monochrome, then the user can select a background
; color with win.ini
; Of course, all this stuff is useless if the user do (subjunctive mood)
; not have a color monitor.


Nullstr db      0                       ; null string
Display db      'MonoDisp400',0         ; app name
DEBdriver db    '\DEBDRIVE',0           ; driver name
fcolor  db      'foreground',0          ; keynames
bcolor  db      'background',0

DEFSIZE = $ - fcolor + 1                ; size of save variable on stack

fcolordef db    '0',0                   ; default values
bcolordef db    '7',0



        assumes ds,Data
        assumes es,nothing

cProc   dev_initialization,<NEAR,PUBLIC>, <si,di>

        localV  keystrings,DEFSIZE

cBegin

; try to find the DEB

        mov     ax,03d00h               ; open DEB driver
        mov     dx,InitSegOFFSET DEBdriver
        push    ds
        push    cs                      ; set [DS] = [CS]
        pop     ds
        assumes ds,InitSeg
        int     21h
        pop     ds
        assumes ds,Data
        jc      DebHardwareCheck        ; failed to find driver, but
                                        ; check hardware anyway.
        push    ax              ; save handle
        mov     bx,ax           ; now get device IOCTL data word
        mov     ax,4400h        ; IOCTL read
        int     21h             ; DX contains IOCTL word
        pop     bx              ; get handle back
        mov     ah,3eh          ; close function
        int     21h
        test    dl,80h          ; bit 7 of data word is 1 if this is device
        jz      DebHardwareCheck
        or      [devicetype],DEB_DRIVER ; found driver,

; see if DEB board physically present

DebHardwareCheck:

        mov     al,1                    ; targets DEB mode control reg
        mov     dx,03ddh
        out     dx,al
        mov     al,0                    ; clear DEB mode control register bit 6
        mov     dx,03dfh
        out     dx,al
        mov     dx,03dah                ; get IND status register into AL
        in      al,dx
        test    al,01000000b            ; test bit 6
        jnz     TestPVC
        or      [devicetype],DEB_HARDWARE       ; flag DEB hardware installed
        jmp     ExistInitData

TestPVC:                        ; There is no DEB H'Ware or S'Ware installed
        mov     dx,03dfh        ; begin elaborate check for PVC,
        in      al,dx           ;   success noted ONLY if positive monitor
        jmp     $+2             ; (delay)
        in      al,dx           ; these two 'ins' clear some bits
        jmp     $+2             ; (delay)
        cmp     al,0f0h         ; No positive monitor if not f0h
        jne     ExistInitData
        xor     al,al           ; Do the next check
        out     dx,al
        jmp     $+2             ; (delay)
        in      al,dx
        cmp     al,0f1h         ; No positive monitor if not f1h
        jne     ExistInitData
        in      al,dx           ; Last check
        cmp     al,0f0h         ; Positive monitor if f0h
        jne     ExistInitData
        or      [devicetype],PVC_POSMON

ExistInitData:                  ; see if anything in win.ini for FG/BG colors
        mov     ax,DEFSIZE
        mov     bx,InitSegOFFSET Display
        mov     cx,InitSegOFFSET Nullstr
        lea     dx,keystrings
        mov     si,0
        farPtr  PIFPTR,cs,bx
        farPtr  KEYPTR,si,si
        farPtr  DEFPTR,cs,cx
        farPtr  RETPTR,ss,dx
        cCall   GetProfileString, <PIFPTR, KEYPTR, DEFPTR, RETPTR, ax>
        or      ax,ax           ; if nothing there, ax = 0
        jnz     ReadWinIni

;       There was no foreground/background info. in WIN.INI, so...
;       Write WIN.INI string for foreground color
        mov     bx,InitSegOFFSET Display   ; add defaults
        mov     cx,InitSegOFFSET fcolor
        mov     dx,InitSegOFFSET fcolordef
        farPtr  PIFPTR,cs,bx
        farPtr  KEYPTR,cs,cx
        farPtr  VALPTR,cs,dx
        cCall   WriteProfileString,<PIFPTR,KEYPTR,VALPTR>

;       Write WIN.INI string for background color
        mov     bx,InitSegOFFSET Display
        mov     cx,InitSegOFFSET bcolor
        mov     dx,InitSegOFFSET bcolordef
        farPtr  PIFPTR,cs,bx
        farPtr  KEYPTR,cs,cx
        farPtr  VALPTR,cs,dx
        cCall   WriteProfileString,<PIFPTR,KEYPTR,VALPTR>

        mov     [forecolor],0
        mov     [backcolor],7
        jmp     ExitInitData


;       we have a DEB board, so get the colors

ReadWinIni:
        cmp     [devicetype],DEB_DRIVER+DEB_HARDWARE    ;; PVC enhancement
        jne     nodeb                                   ;; PVC enhancement

        xor     ax,ax                                   ;; PVC enhancement
        mov     bx,InitSegOFFSET Display
        mov     si,InitSegOFFSET fcolor ; get foreground color from win.ini
        farPtr  PIFPTR,cs,bx
        farPtr  KEYPTR,cs,si
        cCall   GetProfileInt, <PIFPTR, KEYPTR, ax>
        cmp     ax,16                   ; value cannot be too big
        jc      goodforegnd
        xor     ax,ax                   ; default palette position 0 value
goodforegnd:
        mov     [forecolor],al          ; save this color value

        mov     ax,7
        mov     bx,InitSegOFFSET Display
        mov     si,InitSegOFFSET bcolor ; inverted video for windows
        farPtr  PIFPTR,cs,bx
        farPtr  KEYPTR,cs,si
        cCall   GetProfileInt, <PIFPTR, KEYPTR, ax>
        cmp     ax,16
        jc      goodbackgnd
        mov     ax,7                    ; default palette position 8 value
goodbackgnd:
        cmp     [forecolor],al          ; see if the same.  can't have that
        jnz     OKcombo
        mov     al,[forecolor]
        not     al                      ; complement color
        and     al,0fh                  ; get rid of higher order bits
OKcombo:
        mov     [backcolor],al          ; save it
        jmp     short ExitInitData


;       no DEB so get IND  colors

nodeb:
        mov     ax,7
        mov     bx,InitSegOFFSET Display
        mov     si,InitSegOFFSET bcolor
        farPtr  PIFPTR,cs,bx
        farPtr  KEYPTR,cs,si
        cCall   GetProfileInt, <PIFPTR, KEYPTR, ax>
        or      ax,ax
        jz      nogood
        cmp     ax,16
        jb      OKcolor
nogood:
        mov     ax,7
OKcolor:
        mov     [backcolor],al          ; save it

ExitInitData:
        push    es                      ; don't trash es:di (DEB stuff)
        push    di
        mov     ah,0fh                  ; get current screen mode,
        int     10h
        pop     di
        pop     es
        mov     [oldmode],al            ; and save it.
        mov     ax,1

cEnd

Notice  db      'Olivetti/AT&T Monochrome driver for Windows 2.0'
        db      '(peterbel/whall)(15 sep 87)'

sEnd    InitSeg
page


COLOR_TBL_SIZE  equ     2               ;8 entries in the table

createSeg _BLUEMOON,BlueMoonSeg,word,public,CODE
sBegin  BlueMoonSeg

BlueMoonSeg_color_table label   dword

;               dd      xxbbggrr
                dd      00000000h       ;Black
                dd      00FFFFFFh       ;White

sEnd    BlueMoonSeg
page

;-----------------------------------------------------------------------;
;       Allocate and define the Interlace Adjust Table and Y Shift Count.
;
;       The Interlace Adjust table is used for determining the interlace
;       value based on the low order two bits of the Y address.  Since the
;       IBM Color card is only interlaced based on the low order bit, the
;       first two words will be duplicated in the second two words.
;
;       The Y Shift Count is used in the same operation.  It indicates
;       how much to shift the Y coordinate right to adjust for the
;       interlace stuff.
;-----------------------------------------------------------------------;

Y_SHIFT_COUNT   equ     2               ;divide by four
INTERLACE_WRAP  equ     8000h+SCREEN_W_BYTES


;       The odd row increment is the value used when incrementing from
;       an odd scan line to an even scan line, with an increasing Y.
;
;       The even row increment is the value used when incrementing from
;       an even scan line to an odd scan line, with an increasing Y.
;
;       The even-odd toggle value is the XOR mask used to toggle the
;       odd row increment to the next even row for an increasing Y.

EVEN_SCAN_INC           equ     02000h
ODD_SCAN_INC            equ     02000h
TOGGLE_EVEN_ODD         equ     00000h


;       The next constant is needed by fixed-pitch ExtTextOut.

SCAN_INC_PLUS_WRAP      equ     EVEN_SCAN_INC + INTERLACE_WRAP

int_adj macro   segname,logname,isdefined
ifdif <isdefined>,<defined>
createSeg segname,logname,word,public,CODE
endif
sBegin  logname
ifidn <logname>,<Code>
public interlace_adjust
interlace_adjust label  word
else
public logname&_interlace_adjust
logname&_interlace_adjust label  word
endif
        dw      0                       ;Even row
        dw      2000h                   ;Odd row
        dw      4000h                   ;Even row
        dw      6000h                   ;Odd row
sEnd    logname
        endm

        int_adj _TEXT,Code,<defined>
        int_adj _BLUEMOON,BlueMoonSeg,<defined>
        int_adj _LINES,LineSeg,<not defined>
        int_adj _SCANLINE,ScanlineSeg,<not defined>
        int_adj _PIXEL,PixelSeg,<not defined>
        int_adj _DIMAPS,DIMapSeg,<not defined>


;;end   InitSystem
end

