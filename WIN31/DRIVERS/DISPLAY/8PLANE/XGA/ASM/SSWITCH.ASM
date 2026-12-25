;******************************************************************************
;
; NAME:  SSWITCH.ASM
;
; CREATED: 16-Sep-1987
; AUTHOR:  Bob Grudem [bobgru]
;
; Copyright (c) 1984-1987 Microsoft Corporation
; Copyright (c) 1990 IBM Corporation
;
; CHANGE HISTORY:
;
;   Modified for the 8514:  Fredric J. Einstein [fredei]
;   Modified for Eway:      MW Cooper 17/05/90
;   <D33<   01/06/90  PRH  Save/restore 32-bit regs at Windows entry and exit
;   <MWC<   18/06/90  MWC  Critical Section Flag Manipulation Added
;   <P124<  04/07/90  GT   Fix /s bug with 'FVBITS.EXE': why does this fix it?
;   <KJE01> 08/12/91  KJE  Fixed Palette/Sprite corruption on OS/2 screen switch
;   <KJE02> 09/18/91  KJE  Added Multi-Res support in one XGA Driver.
;   <     > 09/26/91  MOH  Removed int 3                            .
;
;   <KJE04> 12Dec91 Added resolution preferred checking for 4 Bits Per Pel
;                   mode on a 1024x768 resolution display with 0.5 meg VRAM.
;                   This is needed for the inplementation of loading a
;                   different color table for the 4BPP mode to avoid massive
;                   flickering with dithered colors.
;
;   <KJE05> 12Dec91 Added preference loading of XGA resources.
;
;******************************************************************************
page 55, 132
.286c

.xlist
include cmacros.inc
include xdata.inc
include xgdidefs.inc
include xequ.inc
include xmac.inc
include oemres.inc                      ; <KJE02>
.list

externFP ScreenSwitchEnable             ; Imported from KEYBOARD.DRV
externFP GetModuleHandle
externFP GetProcAddress
externFP AllocCSToDSAlias               ; Imported from KERNEL
externFP AllocSelector
externFP CrtcInit                       ; in HwCrtc.Asm
externFP ClearScreen                    ; in HwSetUp.Asm
externFP SetPalette                     ; in TBINIT.ASM
externFP ReadPalette                    ; in TBINIT.ASM
externW  TempSelector                   ; defined in DATA.ASM and used in BITBLT

SCREEN_SWITCH_OUT equ   4001h           ; Moving 3xBox to background
SCREEN_SWITCH_IN  equ   4002h           ; Moving 3xBox to foreground
DOS_VERSION       equ   0310h           ; Earliest DOS we must support (03.10)
HOT_KEY_VERSION   equ   1000h           ; Version with hot key support (10.00)
INT_MULT          equ     2Fh           ; Multiplexed interrupt number

;*** DATA *********************************************************************
sBegin  Data

DOS_Version_Major     db ?      ; DOS Version number.
                                ;  <KJE01>

Sprite_Palette_Saved  db FALSE  ; Flag used to indicate if the sprite and palette
                                ;  information of the XGA environment has been saved.
                                ;  <KJE01>

SpriteBitImageSize Equ 256  ; Expressed In Double Words using 4 Bits per Pel for
                            ;  a 64 x 64 Pel Sprite Image (((64 * 64) / 4) / 4) = 256
                            ; <KJE01>

XGAEnvDataType Struc        ; XGA Environment Data Structure <KJE01>
   SpriteHStartLo     dw ?
   SpriteHStartHi     dw ?
   SpriteHPreset      dw ?
   SpriteVStartLo     dw ?
   SpriteVStartHi     dw ?
   SpriteVPreset      dw ?
   SpriteIndexLo      dw ?
   SpriteIndexHi      dw ?
   SpritePrefetch     dw ?
   PaletteRed         dw ?
   PaletteGreen       dw ?
   PaletteBlue        dw ?
XGAEnvDataType Ends

XGAEnvData DB SIZE XGAEnvDataType Dup(0) ;<KJE01>

SpriteDataType Struc ;<KJE01>
   BitImage  dd SpriteBitImageSize dup (?)
   HStartLo  db ?
   HStartHi  db ?
   HPreset   db ?
   VStartLo  db ?
   VStartHi  db ?
   VPreset   db ?
   Restore   db ?
SpriteDataType Ends

SpriteData DB SIZE SpriteDataType Dup (0) ;<KJE01>


pre_switch      label   word
                dw      pre_switch_to_background
                dw      pre_switch_to_foreground

switch_proc     label   word
                dw      switch_to_background
                dw      switch_to_foreground

post_switch     label   word
                dw      post_switch_to_background
                dw      post_switch_to_foreground

switch_control  db      0               ;Switch control flags
PREVENT_SWITCH  equ     10000000b       ;Don't allow switch (DOS 3.x, 4.x)
DO_SWITCHING    equ     01000000b       ;Have to do switching
INT_2F_HOOKED   equ     00000001b       ;Have hooked int 2Fh
DISABLE_HOT_KEY equ     00000010b       ;Set if keyboard disabling required

FLAGS_ON_STACK  equ     4               ;iret --> offset(0), seg(2), flags(4)
CARRY_FLAG      equ     00000001b

REPAINT_EXPORT_INDEX    equ     275
repaint_addr    dd      0
repaint_disable db      0h              ;ok to call user to repaint
user_string     db      'USER',0
repaint_pending db      0               ;repaint is pending.

sEnd    Data

;*** CODE *********************************************************************
sBegin  Code
assumes cs,Code

prev_int_2Fh    dd      0               ;Previous int 2Fh vector

.386
;==============================================================================
; FUNCTION: Save_XGA_Environment <KJE01>
;==============================================================================
assumes ds, Data
assumes es, Data

public Save_XGA_Environment

Save_XGA_Environment proc far

        ;**********************************************************************
        ; Save common XGA registers
        ;**********************************************************************
        mov     dx, [IoRegBase] ; Set up DX for proper XGA address.
        add     dx, index

        mov     al, horiz_sprite_start_lo
        out     dx, al          ; Set up the index
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.SpriteHStartLo, ax

        mov     al, horiz_sprite_start_hi
        out     dx, al          ; Set up the index
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.SpriteHStartHi, ax

        mov     al, horiz_sprite_preset
        out     dx, al          ; Set up the index
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.SpriteHPreset, ax

        mov     al, vert_sprite_start_lo
        out     dx, al          ; Set up the index
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.SpriteVStartLo, ax

        mov     al, vert_sprite_start_hi
        out     dx, al          ; Set up the index
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.SpriteVStartHi, ax

        mov     al, vert_sprite_preset
        out     dx, al          ; Set up the index
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.SpriteVPreset, ax

        mov     al, sprite_index_lo
        out     dx, al          ; Set up the index
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.SpriteIndexLo, ax

        mov     al, sprite_index_write_hi
        out     dx, al          ; Set up the index
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.SpriteIndexHi, ax

        mov     al, sprite_save_restore
        out     dx, al          ; Set up the index for prefetch
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.SpritePrefetch, ax

        mov     al, palette_red
        out     dx, al          ; Set up the index for red
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.PaletteRed, ax

        mov     al, palette_green ; point to the green
        out     dx, al          ; Set up the index for green
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.PaletteGreen, ax

        mov     al, palette_blue ; point to the blue
        out     dx, al          ; set up the index for blue
        in      ax, dx          ; Read the data byte
        mov     XGAEnvData.PaletteBlue, ax

        retf

Save_XGA_Environment endp

;==============================================================================
; FUNCTION: Restore_XGA_Environment <KJE01>
;==============================================================================
assumes ds, Data
assumes es, Data

public Restore_XGA_Environment

Restore_XGA_Environment proc far

        ;**********************************************************************
        ; Restore common XGA registers
        ;**********************************************************************
        mov     dx, [IoRegBase] ; Set up DX for proper XGA address.
        add     dx, index

        mov     ax, XGAEnvData.SpriteHStartLo
        out     dx, al

        mov     ax, XGAEnvData.SpriteHStartHi
        out     dx, al

        mov     ax, XGAEnvData.SpriteHPreset
        out     dx, al

        mov     ax, XGAEnvData.SpriteVStartLo
        out     dx, al

        mov     ax, XGAEnvData.SpriteVStartHi
        out     dx, al

        mov     ax, XGAEnvData.SpriteVPreset
        out     dx, al

        mov     ax, XGAEnvData.SpriteIndexLo
        out     dx, ax

        mov     ax, XGAEnvData.SpriteIndexHi
        out     dx, ax

        mov     ax, XGAEnvData.SpritePrefetch
        out     dx, ax

        mov     ax, XGAEnvData.PaletteRed
        out     dx, ax

        mov     ax, XGAEnvData.PaletteGreen
        out     dx, ax

        mov     ax, XGAEnvData.PaletteBlue
        out     dx, ax

        retf

Restore_XGA_Environment endp

;******************************************************************************
; Macro: read_it
;******************************************************************************
read_it macro dest,src
        mov        al, src                   ; Set XGA register to be loaded
        out        dx, al                    ; Assumes dx = XGA port index
        in         ax, dx                    ; Go getem that data!
        mov        byte ptr [edi].&dest, ah  ; Assumes di = SpriteData offset
        endm

;==============================================================================
; FUNCTION: Save_Sprite <KJE01>
;==============================================================================
assumes ds, Data
assumes es, Data

public Save_Sprite

Save_Sprite proc far

        pushf                           ; Push environment!
        pushad
        push    gs
        push    fs

        cCall   Save_XGA_Environment    ; Save the XGA Hardware Environment Registers.

        mov     ax, sprite_hwinvis      ; Set sprite to invisible.
        ioregwrite index, ax            ; Write it to index (This also sets up DX).

        mov     ax, 0062h               ; Set the Sprite Index Lo word address WITH
        ioregwrite index, ax            ;   PREFETCH!!! (Do not change!)

        mov     ax, 0063h               ; Set the Sprite Index Hi word address WITH
        ioregwrite index, ax            ;   PREFETCH!!! (Do not change!)

        mov     al, sprite_data         ; Set up for sprite data buffer reading.
        ioregwrite index, ax

        push    dx                      ; Save current port for use later.
        add     dx,  dataio-index       ; Set up to data port.

        mov     edi, offset SpriteData.BitImage
                                        ; Get address of sprite data buffer.

        mov     ecx, SpriteBitImageSize ; Set loop count.

        push    edi                     ; Move sprite data from XGA hardware into
        rep     insd                    ;   Sprite Data buffer.
        pop     edi

        pop     dx                      ; Restore index to DX
        ;**********************************************************************
        ; Load in the sprite register information and store it in the sprite
        ; data buffer.
        ;**********************************************************************
        read_it HStartLo, horiz_sprite_start_lo
        read_it HStartHi, horiz_sprite_start_hi
        read_it HPreset, horiz_sprite_preset
        read_it VStartLo, vert_sprite_start_lo
        read_it VStartHi, vert_sprite_start_hi
        read_it VPreset, vert_sprite_preset
        read_it Restore, sprite_save_restore

        cCall   Restore_XGA_Environment ; Restore the XGA Hardware Environment
                                        ;  Registers.

        mov     ax, sprite_hwvis        ; Make Sprite visible.
        ioregwrite index, ax            ; Write it to index.

        pop     fs
        pop     gs
        popad
        popf
        retf

Save_Sprite endp


;******************************************************************************
; Macro: write_it
;******************************************************************************
write_it macro src,dest
        mov     ah, byte ptr [esi].&src ; Assumes esi = Base address of data
                                        ;  structure.
        mov     al, dest
        out     dx, ax                  ; Assumes dx='index' port
        endm

;==============================================================================
; FUNCTION: Restore_Sprite <KJE01>
;==============================================================================
assumes ds, Data
assumes es, Data

public Restore_Sprite

Restore_Sprite proc far

        pushf                           ; Push the environment!
        pushad
        push    gs
        push    fs

        cCall   Save_XGA_Environment    ; Save the XGA Hardware Environment Registers.

        mov     ax, sprite_hwinvis      ; Set sprite to invisible
        ioregwrite index, ax            ; Write it to index (This also sets up DX).

        mov     ax, 0060h               ; Set the Sprite Index Lo word address WITH
        ioregwrite index, ax            ;  NO PREFETCH!!! (Do not change!!).

        mov     ax, 0063h               ; Set the Sprite Index Hi word address WITH
        ioregwrite index, ax            ;  PREFETCH!!! (Do not change!!).

        mov     al, sprite_data         ; Set up for sprite data writing.
        ioregwrite index, ax

        push    dx                      ; Save current port for use later.
        add     dx, dataio-index        ; Set up to data port.

        mov     esi, offset SpriteData.BitImage
                                        ; Get address for sprite data buffer.

        mov     ecx, SpriteBitImageSize ; Set loop count.

        push    esi                     ; Write out the sprite data buffer.
        rep     outsd
        pop     esi

        pop     dx                      ; Restore index to DX
        ;**********************************************************************
        ; Write out the sprite register information.
        ;**********************************************************************
        write_it HStartLo, horiz_sprite_start_lo
        write_it HStartHi, horiz_sprite_start_hi
        write_it HPreset, horiz_sprite_preset
        write_it VStartLo, vert_sprite_start_lo
        write_it VStartHi, vert_sprite_start_hi
        write_it VPreset, vert_sprite_preset
        write_it Restore, sprite_save_restore

        mov     ah, 00h                         ; Set the color 0 values
        mov     al, sprite_colour_0_red
        ioregwrite index, ax
        mov     al, sprite_colour_0_green
        ioregwrite index, ax
        mov     al, sprite_colour_0_blue
        ioregwrite index, ax

        mov     ah, 0ffh                        ; Set the color 1 values
        mov     al, sprite_colour_1_red
        ioregwrite index, ax
        mov     al, sprite_colour_1_green
        ioregwrite index, ax
        mov     al, sprite_colour_1_blue
        ioregwrite index, ax

        cCall   Restore_XGA_Environment         ; Restore the XGA Hardware Environment
                                                ;  Registers.

        mov     ax, sprite_hwvis                ; Make Sprite visible.
        ioregwrite index, ax

        pop       fs                            ; Pop the environment.
        pop       gs
        popad
        popf
        retf

Restore_Sprite endp

.286c
;KJE - END XGA Switching Code

page
;-------------------------Interrupt-Handler-----------------------------;
; screen_switch_hook
;
; Watches calls to the OS/2 multiplex interrupt chain, and traps calls
; to the driver to save or restore the state of the display hardware
; before a context switch.
;
; If a save/restore call is recognized, then it will be dispatched
; to the device dependent handler unless PREVENT_SWITCH is
; set in switch_control.
;
;   If we're not running under OS/2, it is possible a pop-up not
;   caused by a hot key could try and grab the screen away from us .
;   In this case, we'll return with 'C' set to show that it's a real
;   bad time and try again later (they may still grab it, though).
;   In this case, PREVENT_SWITCH could be set.
;
; Entry:
;       AH = multiplex number
;       AL = function code
; Returns:
;       'C' set if screen switch cannot occur (DOS's < 10.0)
;       'C' clear otherwise
; Registers Preserved:
;       AL,BX,CX,DX,SI,DI,BP,DS,ES,SS
; Registers Destroyed:
;       AH,FLAGS
; Calls:
;
; History:
;       Sun 20-Sep-1987 23:02:58 -by-  Walt Moore [waltm]
;       Added switch_control flag,
;
;       Wed 16-Sep-1987 20:17:08 -by-  Bob Grudem [bobgru]
;       Wrote it.
;-----------------------------------------------------------------------;
assumes ds,nothing
assumes es,nothing

public  screen_switch_hook

screen_switch_hook proc far
        cmp     ax,SCREEN_SWITCH_IN
        je      screen_switch_occurring
        cmp     ax,SCREEN_SWITCH_OUT
        je      screen_switch_occurring
        jmp     prev_int_2Fh            ;Not ours, pass it along

screen_switch_occurring:

        push    bp                      ;set up frame for altering flags
        mov     bp,sp

        push    ds
        push    DataBase
        pop     ds
        assumes ds,Data

        mov     ah,switch_control
        add     ah,ah
        jc      exit_screen_switch_error
        errnz   PREVENT_SWITCH-10000000b

do_screen_switch:
        pusha
        push    es
        and     ax,00000010b            ;Use D1 of function to index into
                                        ;  the two word dispatch table
        xchg    ax,bx
        errnz   SCREEN_SWITCH_OUT-4001h
        errnz   SCREEN_SWITCH_IN-4002h
        call    pre_switch[bx]
        call    switch_proc[bx]         ;call the correct switching procedure
        call    post_switch[bx]
        pop     es
        assumes es,nothing

        popa
        pop     ds
        assumes ds,nothing


;       Note that BP is still on the stack (hence FLAGS_ON_STACK+2).

        and     word ptr [bp][FLAGS_ON_STACK][2],not CARRY_FLAG
        pop     bp
        iret

exit_screen_switch_error:
        pop     ds
        assumes ds,nothing

        or      word ptr [bp][FLAGS_ON_STACK][2],CARRY_FLAG
        pop     bp

        iret

screen_switch_hook      endp

;==============================================================================
; FUNCTION: switch_to_fackground
;==============================================================================
public  switch_to_foreground
switch_to_foreground    proc    near
        ret
switch_to_foreground    endp

;==============================================================================
; FUNCTION: switch_to_background
;==============================================================================
public  switch_to_background
switch_to_background    proc    near
        ret
switch_to_background    endp

page
;---------------------------Public-Routine-----------------------------;
; pre_switch_to_foreground
;
; This function is called when switching to the foreground, before
; any device-specific code has executed.
;
; Entry:
;       DS = Data
; Returns:
;       DS = Data
; Registers Preserved:
;       BX,SI,DI,BP,DS
; Registers Destroyed:
;       AX,CX,DX,ES,FLAGS
; Calls:
;
; History: 17/05/90 MWC Rewrote the Microsoft stuff for Eway
;
;-----------------------------------------------------------------------;
assumes ds,Data
assumes es,nothing

pre_switch_to_foreground  proc    near

        push    bx                              ; Save dispatch table index

        cli
        mov     ah,0                            ; Turn off all bit planes in the XGA
        mov     al,palette_mask                 ;  hardware to provide a visually smoother
        ioregwrite  index,ax                    ;  transition to the Windows desktop.
                                                ;  <KJE01>

        mov     ax, sprite_hwinvis              ; Set sprite to invisible
        ioregwrite index, ax                    ;  Write it to index.
                                                ;  <KJE01>

        cCall   CrtcInit <1>                    ; Go reset the hardware CRTC registers.
        cCall   ClearScreen                     ; Clear the XGA screen.

        mov     Driver_Focused, 1               ; We have the focus of the XGA screen.

        cmp     Sprite_Palette_Saved, FALSE     ; Check to see if the graphical palette and
                                                ;  sprite environment has been saved.

        je      Skip_Sprite_Palette_Restore

        mov     si, DataOFFSET PalSaveBuf       ; Load the address of the palette buffer
                                                ;  that contains the palette data to be
                                                ;  restored.
                                                ;  <KJE01>

        cCall   SetPalette, < 0, 256, ds, si >  ; Restore the palette in the XGA hardware
                                                ;  to the palette that was saved away upon
                                                ;  exiting the last time.
                                                ;  <KJE01>

        call    Restore_Sprite                  ; Restore the sprite in the XGA
                                                ;  hardware.
                                                ;  <KJE01>

        mov     Sprite_Palette_Saved, FALSE     ; Reset the restoration flag for the
                                                ;  sprite and palette.

Skip_Sprite_Palette_Restore:

        mov     ax,word ptr repaint_addr[0]     ; We expect to always have the
        or      ax,word ptr repaint_addr[2]     ;  address, but let's be sure.
        jz      Pre_switch_to_fore_exit

        call    repaint_addr                    ; Force repaint of all windows.

        mov     CursorTurnedOn, TRUE            ; Set Cursor Flag on.

        mov     ax, sprite_hwvis                ; Set sprite to visible.
        ioregwrite index,ax                     ;  <KJE01>

Pre_switch_to_fore_exit:

        mov     ah, 0FFh                        ; Set ALL XGA bit planes on by
        mov     al, palette_mask                ;  specifying all 1's in the palette
        ioregwrite  index, ax                   ;  mask XGA hardware register.
                                                ;  <KJE01>
        sti

        pop     bx
        ret

pre_switch_to_foreground        endp


;---------------------------Public-Routine-----------------------------;
; pre_switch_to_background
;
; This function is called when switching to the background, before
; any device-specific code has executed.
;
; Entry:
;       DS = Data
; Returns:
;       DS = Data
; Registers Preserved:
;       AH,BX,CX,DX,SI,DI,BP,DS,ES,FLAGS
; Registers Destroyed:
;       AL
; Calls:
; History:
;       Mon 05-Oct-1987 20:17:08 -by-  Bob Grudem [bobgru]
;       Wrote it.
;-----------------------------------------------------------------------;
assumes ds,Data
assumes es,nothing

pre_switch_to_background        proc    near

        mov     al, DOS_Version_Major           ; Compare to OS/2 Level number.
        cmp     al, 10                          ; Compare to level 1.0 OS/2 base
        jl      No_Sprite_Palette_Save          ; If less, then we are in DOS not OS/2.

        cli                                     ; Do not allow interrupts.

        mov     ah,0                            ; Turn off all bit planes in the XGA
        mov     al,palette_mask                 ;  hardware to provide a visually smoother
        ioregwrite  index,ax                    ;  transition to the Windows desktop.
                                                ;  <KJE01>
        mov     si, DataOFFSET PalSaveBuf       ; Save the palette into local buffers
        cCall   ReadPalette, < 256, ds, si >    ;  <KJE01>

        call    Save_Sprite                     ; Save the sprite data into local buffers
                                                ;  <KJE01>

        mov     Sprite_Palette_Saved, TRUE      ; Set the flag to indicate the sprite
                                                ;  and palette information of the XGA has
                                                ;  been saved.

        sti                                     ; Enable interrupts.

        jmp     Sprite_Palette_Save_Exit

No_Sprite_Palette_Save:

        mov     Sprite_Palette_Saved, FALSE     ; Set the flag to indicate the sprite
                                                ;  and palette was NOT saved.

Sprite_Palette_Save_Exit:

        mov     Driver_Focused,0

        ret

pre_switch_to_background        endp


;---------------------------Public-Routine-----------------------------;
; post_switch_to_foreground
;
; This function is called when switching to the foreground, after
; any device-specific code has executed.
;
; Entry:
;       DS = Data
; Returns:
;       DS = Data
; Registers Preserved:
;       AH,BX,CX,DX,SI,DI,BP,DS,ES,FLAGS
; Registers Destroyed:
;       AL
; Calls:
; History:
;       Mon 05-Oct-1987 20:17:08 -by-  Bob Grudem [bobgru]
;       Wrote it.
;-----------------------------------------------------------------------;
assumes ds,Data
assumes es,nothing

post_switch_to_foreground       proc    near

        ret

post_switch_to_foreground       endp


;---------------------------Public-Routine-----------------------------;
; post_switch_to_background
;
; This function is called when switching to the background, after
; any device-specific code has executed.
;
; Entry:
;       DS = Data
; Returns:
;       DS = Data
; Registers Preserved:
;       AX,BX,CX,DX,SI,DI,BP,DS,ES,FLAGS
; Registers Destroyed:
;       None
; Calls:
; History:
;       Mon 05-Oct-1987 20:17:08 -by-  Bob Grudem [bobgru]
;       Wrote it.
;-----------------------------------------------------------------------;
assumes ds,Data
assumes es,nothing

post_switch_to_background       proc    near

        ret

post_switch_to_background       endp

;----------------------------------------------------------------------------;
; UserRepaintDisable:                                                        ;
;                                                                            ;
; USER calls this function to tell the display driver whether it expects     ;
; the repaint call to be postponed or not.                                   ;
;                                                                            ;
; If RepaintDisable is TRUE then the display driver should not send          ;
; repaint requests to USER immediately but wait till it is enabled again.    ;
; USER will enable repaint by seting RepaintDisable to FALSE.                ;
;----------------------------------------------------------------------------;

cProc   UserRepaintDisable,<FAR,PASCAL,PUBLIC>    ;<D33< save of SI,DI by macro

        parmB   RepaintDisable          ;TRUE to Disable/FALSE to enable

cBegin
.386                                    ;<D33< let masm know about 32-bit regs
          ; <P124< DO NOT change the order of the pushes or can hang!!!!
        push    edi                     ; <P124<
        push    ax                      ; <P124< Without this it hangs!!
        push    esi                     ; <P124<
        push    gs                      ; <P124<
        push    fs                      ; <P124<
        push    ebp                     ; <P124<

        assumes ds,Data

        mov     al,RepaintDisable       ;get the value
        mov     repaint_disable,al      ;save it
        or      al,al                   ;being enabled again
        jnz     ExitRepaint             ;no.
        cmp     repaint_pending,0ffh    ;pending repaint ?
        jnz     ExitRepaint             ;no.
        call    pre_switch_to_foreground;call repaint
        mov     repaint_pending,0       ;done with pending call
ExitRepaint:


        pop     ebp                     ; <P124<
        pop     fs                      ; <P124<
        pop     gs                      ; <P124<
        pop     esi                     ; <P124<
        pop     ax                      ; <P124< Without this it fails!!!
        pop     edi                     ; <P124<
cEnd
.286                                    ;<D33< back to 16-bit mode for the rest
                                        ; of the module
sEnd    Code
page

createSeg _INIT,InitSeg,word,public,CODE
sBegin  InitSeg
assumes cs,InitSeg

;---------------------------Public-Routine-----------------------------;
; hook_int_2Fh
;
; Installs a link in the 2Fh multiplex interrupt chain to watch for
; calls to the driver to save or restore the state of the display
; hardware before a context switch.
;
; This function is called whenever the driver recieves an enable call.
;
; Entry:
;       DS = Data
; Returns:
;       DS = Data
; Registers Preserved:
;       BX,CX,DX,SI,DI,BP,DS,ES
; Registers Destroyed:
;       AX,flags
; Calls:
;       none
; History:
;       Mon 05-Oct-1987 20:13:46 -by-  Walt Moore [waltm]
;       Moved getting the repaint procedure address to this
;       routine.
;
;       Sun 20-Sep-1987 19:00:13 -by-  Walt Moore [waltm]
;       Added addressibility to the Code segment where stuff
;       is stored.  Added switch_control flag.
;
;       Wed 16-Sep-1987 20:17:08 -by-  Bob Grudem [bobgru]
;       Wrote it.
;-----------------------------------------------------------------------;
assumes ds,Data
assumes es,nothing

public  hook_int_2Fh

hook_int_2Fh    proc    near

        push    ds


        mov     ah, 30h                         ; Query the Operating System version
        int     21h                             ;  to determine if we are in OS/2 or not.

        mov     DOS_Version_Major, al           ; Save DOS version away for later
                                                ;  use.

;       See if we already have repaint_addr.
        mov     ax,word ptr [repaint_addr][0]
        or      ax,word ptr [repaint_addr][2]
        jnz     hook_int_2f_repaint_addr

;       Need module handle to pass to GetProcAddress.
        mov     ax,DataOFFSET user_string
        farPtr  module_name,ds,ax
        cCall   GetModuleHandle,<module_name>

;       Get the value of repaint_addr.
        xchg    ax,bx
        mov     ax,REPAINT_EXPORT_INDEX
        cwd
        farPtr  func_number,dx,ax
        cCall   GetProcAddress,<bx,func_number>
        mov     word ptr [repaint_addr][0],ax
        mov     word ptr [repaint_addr][2],dx

hook_int_2f_repaint_addr:

        mov     al,switch_control       ;Only hook if we have the correct DOS
        xor     al,INT_2F_HOOKED
        test    al,DO_SWITCHING+INT_2F_HOOKED
        jz      hook_int_done           ;Don't need to hook it


        cli
        or      switch_control,INT_2F_HOOKED
;        xor     ax,ax

        push    ds
        mov     ax, CodeBASE
        cCall   AllocCSToDSAlias, <ax>
        mov     ds,ax
        assumes ds,Code

        mov     ax, 3500h+INT_MULT      ; get old vector and keep it in a save
        int     21h                     ; place
        mov     word ptr prev_int_2Fh[2], es
        mov     word ptr prev_int_2Fh[0], bx

        mov     ax, CodeBASE
        mov     dx, CodeOFFSET screen_switch_hook
        mov     ds, ax
        mov     ax, 2500h+INT_MULT
        int     21h

        pop     ds
        assumes ds, Data
        sti
if 0
        mov     ax,CodeBASE             ;Code is a static segment, so it
        mov     es,ax                   ;  won't be moving on us
        assumes es,Code

        xchg    ax,word ptr ds:[INT_MULT*4][2]
        mov     word ptr prev_int_2Fh[2],ax
        mov     ax,CodeOFFSET screen_switch_hook
        xchg    ax,word ptr ds:[INT_MULT*4][0]
        mov     word ptr prev_int_2Fh[0],ax
        sti
endif
hook_int_done:
        pop     ds
        assumes ds,nothing
        ret

hook_int_2Fh    endp
page

;---------------------------Public-Routine-----------------------------;
; restore_int_2Fh
;
; If we installed ourselves into int 2Fh, we'll restore the previous
; vector.
;
; This function is called whenever the driver receives a disable call.
;
; Entry:
;       ES = Data
; Returns:
;       ES = Data
; Registers Preserved:
;       BX,CX,DX,SI,DI,BP,DS
; Registers Destroyed:
;       AX,ES,flags
; Calls:
;       none
; History:
;       Sun 20-Sep-1987 19:00:13 -by-  Walt Moore [waltm]
;       Added addressibility to the Code segment where stuff
;       is stored.  Added switch_control flag.
;
;       Wed 16-Sep-1987 20:17:08 -by-  Bob Grudem [bobgru]
;       Wrote it.
;-----------------------------------------------------------------------;
public  restore_int_2Fh

restore_int_2Fh proc    near
;
;ES & DS are destroyed by this proc.
;
        assumes ds,Data
        assumes es,nothing


        test    switch_control,INT_2F_HOOKED
        jz      restore_done
        cli
        and     switch_control,not INT_2F_HOOKED

        mov     ax, CodeBASE
        cCall   AllocCSToDSAlias, <ax>
        mov     es, ax
        assumes es, Code

        push    ds
        lds     dx, prev_int_2Fh        ; previous vector was stored in Code
        mov     ax, 2500h+INT_MULT
        int     21h
        pop     ds
if 0
        xor     ax,ax
        mov     ds,ax
        assumes ds,nothing

        mov     ax,CodeBASE             ;Code is a static segment, so it
        mov     es,ax                   ;  won't be moving on us
        assumes es,Code

        mov     ax,word ptr prev_int_2Fh[0]
        xchg    word ptr ds:[INT_MULT*4][0],ax
        mov     ax,word ptr prev_int_2Fh[2]
        xchg    word ptr ds:[INT_MULT*4][2],ax
endif
        sti

restore_done:
        ret

restore_int_2Fh endp

;******************************************************************************
;
;   NAME: cProc GetDriverResourceID,<FAR,PUBLIC,WIN,PASCAL>,<si,di>
;
;   DESCRIPTION:
;
;      DWORD  GetDriverResourceID(iResId, lpResType)
;
;      This function will be called by Windows before an
;      icon, cursor, bitmaps, or OEMBIN resources are
;      loaded from the display driver. This gives the
;      display driver an opportunity to map the given
;      resource id onto another resource id and return
;      it.
;
;      COMMENTS:
;
;      This function must be exported by the
;      driver with an ordinal number of 450.
;
;      If the function decides not to do any mapping, it
;      must return the value passed in through "iResId"
;      parameter.
;
;      The type of the resource returned by this function
;      is the same as the type of the resource passed in
;      to this function.  That is, this function should
;      not attempt to map a resource of one type onto a
;      resource of another type.
;
;   PARAMETERS:
;               Type   Description
;               -----  -------------------------------------------
;      iResId
;               INT    Id of the requested resource
;
;      lpResType
;               LPSTR  Pointer to the
;                      requested resource type; If the HIWORD
;                      of this parameter is NULL, then the
;                      LOWORD contains the resource type id.
;
;   RETURN VALUE:
;
;      The return value indicates a resource id
;      which is the result of the mapping done by this
;      function.  The HIWORD should be 0?
;
;   CHANGE HISTORY:
;
;   <KJE>   18Sep91 CREATION; Added for XGA Multi-Resolution support
;                   allowing resources for all resolutions to be built into
;                   one driver (.DRV) file.
;
;   <KJE04> 12Dec91 Added resolution preferred checking for 4 Bits Per Pel
;                   mode on a 1024x768 resolution display with 0.5 meg VRAM.
;                   This is needed for the inplementation of loading a
;                   different color table for the 4BPP mode to avoid massive
;                   flickering with dithered colors.
;
;
;******************************************************************************
cProc   GetDriverResourceID,<FAR,PUBLIC,WIN,PASCAL>
        parmW  iResID
        parmD  lpResType
cBegin

        mov     ax, iResID               ; Move res ID into AX.

;******************************************************************************
; If we are in 4BPP mode (only available in 1024x768), then map the resource
; ID to the proper value for this mode.
;******************************************************************************
        cmp     byte ptr ResPreferred, RES_1024x768x4
        je      GDR_Check4BitsPerPelResIDValue

;******************************************************************************
; If we are in low resolution mode, then map the resource ID to the
; proper low resolution resource.
;******************************************************************************
        cmp     byte ptr ResPreferred, RES_640x480x256
        je      GDR_CheckLowResTableIDValue

        cmp     byte ptr ResPreferred, RES_640x480x65536
        je      GDR_CheckLowResTableIDValue

        cmp     byte ptr ResourcesPreferred, LOW_RESOLUTION_RESOURCES
                                       ; <KJE05>

        je      GDR_CheckLowResResourceIDValue

        jmp     GDR_Exit               ; Otherwise use the same resource
                                       ;  ID that was used before.

;******************************************************************************
; Is this a request for the color table? If so, then check to see
; what is the number of colors supported on the display and load
; the best color table for the appropriate bits per pel mode. This
; fixes the dither & flickering feature on the XGA when there is only
; 4BPP in 1024x768 resolution. <KJE04>
;******************************************************************************
GDR_Check4BitsPerPelResIDValue:

        cmp     ax,1                   ; The CONFIG.BIN Table ID.
        je      short GDR_Add4BitsPerPelBase

;******************************************************************************
; Check for the low resolution preferred option if we did not get a hit on the
; ID value above.
;******************************************************************************
        cmp     byte ptr ResourcesPreferred, LOW_RESOLUTION_RESOURCES
                                       ; <KJE05>

        je      GDR_CheckLowResResourceIDValue

        jmp     GDR_Exit               ; Otherwise use the same resource
                                       ;  ID that was used before.

GDR_Add4BitsPerPelBase:

        add     ax, LOW_RES_RESOURCE_BASE
                                       ; Add base value to res ID.

        jmp     GDR_Exit               ; Otherwise, use the same resource

;******************************************************************************
; If the ID identifies an icon or cursor then do not map it, since
; the SAME icons and cursors are used regardless of the resolution.
;******************************************************************************
GDR_CheckLowResTableIDValue:

        cmp     ax,1                   ; The CONFIG.BIN Table ID.
        je      GDR_AddLowResBase

        cmp     ax,3                   ; The FONT.BIN Table ID.
        je      GDR_AddLowResBase

        cmp     byte ptr ResourcesPreferred, HI_RESOLUTION_RESOURCES
                                       ; <KJE05>
        je      GDR_Exit

;******************************************************************************
; Check for low res resource ID values and map them the the proper low
; res ID value if the ID value is in the proper range.
;******************************************************************************
GDR_CheckLowResResourceIDValue:

        cmp     ax, OCR_ICOCUR         ;ICOCUR is the "largest" icon/cursor
                                       ;  ID. If the ID is bigger than this

        jg      GDR_AddLowResBase

        jmp     GDR_Exit               ; Otherwise, use the same resource
                                       ;  ID that was used before.

GDR_AddLowResBase:

        add     ax, LOW_RES_RESOURCE_BASE
                                       ; Add base value to res ID.

GDR_Exit:

        xor     dx,dx                  ; DX must be zero upon exit.

cEnd GetDriverResourceID

sEnd    InitSeg
end
