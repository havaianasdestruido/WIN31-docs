       TITLE   VDD - Virtual Display Device for VGA   version 2.10  2/88

;      Copyright (C) IBM Corporation 1990
;
;      Purpose
;      =======
;         Provides Switching Mechanism To/From Full Screen VGA
;         Sessions And Windowas Proper.
;
;      Change History
;      ==============
;         Feb/90          M.W.C First Version
;      26/Jun/90  <P0075< Mask Palette To Prevent Unsightly Remains Being
;                         Viewed By User As Windows Plays The Fool
;
       page 60,130

       .386p
.xlist
       INCLUDE VMM.inc
       INCLUDE debug.inc
.list

;******************************************************************************
VxD_DATA_SEG
        EXTRN   VDD_CB_Off          : DWORD
        EXTRN   IoRegBase           :  WORD
        EXTRN   MemRegBaseAddr      : DWORD
        EXTRN   VRamBase            : DWORD
        EXTRN   EwayMode            :  WORD
        EXTRN   FirstTime           :  BYTE
;
SpriteBitImageSize Equ 1024/4       ; Expressed In Double Words !
;
SpriteDataType Struc
               BitImage  dd SpriteBitImageSize dup (?)
               HStartLo  db ?
               HStartHi  db ?
               HPreset   db ?
               VStartLo  db ?
               VStartHi  db ?
               VPreset   db ?
               Restore   db ?
SpriteDataType Ends

SpriteData     DB  SIZE SpriteDataType Dup (0)

PaletteData: DD 256 Dup(0)
VxD_DATA_ENDS
;******************************************************************************


;******************************************************************************
VxD_CODE_SEG
        EXTRN   VDD_Mem_MapNull:NEAR
;
In_Vdd_Code equ 1
;****************
include xequ.inc
include xmac.inc
;
BeginProc VDD_Disable_Eway, PUBLIC
        pushf
        pushad
        push       gs
        push       fs
;;
        ioregread  al,op_mode               ; Read OpMode
        test       al,04                    ; Test For Native Bit
        jz         AlreadyDisabled          ; Not In Eway Mode
;;
        mov     ah,0                        ; <P0075< Stop Fizz/Bang/Pop Effect
        mov     al,palette_mask             ; <P0075< Whilst Disabled
        ioregwrite index,ax                 ; <P0075<
;;
        cli                                 ;
;;
;;Save The Palette
;;
        mov     ax,palette_sequence     ; sequence register
        ioregwrite      index,ax        ; write it to index (sets up dx)
        mov     edi,offset32 PaletteData;
        mov     cx,256                  ;
        mov     al,palette_index_lo     ;
        mov     ah,0                    ;
        out     dx,ax                   ;
        mov     al,palette_index_read_hi;
        out     dx,ax                   ; write it to index
        mov     al,palette_data         ; load data port address
        out     dx,al                   ; index => palette data
        add     dx,dataio-index         ; data port for expressway
PaletteDataIn:                          ;
        in      ax,dx                   ; read from the data port
        mov     es:[edi],ax             ; save the RG data word
        add     edi,2                   ;
        in      al,dx                   ;
        mov     ah,0                    ; zero flags
        mov     es:[edi],ax             ; save the RG data word
        add     edi,2                   ;
        loop    PaletteDataIn           ;
;;
;;SAVE THE CURSOR:
;;===============
;;
        mov     ax, sprite_hwinvis      ; set sprite to invisible
        ioregwrite index,ax
;;
        mov     ax, sprite_index_lo     ; start reading at offset in sprite
        out     dx, ax
        mov     ax, sprite_index_read_hi
        out     dx, ax
;;
        mov     al, sprite_data         ; set up for data reg
        out     dx, al

        add     dx,  dataio-index       ; set up to data port
        mov     edi, offset32 SpriteData; get address of table
        mov     ecx, SpriteBitImageSize ; loop count
;;
        push    edi
        rep     insd
        pop     edi
;;
;***************************************
;***************************************
load_it macro dest,src
        mov        al,src
        out        dx,al                     ;Assumes dx=='index' port
        in         ax,dx
        mov        byte ptr [edi].&dest,ah
;       Coopered   <&src loaded in ah>
        endm

        mov     dx,[IoRegBase]
        add     dx,index
        load_it HStartLo,horiz_sprite_start_lo
        load_it HStartHi,horiz_sprite_start_hi
        load_it HPreset,horiz_sprite_preset
        load_it VStartLo,vert_sprite_start_lo
        load_it VStartHi,vert_sprite_start_hi
        load_it VPreset,vert_sprite_preset
        load_it Restore,sprite_save_restore
;************************************
;************************************

        mov        al,0                     ; Want To Close VRAM Window
        ioregwrite pc_vram_window_ctl,al    ;

        ioregwrite pc_vram_indx,al          ; <P003< Clear Vram window inde

        cmp        EwayMode,vga_mode        ; Was Eway In Vga Mode Original
        jne        NoDisableRequired        ; No, Then Don't Set It

        ioregwrite int_enable,al            ; <P003< Clear interrupt enable

        ioregwrite int_status,al            ; <P003< Clear interrupt status

        mov        ah,0ffh                  ; <P003< Set palette mask
        mov        al,palette_mask          ; <P003< to VGA default
        ioregwrite index,ax                 ; <P003<

        mov        ah,15h                   ; <P003< Prepare CRTC for reset
        mov        al,disp_mode1            ; <P003<
        ioregwrite index,ax                 ; <P003<

        mov        ah,14h                   ; <P003< Reset CRTC
        ioregwrite index,ax                 ; <P003<

        mov        ah,00h                   ; <P003< Clear display mode 2
        mov        al,disp_mode2            ; <P003< ready for VGA mode
        ioregwrite index,ax                 ; <P003<

        mov        ah,04h                   ; <P003< Set clock frequency
        mov        al,clock_sel             ; <P003< ready for VGA mode
        ioregwrite index,ax                 ; <P003<

        mov        ah,20h                   ; <P003< Load value BIOS expect
        mov        al,vert_sync_end         ; <P003< to find in this regist
        ioregwrite index,ax                 ; <P003< when used by the VGA

        mov        al,vga_mode              ; <P003< Set into VGA mode
        ioregwrite op_mode,al               ; <P003<

        mov        al,1                     ; <P003< Enable as a VGA
        mov        dx,03C3h                 ; <P003<
        out        dx,al                    ; <P003<
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;<P072< These Few Lines were removed. Their effect was to reset  >
;;     < the Vga when moving to full screen. So, if the user had  >
;;     < valuable information on the screen (say when going from  >
;;     < a dos window to full screen) it would be lost.           >
;;     <                                                          >
;;     < The purpose of the original code was to  reset the vga   >
;;     < registers. This is infact accomplished by the Vdd code   >
;;     < which holds them in the VM State Table. So, you see,     >
;;     < this code wasn't a good idea in the first place!         >
;;
;;      Push_Client_State                       ; Start Simple 2F-API Call
;;      VMMcall Begin_Nest_Exec                 ; Ready for software ints
;;
;;      mov     [ebp.Client_AX], 3              ; Tell System VM To Perform
;;      mov     eax,10h                         ; A Change To Vga Mode 3
;;      VMMcall Exec_Int
;;
;;      VMMcall End_Nest_Exec                   ; Done with software ints
;;      Pop_Client_State                        ; Restore User's Registers
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;
NoDisableRequired:
;;
        sti                                ;<P072< Ok H/W Interupts
;;
AlreadyDisabled:
        pop       fs
        pop       gs
        popad
        popf
        ret
EndProc   VDD_Disable_Eway





BeginProc VDD_Enable_Eway, PUBLIC
        pushad
        push       gs
        push       fs
;;
        cli                             ;       Us Away To IPLs
;;
        mov     ah,0                    ; Code To Stop Fizz/Bang/Pop Effect
        mov     al,palette_mask         ; Mask Re-enabled After Screen Redrawn
        ioregwrite index,ax
;;
        mov     ah,0                    ; start sequence of RGB
        mov     al,palette_sequence     ; sequence register
        ioregwrite      index,ax        ; write it to index (sets up dx)
                                        ;
        mov     edi,offset32 PaletteData;
        mov     cx,256                  ;
        mov     al,palette_index_lo     ;
        mov     ah,0                    ;
        out     dx,ax                   ;
        mov     al,palette_index_write_hi;
        out     dx,ax                   ; write it to index
        mov     al,palette_data         ; load data port address
        out     dx,al                   ; index => palette data
        add     dx,dataio-index         ; data port for expressway
PaletteDataOut:
        mov     ax,es:[edi]
        add     edi,2
        out     dx,ax                   ; write out to data port
;
        mov     ax,es:[edi]
        add     edi,2
        out     dx,al                   ; write out B to data port
;
        loop    PaletteDataOut
        mov        al,0                 ; Switch Off Eway Interupts
        IoRegWrite int_enable,al        ;
        mov        al,native_mode       ; We Intend To Go Native
        IoRegWrite op_mode,al           ; Set the new mode
        mov        al,1                 ; Want To Map Window To 0xA000:0
        IoRegwrite pc_vram_window_ctl,al ; Open The Window
;;
;;      Restore The Cursor
;;      ==================
        mov     ax, sprite_hwinvis      ; set sprite to invisible
        ioregwrite index, ax
;
        mov     ax, sprite_index_lo     ; write data at offset in sprite
        out     dx, ax
        mov     ax, sprite_index_write_hi
        out     dx, ax
;;
        mov     al, sprite_data         ; set up for data reg
        out     dx, al
;;
        push    dx
;;
        add     dx, dataio-index        ; set up to data port
        mov     esi,offset32 SpriteData ; get address of table
        mov     ecx,SpriteBitImageSize  ; loop count
;;
        push    esi
        lea     esi,[esi].BitImage
        rep     outsd
        pop     esi
;;
;***************************************
;***************************************
restore_it macro src,dest
        mov     ah,byte ptr [esi].&src
        mov     al,dest
        out     dx,ax                       ; Assumes dx=='index' port
;       Coopered <&dest in al>
        endm

        pop     dx                          ; restore index to dx
        restore_it HStartLo,horiz_sprite_start_lo
        restore_it HStartHi,horiz_sprite_start_hi
        restore_it HPreset,horiz_sprite_preset
        restore_it VStartLo,vert_sprite_start_lo
        restore_it VStartHi,vert_sprite_start_hi
        restore_it VPreset,vert_sprite_preset
        restore_it Restore,sprite_save_restore
;************************************
;************************************
        mov     ah, 00h
        mov     al, sprite_colour_0_red         ; first the colour 0 values
        out     dx, ax
        mov     al, sprite_colour_0_green
        out     dx, ax
        mov     al, sprite_colour_0_blue
        out     dx, ax
        mov     ah, 0ffh
        mov     al, sprite_colour_1_red         ; next the colour 1 values
        out     dx, ax
        mov     al, sprite_colour_1_green
        out     dx, ax
        mov     al, sprite_colour_1_blue
        out     dx, ax
;;
        mov     ax, sprite_hwvis                ; set sprite to visible
        ioregwrite index,ax                     ;
;;
;;Coopered <About To Schedule Repaint>          ; Windows Does This Too
;;                                                ======================
;;      Push_Client_State                       ; Start Simple 2F-API Call
;;      VMMcall Begin_Nest_Exec                 ; Ready for software ints
;;
;;      mov     [ebp.Client_AX], 4002h          ; Request Driver To Repaint
;;      mov     eax,2Fh                         ; Set The Interupt Id
;;      VMMcall Exec_Int                        ; Now Execute It
;;
;;      VMMcall End_Nest_Exec                   ; Done with software ints
;;      Pop_Client_State                        ; Restore User's Registers
;;                                                ========================
OverItAll:
;;
        sti
;;
        pop       fs
        pop       gs
        popad
        ret
EndProc   VDD_Enable_Eway




BeginProc VDD_Eway_PFault,PUBLIC
          mov     edi,ebx                           ; Copy VM-Handle
          add     edi,[VDD_CB_Off]                  ; Load Address Of VDD-CB
          mov     edx,eax                           ; Save Faulting Page No
          VMMCall Test_Sys_VM_Handle                ; Is It The System VM
          jnz     MapDummyPage                      ; No, Then Its An App

;; The System VM Has Trapped.

Coopered  <MemRegBase Page Has Faulted In DRIVER>   ; Shouldn't Happen
           ret
MapDummyPage:

;; An Application Has Trapped

Coopered  <MemRegBase Page Has Faulted In Application>
          call    VDD_Mem_MapNull                   ; Map A Null Page For App
          ret
EndProc   VDD_Eway_PFault

VxD_CODE_ENDS

END