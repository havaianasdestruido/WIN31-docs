;******************************************************************************
; NAME: XEQU.INC
;
; DESCRIPTION:
;
;    Equates/Constants used by the Windows 3 Expressway display driver.
;
; CREATION DATE: 1/1/90
;
; CHANGE HISTORY:
;
;    <D31>    21/5/90  PRH  Added ifNdef for the VDD
;    <P136<   10/7/90  RJN  Change Start_Critical macro to check hardware
;                           state instead of flag set by VDD
;    <wet01>  91-06-04 WET  Added equates for use with ChkAllMono().
;    <B010<   20/6/91  PRH  Add new pixel op for ROPs 0 and 256 (solid 'brush')
;    <B011<   16/7/91  PRH  Add definition of a Bold font and text mixes
;    <KJE01>  09/16/91 KJE  Added const(s) for defining XGA resolution modes.
;    <B0012>  11/19/91 TGP  Added REBUILD24DIBTABLE equate used to signal
;                           rebuild of 24 bit DIB colortable
;
;    <KJE04>  05Sep91  KJE  Added new constants for resolution and color
;                           support indicators used within the XGA Device
;                           Driver.
;
;******************************************************************************

;=======================================
;= Global equates ======================
;=======================================
ifNdef In_Vdd_Code                     ; <D31>Vdd Will Supply These Defs Too
TRUE                    equ     1      ; <D31>
FALSE                   equ     0      ; <D31>
endif                                  ; <D31>


PCBITMAP                equ     0       ; Bitmap struc has this if its in the PC




;=======================================
;= Build Windows2 or Windows3 driver ===
;=======================================
WIN3                    equ     TRUE


;=======================================
;= Hardware values =====================
;=======================================
max_height              equ     1000h           ;max hardware height
max_width               equ     1000h           ;max hardware width

native_mode             equ     04h             ;<P136< op mode equate to a/f
vga_mode                equ     01h             ;op mode equate to vga
motorola_io             equ     80h             ;motorola io in op_mode

xor_mix                 equ     06h             ;mixes
overpaint_mix           equ     03h             ;
leave_alone_mix         equ     05h             ;
or_mix                  equ     07h             ;
text_opaque_mix         equ     0303h           ;<B011< Opaque text mixes
text_transp_mix         equ     0503h           ;<B011< Transparent text mixes

inhibit                 equ     04h             ;colour compare function
ccmp_equal              equ     06h             ;inhibit when not equal

scissor_disable         equ     00h             ;pixop_mask - disable scissor
boundary_enabled        equ     40h             ;pixop_mask - boundary enabled
non_rect_scissor        equ     80h             ;pixop_mask - map enabled
last_pel_null           equ     20h             ;pixop_mask - last pel null
last_pel_drawn          equ     00h             ;pixop_mask - last pel drawn

pi_busy                 equ     80h             ;use with pi_control
suspend_pi              equ     08h             ;suspend operation
resume_pi               equ     00h             ;resume operation
pi_suspended            equ     10h             ;operation suspended

motorola                equ     08h             ;motorola format bit
one_bit_per_pixel       equ     00h             ;1 bit per pixel
four_bits_per_pixel     equ     02h             ;4 bits per pixel
eight_bits_per_pixel    equ     03h             ;8 bits per pixel

bitmap_type             equ     motorola        ;type of bitmap supported for
                                                ; other than 1 bpp
                                                ; change to 0 if Intel required

oct_dx_bit              equ     4               ;dx bit for octant field
oct_dy_bit              equ     2               ;dy bit for octant field
oct_dz_bit              equ     1               ;dz bit for octant field

sprite_hwvis            equ     0100h+sprite_control    ;sprite visible
sprite_hwinvis          equ     0000h+sprite_control    ;sprite invisible
sprite_transparent      equ     0AAh                    ; transparent byte

palette_rbgx            equ     0400h+palette_sequence  ; palette order RBGX
palette_rgb             equ     0000h+palette_sequence  ; palette order RGB

lpn                     equ     20h     ;last pel null for hardware

crtc_granularity        equ     6       ;units of 64 data bits


;======================================
;= Map equates ========================
;======================================
maskmap                 equ     00h
mapa                    equ     01h
mapb                    equ     02h
mapc                    equ     03h


;======================================
;= Memory mapped hardware registers ===
;======================================
memmap          struc
page_dir_base_addr      dd      ?       ; 00h
current_virtual_addr    dd      ?       ; 04h
                        db      ?
External_Poll           db      ?       ; 09h
                        dw      ?
state_a                 db      ?       ; 0Ch
state_b                 db      ?       ; 0Dh
                        dw      ?
                        db      ?
pi_control              db      ?       ; 11h
pi_map_index            dw      ?       ; 12h
pi_map_base_ptr         dd      ?       ; 14h
pi_map_width            dw      ?       ; 18h
pi_map_height           dw      ?       ; 1ah
pi_map_format           db      ?       ; 1ch
                        db      ?
                        dw      ?
bres_error              dw      ?       ; 20h
                        dw      ?
bres_k1                 dw      ?       ; 24h
                        dw      ?
bres_k2                 dw      ?       ; 28h
                        dw      ?
dir_steps               dd      ?       ; 2ch
                        dd      ?
                        dd      ?
                        dd      ?
                        dd      ?
                        dd      ?
                        dd      ?
mix                     dw      ?       ; 48h
colour_comp_fun         db      ?       ; 4ah
                        db      ?
colour_comp_colour      dw      ?       ; 4ch
                        dw      ?
plane_mask              dw      ?       ; 50h
                        dw      ?
carry_chain_mask        dw      ?       ; 54h
                        dw      ?
fg_colour               dw      ?       ; 58h
                        dw      ?
bg_colour               dw      ?       ; 5ch
                        dw      ?
dim1                    dw      ?       ; 60h
dim2                    dw      ?       ; 62h
                        dd      ?
                        dd      ?
mask_org                dd      ?       ; 6ch
src_map                 dd      ?       ; 70h
patt_map                dd      ?       ; 74h
dest_map                dd      ?       ; 78h
pixel_op                dd      ?       ; 7ch
memmap          ends


;======================================
;= Index register assignments =========
;======================================
mem_config              equ     00h

horiz_total             equ     10h
horiz_display_end       equ     12h
horiz_blank_start       equ     14h
horiz_blank_end         equ     16h
horiz_sync_start        equ     18h
horiz_sync_end1         equ     1Ah
horiz_sync_end2         equ     1Ch
horiz_skew              equ     1Eh

vert_total_lo           equ     20h
vert_total_hi           equ     21h
vert_display_end_lo     equ     22h
vert_display_end_hi     equ     23h
vert_blank_start_lo     equ     24h
vert_blank_start_hi     equ     25h
vert_blank_end_lo       equ     26h
vert_blank_end_hi       equ     27h
vert_sync_start_lo      equ     28h
vert_sync_start_hi      equ     29h
vert_sync_end           equ     2ah
vert_line_comp_lo       equ     2ch
vert_line_comp_hi       equ     2dh

horiz_sprite_start_lo   equ     30h
horiz_sprite_start_hi   equ     31h
horiz_sprite_preset     equ     32h
vert_sprite_start_lo    equ     33h
vert_sprite_start_hi    equ     34h
vert_sprite_preset      equ     35h
sprite_control          equ     36h

sprite_colour_0_red     equ     38h
sprite_colour_0_green   equ     39h
sprite_colour_0_blue    equ     3Ah
sprite_colour_1_red     equ     3Bh
sprite_colour_1_green   equ     3Ch
sprite_colour_1_blue    equ     3Dh

start_addr_lo           equ     40h
start_addr_mi           equ     41h
start_addr_hi           equ     42h
buffer_pitch_lo         equ     43h
buffer_pitch_hi         equ     44h

disp_mode1              equ     50h
disp_mode2              equ     51h
monitor_id              equ     52h
system_id               equ     53h
clock_sel               equ     54h
border_colour           equ     55h

sprite_index_lo         equ     60h
sprite_index_write_hi   equ     61h
sprite_index_read_hi    equ     63h
palette_index_lo        equ     60h
palette_index_write_hi  equ     61h
palette_index_read_hi   equ     63h
palette_mask            equ     64h
palette_data            equ     65h
palette_sequence        equ     66h
palette_red             equ     67h
palette_green           equ     68h
palette_blue            equ     69h
sprite_data             equ     6ah
sprite_save_restore     equ     6bh


;======================================
;= I/O mapped hardware registers ======
;======================================
iomap           struc
op_mode                 db      ?       ; 00h
pc_vram_window_ctl      db      ?       ; 01h
                        db      ?       ; 02h
                        db      ?       ; 03h
int_enable              db      ?       ; 04h
int_status              db      ?       ; 05h
virt_mem_ctrl           db      ?       ; 06h
virt_mem_int_stat       db      ?       ; 07h
pc_vram_indx            db      ?       ; 08h
mem_access_mode         db      ?       ; 09h
index                   db      ?       ; 0ah
                        db      ?       ; 0bh
dataio                  db      ?       ; 0ch
                        db      ?       ; 0dh
                        db      ?       ; 0eh
                        db      ?       ; 0fh
iomap           ends


;======================================
;= Palette equates ====================
;======================================
GREYSCALE               equ  0


;======================================
;= Text equates =======================
;======================================

SYSTEMFONTFLAG          equ 'S'
NOTPRESENT              equ  0


;======================================
;= Output Equates =====================
;======================================

DONTCLIP                equ  0FFh       ;The "don't clip" flag for outlines
NULLPEN                 equ  5          ;Pen style = null
PIXOP_LINEDRAW          equ  05018020h  ;Pixel op code to draw a line (oct = 0)
GUARD_BAND              equ  0FFEh      ;Max guard band value
MINUS_ONE               equ  -1         ;-1
TWOK_PLUS_ONE           equ  0801h      ;2k + 1
INTERP_LOW              equ  -1535      ; - ( 1.5k - 1 )
INTERP_HIGH             equ  2560       ; 2.5k


;======================================
;= Bitblt equates =====================
;======================================

MAPATOMAPA              equ  0110000h   ;Src & dst = mapa in pixop register

PIXOP_BLIT              equ  0A8008000h ;Pixel op code to blit ( oct=0, no maps)
BKORWH_BLIT             equ  008008000h ;<B010< ROP0/256 Pixel op (solid blit)
NONBUFFERED             equ  0          ; Offset of buffered/non-buffered data
BUFFERED                equ  2

BANDDOWN                equ  0          ;Defns for sVertBandDirection
BANDUP                  equ  1
BANDLEFT                equ  0          ;Defns for sHorzBandDirection
BANDRIGHT               equ  1

REBUILD24DIBTABLE       equ  4          ; <B0012< if set then rebuild 24DIBColorTable
NOMEMSTRBLT             equ  2          ; if set translate as usual
BITBLTACCELERATE        equ  1          ; if set use tanslate tables in blts


;======================================
;= Brush ==============================
;======================================
PDIMENSION          equ     8           ; pattern block dimension
PSIZE               equ     64          ; number of bytes in pattern block
BRUSHSIZE           equ     07          ; size of brush -1


;======================================
;= Others =============================
;======================================

DEFAULT_CARRY_CHAIN     equ  07h


;======================================
;= Structures =========================
;======================================

FIVECOORDS      struc
coord1                  dd      0
coord2                  dd      0
coord3                  dd      0
coord4                  dd      0
coord5                  dd      0
FIVECOORDS      ends


DOUBLEWORD      struc
low_word                dw      0
high_word               dw      0
DOUBLEWORD      ends

HALFWORD        struc
low_byte                db      0
high_byte               db      0
HALFWORD        ends

MIXSTRUCT       struc
foreground              db      0
background              db      0
MIXSTRUCT       ends

;==============================================================================
;= Used w/ ChkAllMono(), see XBITBLT.ASM
;==============================================================================
OUTALLMONO      equ     0001h           ; <wet01> All mono operation
OUTNOTALLMONO   equ     0000h           ; <wet01> NOT All mono operation

;==============================================================================
;= Defines for setting Resolution & Number of Color (BPP - Bits Per Pel)
;= Mode of the XGA Display.
;==============================================================================
RES_640x480x256         equ     0   ;<KJE04> 640 x 480 Res w/256 colors
RES_640x480x65536       equ     1   ;<KJE04> 640 x 480 Res w/65536 colors

RES_1024x768x4          equ     2   ;<KJE04> 1024 x 768 Res w/4 colors
RES_1024x768x16         equ     3   ;<KJE04> 1024 x 768 Res w/16 colors
RES_1024x768x256        equ     4   ;<KJE04> 1024 x 768 Res w/256 colors

;==============================================================================
;= Define Windows Resource base numbers for Resource ID values used to load
;= the XGA device driver resources.
;==============================================================================
LOW_RES_RESOURCE_BASE    equ     2000

;==============================================================================
;= Values that will be used to set the flag to determine which resource the
;= user wants to load.
;==============================================================================
LOW_RESOLUTION_RESOURCES equ     1
HI_RESOLUTION_RESOURCES  equ     2
