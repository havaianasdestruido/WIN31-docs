;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: BBLT.ASM                                                        ;
;                                                                        ;
;  This module contains routines associated with BitBLT.                 ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  BitBLT          - Main BitBLT entry point                             ;
;  TransferHostMap -                                                     ;
;  CalcBBBMSizes   -                                                     ;
;  RawXYTransfer   -                                                     ;
;  ValidateBlt     -                                                     ;
;  SetupGSPMemory2 -                                                     ;
;  GetRop          -                                                     ;
;  ManageBltMapTransfer -                                                ;
;                                                                        ;
;------------------------------------------------------------------------;
;  02/18/91 - Abort bitblt if Brush involved and hollow brush - JGL/DP   ;
;  03/08/91 - Cleanup/Name changes, removed savescreen refs   - JGL      ;
;  03/19/91 - Swap order of mul in RawXYTransfer, raw_done:   - WSE      ;
;             portion.  DX after mul is now valid.                       ;
;  03/23/91 - MAD Host Blit Mods                                         ;
;  03/27/91 - Check for NULL brush ptr in validateblt - JGL              ;
;  04/02/91 - Fixed Push DI/DS bug                    - MAD              ;
;  04/05/91 - Patched to host blit detect logic       - MAD              ;
;  04/07/91 - Re-code of Bitmap Upload Sections       - MAD              ;
;  04/13/91 - Fix bugs in re-code of upload sections  - MAD              ;
;  07/01/91 - More fixes in recode of upload sections - MAD              ;
;  08/16/91 - Call optomizer test code                - JGL/MAD          ;
;  08/19/91 - Optomizer off for small regions         - JGL              ;
;  12/05/91 - S to M munge required xfer buffer       - MAD              ;
;  12/16/91 - M to M Color Directional Blit Abort     - MAD              ;
;  12/31/91 - Call optomization moved to own module   - JGL              ;
;------------------------------------------------------------------------;
;
optomize_calls      equ     1
do_mem              equ     1
break_wdeb386       equ     0
dont_xlate_brush    equ     1
;
page            ,132
title           TIGA BitBLT Routine
.286c
;
.xlist
include         cmacros.inc
incDrawMode =   1
incLogical  =   1
include         gdidefs.inc
include         debug.inc
include         tiga.inc
include         externs.inc
include         macros.mac
 .list
;
        externFP TranslateBrush         ;translates the brush
        externFP TranslateTextColor     ;translates text colors
        externA __NEXTSEG
;
sBegin          Data
.xlist
include         BBltROP.INC
.list
sEnd            Data
;
sBegin          Code
assumes         cs,Code
assumes         ds,Data
;
externW         _cstods                         ;in colour.ASM
externNP        MemBLT
externNP        upload_brush
externNP        OptBitBlt
;
cProc BitBLT,<FAR,PUBLIC>,<si,di>
        include bitblt.inc
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_bitblt  
        int     10h
        pop     ax
endif
if      break_wdeb386
        int     1
endif
        cld                             ;set direction forward
        mov     BBflags,0               ;initialize the flags
        mov     OurPalMod,0
        mov     ax,word ptr ePSize
        mov     OurColorFormat,ax

;------------------------------------------------------------------------;

if      optomize_calls
        cCall   OptBitBlt
        jnc     cantopt
        jmp     GoodExit
cantopt:
endif
;------------------------------------------------------------------------;
; go fetch our flags for the requested Rop3
        cCall   GetRop
        jnc     rop_is_good
        jmp     GoodExit                ;kinda funny eh ?
rop_is_good:
; make sure the bitmap params passed are valid
        lds     si,lpSrcDev
        les     di,lpDstDev             ;pointer to target device
        cCall   ValidateBlt             ;check user params
        jnc     check_ret_val
        jmp     horrible_error
check_ret_val:
        or      ax,ax
        jz      bitmap_valid
        jmp     BBltExit
bitmap_valid:
;----------------------------------------------------------------------------;
; if the palette manager is supported, do the on-the-fly translation now     ;
;----------------------------------------------------------------------------;
        push    ds
        mov     ds,cs:_cstods
        cmp     PaletteModified,0ffh    ; was the palette modified
        jnz     no_translation
        mov     OurPalMod,1             ;set local var to show xlat in effect
        mov     ax,es:[di].bmType       ; get the type of the device
        or      ax,ax                   ; test for physical display
        jz      no_translation          ; no translation for a mem output
ife     dont_xlate_brush
        test    BBflags,PatternPresent  ;if no brush involved don't fetch it
        jz      brush_xlatd
        arg     lpPBrush
        cCall   TranslateBrush
        mov     seg_lpPBrush,dx
        mov     off_lpPBrush,ax
brush_xlatd:
        mov     ax,seg_lpSrcDev
        or      ax,si
        jz      no_translation          ; if no source device
        pop     ds
        mov     ax,word ptr ds:[si].bmPlanes ; get the number of planes/bpp
        cmp     ax,101h                 ; monochrome source ?
        jz      no_translation2         ; donot translate the colors
        push    ds
        mov     ds,cs:_cstods
        arg     lpDrawMode
        cCall   TranslateTextColor
        mov     seg_lpDrawMode,dx
        mov     off_lpDrawMode,ax
endif
no_translation:
        pop     ds
no_translation2:
; if the blt is screen to screen go do it now
        test    BBflags,SRC_DATA OR DEST_DATA   ; is it board to board
        jz      do_the_blt
deal_with_host:
; determine if screen is host or dest and set up xlat flag accordingly.
; this is done because if this is true and translation is on then the gsp
; will need buffer space to do translation before or after performing the
; Rop3 so AllowedScanlines will have to be divided by 2
        xor     bx,bx                   ;assume memory to memory
        test    BBflags,SrcPresent      ;is there any kind of src ?
        jz      chk_dst_type
        cmp     ds:[si].bmType,0
        je      chk_dst_type
        or      bx,1
chk_dst_type:
        cmp     es:[di].bmType,0
        je      set_xlat_flag
        or      bx,1
set_xlat_flag:
if do_mem
        or      bx,bx                   ; If blit is not mem to mem
        jnz     not_m2m                 ;     then skip the blit
        cmp     es:[di].bmBitsPixel,4   ; If destination is 4 Bpp
        jz      not_m2m                 ;     then skip the blit
        cmp     es:[di].bmBitsPixel,8   ; If destination is 8 Bpp
        jz      check_color             ;     then Neko check
        test    BBflags,PatternPresent  ; If no brush is involved...
        jz      do_m2msc                ;     then perform the blit
        jmp     short not_m2m
check_color:
        cmp     si,di                   ; If bitmaps are different
        jnz     do_m2msc                ;     then do the blit
        mov     ax,es
        mov     dx,ds
        cmp     ax,dx                   ; If bitmaps are the same...
        jz      not_m2m                 ;     then skip the blit
do_m2msc:
        test    BBflags,NoHostBlit      ; If this Rop is flagged
        jnz     not_m2m                 ;     then skip the blit
        cCall   MemBLT                  ; Call Host M2M Code
        jc      not_m2m                 ; Jump if it croaked
        jmp     short BBltExit          ; Else we're done
endif
not_m2m:
        and     BBflags,NOT NoHostBlit  ; clear NoHostBlit flag
        and     OurPalMod,bx            ; initialized earlier

        cCall   CalcBBBMSizes           ; compute size of src and dest bitmaps

        mov     ax,DataBASE
        mov     ds,ax
        assumes ds,Data

        cCall   SetupGSPMemory2         ;ensure enough workspace for maps

        mov     ax,ds:OffScreenAddr
        mov     dx,ds:OffScreenAddr+2

do_the_blt:
        cCall   ManageBltMapTransfer

        jmp     short GoodExit

horrible_error:

        xor     ax,ax
        jmp     short BBltExit

GoodExit:
        mov     ax,1
BBltExit:

if      break_wdeb386
        int     1
endif

if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif

cEnd


;---------------------------------------------------------------------------;
; ManageBltMapTransfer -
;
;       On Entry:
;               dx:ax = GSP addr where src map goes
;               BBflags set to indicate it there is a source and/or a dest.
;---------------------------------------------------------------------------;
cProc   ManageBltMapTransfer,<NEAR,PUBLIC>

cBegin

        mov     firsttime,0

; On entry dx:ax contain address where source map should be downloaded to
; on GSP. See if there is any source data (source could be the screen),
; and initialialize the source address stack variable. Then do same for
; Gsp dest addr.


; Initialize Pointers
        mov     word ptr BBltSrcVars.BBGSPAddr,ax
        mov     word ptr BBltSrcVars.BBGSPAddr+2,dx
        mov     word ptr BBltDstVars.BBGSPAddr,ax
        mov     word ptr BBltDstVars.BBGSPAddr+2,dx

; Calculate Source
        test    BBflags,SRC_DATA                ; see if this action
        jnz     src_right                       ; involves a src map
        xor     cx,cx                           ; Assume SRC is screen (0)
        test    BBflags,SrcPresent              ; If we were correct
        jnz     flag_src_addr                   ;     then write out the addr
        not     cx                              ; Else set the SRC to NULL (-1)
flag_src_addr:
        mov     word ptr BBltSrcVars.BBGSPAddr,cx
        mov     word ptr BBltSrcVars.BBGSPAddr+2,cx
        jmp     source_done

src_right:
        mov     ax,AllowedScans
        cmp     DestIsBigger,1                  ;if dest psize is bigger we
        jne     buffer_calcs_ok                 ;need to pack source data
        mul     BBltSrcVars.BBExpandSize        ;at end of src buffer
        jmp     short convert_to_bits
buffer_calcs_ok:
        mul     BBltSrcVars.BBScanSize          ;calc start of gsp Dest. buffer
convert_to_bits:
; Convert to Bits
        mov     cx,3                            ;translate to bit addr
calc_bit_addr:
        shl     ax,1                            ;do 32 bit shl by 3
        rcl     dx,1
        loop    calc_bit_addr

; Calculate Offset Destination Address
        add     word ptr BBltDstVars.BBGSPAddr,ax
        adc     word ptr BBltDstVars.BBGSPAddr+2,dx
source_done:

; Calculate Destination
        test    BBflags,DEST_DATA OR SRC_DATA
        jnz     have_host_data
; No source or dest
        mov     num_scans_this_pass,0           ; Clear scans sent flag
        jmp     map_downloaded                  ; Jump direct to the blit

have_host_data:
        cmp     DestIsBigger,1  
        jne     start_blitting
; Put Expand padding before Src start
        mov     ax,AllowedScans
        mul     BBltSrcVars.BBScanSize          ; Calc true src size
; Convert to Bits
        mov     cx,3                            ;translate to bit addr
calc_bit_addr2:
        shl     ax,1                            ;do 32 bit shl by 3
        rcl     dx,1
        loop    calc_bit_addr2
        mov     bx,word ptr BBltDstVars.BBGSPAddr       ; Get Dest Start
        mov     cx,word ptr BBltDstVars.BBGSPAddr+2
        sub     bx,ax                                   ; Backup from dest
        sbb     cx,dx
        mov     word ptr BBltSrcVars.BBGSPAddr,bx       ; Set as new source
        mov     word ptr BBltSrcVars.BBGSPAddr+2,cx

start_blitting:

; main download/upload loop starts here
; first see how many scan lines we can do at once
calc_scans_this_pass:
; Get the number of scans remaining in AX
        mov     ax,BBltSrcVars.BBTotalScans             ; Get source scans
        sub     ax,BBltSrcVars.BBScansSent
        test    BBflags,SRC_DATA
        jnz     do_scans_check
        mov     ax,BBltDstVars.BBTotalScans             ; No source, get dest
        sub     ax,BBltDstVars.BBScansSent

do_scans_check:
        cmp     ax,AllowedScans
        jc      got_scan_cnt
        mov     ax,AllowedScans

got_scan_cnt:
        mov     num_scans_this_pass,ax

; if there is any source data, download it now  
download_src:
        test    BBflags,SRC_DATA                ;any src to download ?
        jz      download_dst

        lea     di,BBltSrcVars                  ;point to stack vars for src
        mov     cx,DOWNLOAD OR SRC_DATA
        cCall   TransferHostMap                 ;download src to GSP

download_dst:
        test    BBflags,DEST_DATA               ;any dst to download ?
        jz      map_downloaded
        lea     di,BBltDstVars                  ;point to stack vars for dst

; Save for pulling back later
        push    word ptr ss:[di].BBHostAddr+2
        push    word ptr ss:[di].BBHostAddr
        push    word ptr ss:[di].BBy
        push    word ptr ss:[di].BBScansSent

dst_addr_saved:
        mov     cx,DOWNLOAD OR DEST_DATA
        mov     ax,num_scans_this_pass
        cCall   TransferHostMap                 ;download dst to GSP

        pop     word ptr ss:[di].BBScansSent
        pop     word ptr ss:[di].BBy
        pop     word ptr ss:[di].BBHostAddr
        pop     word ptr ss:[di].BBHostAddr+2

map_downloaded:
        cmp     firsttime,0                     ;have we alreay done one pass?
        je      do_first_pass
        jmp     cont_bblt_action

do_first_pass:
        inc     firsttime
        mov     GSPflags,0
        les     di,lpDstDev
        mov     ax,word ptr es:[di].bmPlanes
        cmp     ax,101h
        je      chk_src_format
        or      GSPflags,DEST_NOT_MONO

chk_src_format:
        test    BBflags,SrcPresent
        jz      color_format_set
        lds     si,lpSrcDev
        mov     ax,word ptr [si].bmPlanes
        cmp     ax,101h
        je      color_format_set
        or      GSPflags,SRC_NOT_MONO

color_format_set:
        test    BBflags,PatternPresent  ;if no brush involved don't fetch it
        jz      skip_brush
        les     di,lpDrawMode           ;pointer to DRAWMODE data structure
        mov     cx,word ptr es:[di].TextColor
        mov     dx,word ptr es:[di].bkColor
        lds     si,lpPBrush             ; ds:si --> brush
        les     di,lpDstDev             ; es:di --> DstDev
        call    upload_brush
        mov     bh,bl                   ;put brush type into GSPflags
        shl     bh,1
        or      byte ptr GSPflags,bh
skip_brush:
        push    dx
        push    dx                      ; Background Color
        push    cx
        push    cx                      ; Foreground Color
pass_style:

        mov     ax,num_scans_this_pass  ;send num scans in buffer
        or      ax,ax                   ;if no memory involved then set
        jnz     num_scans_set           ;num scans to the yExt
        mov     ax,yExt

num_scans_set:
        push    ax
        push    GSPflags                ;pass GSPflags
        les     di,lpDrawMode           ;pointer to DRAWMODE data structure
        mov     ax,word ptr es:[di].bkColor
        push    ax
        push    ax
        mov     ax,word ptr es:[di].TextColor
        push    ax
        push    ax
        push    seg_Rop
        push    off_Rop
        push    yExt
        push    xExt
        push    SrcyOrg                         ;Y-origin on source bitmap
        push    SrcxOrg                         ;X-origin on source bitmap
        push    word ptr BBltSrcVars.BBGSPAddr+2; gsp - the src is here
        push    word ptr BBltSrcVars.BBGSPAddr
        push    DstyOrg                         ; Y-origin on destination bitmap
        push    DstxOrg                         ; X-origin on destination bitmap
        test    BBflags,DEST_DATA
        jnz     DestData

        push    0                               ; gsp - put dest data here
        push    0
        push    22
        push    StartBBltAction
        jmp     short do_dm_cmd                 ; dont wait for pullback

DestData:
        push    word ptr BBltDstVars.BBGSPAddr+2; gsp - put dest data here
        push    word ptr BBltDstVars.BBGSPAddr
        push    22
        push    StartBBltAction
        cCall   _dm_ret                         ; gsp to return
        jmp     short cleanup1
do_dm_cmd:
        cCall   _dm_cmd
cleanup1:
        add     sp,48
        jmp     short finish_band

cont_bblt_action:
        push    num_scans_this_pass
        push    1
        push    ContBBltAction

        test    BBflags,DEST_DATA               ;if no dest dat needs to be
        jz      do_dm_cmd1                      ;upoaded then dont wait for
        cCall   _dm_ret                         ;gsp to return
        jmp     short cleanup
do_dm_cmd1:
        cCall   _dm_cmd
cleanup:
        add     sp,6
        
finish_band:
        test    BBflags,SRC_DATA OR DEST_DATA   ;any dest. to download ?
        jz      this_action_done
        lea     di,BBltSrcVars
        test    BBflags,DEST_DATA               ;any dest. to download ?
        jz      band_complete

        lea     di,BBltDstVars                  ;point to stack vars for dest
        mov     cx,UPLOAD OR DEST_DATA          ;tell transfer to get some dest.
        mov     ax,num_scans_this_pass
        push    di
        cCall   TransferHostMap                 ;upload dest. from GSP
        pop     di

band_complete:
        mov     ax,ss:[di].BBTotalScans
        cmp     ax,ss:[di].BBScansSent
        jz      this_action_done
        jmp     calc_scans_this_pass
this_action_done:
MDTExit:

cEnd

;----------------------------------------------------------------------------
; TransferHostMap - downloads or uploads bitmap data to from the gsp. Handles
;                   crossing of 64k boundaries.
;   On Entry:
;       ss:di --> stack var struc "BBltStkVars" - (in debug.inc)
;       cx    =   flags indicating source or dest & up or down
;       ax    =   number of scans to transfer
;----------------------------------------------------------------------------

cProc   TransferHostMap,<NEAR,PUBLIC>,<ds,si>

cBegin
        mov     transfer_type,cx
        mov     transfer_size,ax
        mov     si,word ptr ss:[di].BBGSPAddr
        mov     off_GSPTempAddr,si
        mov     si,word ptr ss:[di].BBGSPAddr+2
        mov     seg_GSPTempAddr,si
        cmp     ss:[di].BBBackWards,0           ;do we have to do it PM style?
        jnz     send_backwards
        jmp     forward_xfer

;
; Backward Bitmap Upload
;
; This will take a few more steps since
; we streamlined the forward case
;
send_backwards:
        mov     dx,word ptr ss:[di].BBHostAddr+2; DX = HostSel
        mov     ax,ss:[di].BBy
        add     ax,ss:[di].BBTotalScans
        sub     ax,ss:[di].BBScansSent
find_bseg:
        sub     ax,ss:[di].BBScansPerSeg
        jle     bseg_found
        add     dx,ss:[di].BBSegIndex
        jmp     short find_bseg
bseg_found:
        add     ax,ss:[di].BBScansPerSeg        ; AX = EndLine
        xor     bx,bx                           ; Assume we bumped a seg
        cmp     dx,word ptr ss:[di].BBHostAddr+2
        jnz     bumped_a_seg                    ; Jump if we did
        mov     bx,ss:[di].BBy                  ; Else use current index
bumped_a_seg:
        sub     ax,bx                           ; AX = Xfer Size, BX = Index
        mov     ds,dx
        mov     si,word ptr ss:[di].BBHostAddr  ; DS:SI-->Top of cur seg
        mov     cx,bx
        mov     bx,ax
        jcxz    skip_bmul
        mov     ax,ss:[di].BBHostPitch
        mul     cx
        add     si,ax
skip_bmul:

        cmp     transfer_size,bx                ;is #lines left < #in seg?
        jge     save_bparams
        mov     bx,transfer_size                ;yes do last pass
save_bparams:
        sub     transfer_size,bx
        add     ss:[di].BBScansSent,bx

        mov     cx,transfer_size                ; If this is last xfer
        jcxz    xfer_it                         ;     then do it
        mov     ax,ss:[di].BBScanSize           ; Esle get Gsp Byte Pitch
        mul     cx                              ; Get this upload offset
        mov     cx,3
calc_data_addr:
        shl     ax,1                            ;convert num bytes remaining
        rcl     dx,1                            ;in gsp buffer to bits
        loop    calc_data_addr
        add     ax,off_GSPTempAddr              ;and form gsp addr of data
        adc     dx,seg_GSPTempAddr              ;we want this pass
        jmp     short bsend
xfer_it:
        mov     ax,off_GSPTempAddr
        mov     dx,seg_GSPTempAddr
bsend:
        mov     cx,bx                           ; CX = Lines to send
        cCall   RawXYTransfer

        cmp     transfer_size,0
        jnz     send_backwards
        jmp     xferexit

;
; Standard Forward Upload
;
forward_xfer:
        lds     si,ss:[di].BBHostAddr
        mov     cx,ss:[di].BBy
        jcxz    skip_mul
        mov     ax,ss:[di].BBHostPitch
        mul     cx
        add     si,ax
skip_mul:
        mov     cx,ss:[di].BBScansPerSeg
        sub     cx,ss:[di].BBy
        cmp     transfer_size,cx                ;is #lines left < #in seg?
        jge     save_params
        mov     cx,transfer_size                ;yes do last pass
save_params:
        sub     transfer_size,cx
        add     ss:[di].BBy,cx
        add     ss:[di].BBScansSent,cx

        mov     ax,off_GSPTempAddr
        mov     dx,seg_GSPTempAddr
        cCall   RawXYTransfer
        mov     off_GSPTempAddr,ax
        mov     seg_GSPTempAddr,dx              ;save new gsp addr

; Check for segment overrun
        mov     cx,ss:[di].BBScansPerSeg
        sub     cx,ss:[di].BBy
        jnz     new_fseg_done
        mov     ss:[di].BBy,0
        mov     cx,ss:[di].BBSegIndex
        add     word ptr ss:[di].BBHostAddr+2,cx
        
new_fseg_done:
        cmp     transfer_size,0
        jnz     forward_xfer

xferexit:

cEnd

;----------------------------------------------------------------------------;
; RawXYTransfer - download/upload bitmaps to 34010                                      ;
;
;       On Entry:
;                       DS:SI - address to download from or upload to
;                       ss:di - ptr to bitmaps local BBltStkVars
;                          CX - number of scans to download/upload
;                       DX:AX - GSPADDR to download to/upload from
;                       transfer_type - set to indicate upload or download
;       Assumptions:
;                       host map is less than 64k and does not cross
;                       segment boundary.
;       On Exit:
;                       DX:AX - next available GSPADDR (forward blit only)
;----------------------------------------------------------------------------;
cProc   RawXYTransfer,<NEAR,PUBLIC>
cBegin
        mov     bx,ss:[di].BBScanSize
        cmp     bx,ss:[di].BBHostPitch
        jnz     must_do_xy

;
; Linear Version of Transfer
;
        push    dx
        push    ax                              ; Save 340 Addr
        xchg    cx,dx
        xchg    bx,ax

        mul     dx                              ; Get Byte Length
        push    ax                              ; Save Byte Size

        push    ss:[di].BBSwizzle               ; Send swizzle flag
        push    ax                              ; Send byte size

        test    transfer_type,DOWNLOAD
        jz      do_linupload

        push    cx
        push    bx                              ; Send 340 Addr
        push    ds
        push    si                              ; Send Host Addr

        call    _synchronize                    ;make sure GSP is done with
        cCall   _host2gsp                       ;send the bitmaps

        jmp     short linraw_done

do_linupload:
        push    ds
        push    si                              ; Send Host Addr
        push    cx
        push    bx                              ; Send 340 Addr

        cCall   _gsp2host                       ;send the bitmaps

linraw_done:

        add     sp,12                           ;fix the stack
; Aftercalc Gsp
        pop     ax                              ; Get byte length
        xor     dx,dx
        mov     cx,3
aclinbits:
        shl     ax,1
        rcl     dx,1
        loop    aclinbits
        mov     bx,ax
        mov     cx,dx
        pop     ax                              ;recover original gsp addr
        pop     dx
        add     ax,bx
        adc     dx,cx                           ;add in number of bits sent
        jmp     no_aftercalc2

;
; XY Version of Transfer
;
must_do_xy:
        cmp     ss:[di].BBBackWards,0
        jnz     no_aftercalc
        push    dx                              ;save parms for next available
        push    ax                              ;calculation
        push    cx
no_aftercalc:

        push    ss:[di].BBSwizzle               ; Send swizzle flag
        push    8                               ; Say Psize is ByteSize
        push    cx                              ; yext
        push    ss:[di].BBScanSize              ; xext
        
        test    transfer_type,DOWNLOAD
        jz      do_upload

        push    0                               ; Dsty
        push    0                               ; Dstx
        push    0                               ; Srcy
        push    ss:[di].BBx                     ; Srcx
        mov     bx,ss:[di].BBScanSize
        shl     bx,3
        push    0
        push    bx                              ; Dptch
        push    dx
        push    ax                              ; Daddr
        push    0
        push    ss:[di].BBHostPitch             ; SPitch
        push    ds
        push    si                              ; Saddr

        call    _synchronize                    ;make sure GSP is done with
        cCall   _host2gspxy                     ;send the bitmaps

        jmp     short raw_done

do_upload:
        push    0                               ; Dsty
        push    ss:[di].BBx                     ; Dstx
        push    0                               ; srcy
        push    0                               ; srcx
        push    0                               ; make dpitch a long
        push    ss:[di].BBHostPitch
        push    ds
        push    si                              ; Daddr
        mov     bx,ss:[di].BBScanSize
        shl     bx,3
        push    0
        push    bx                              ; Spitch
        push    dx
        push    ax                              ; Saddr

        cCall   _gsp2hostxy                     ;send the bitmaps

raw_done:

        add     sp,32                           ;fix the stack
        cmp     ss:[di].BBBackWards,0
        jnz     no_aftercalc2
; Aftercalc Gsp
        mov     ax,ss:[di].BBScanSize
        shl     ax,3                            ;get number of bits sent
        pop     cx                              ;get num scans again
        mul     cx
        mov     bx,ax
        mov     cx,dx
        pop     ax                              ;recover original gsp addr
        pop     dx
        add     ax,bx
        adc     dx,cx                           ;add in number of bits sent
no_aftercalc2:
        
cEnd

;-----------------------------------------------------------------------------
;CalcBBBMSizes - calculates the size paramters of the source and dest bitmaps.
;
;       On Entry:
;                DS:SI = lpSrcDev
;                ES:DI = lpDstDev
;       On Exit:
;               BBltSrcVars and BBltDstVars initialized
;               Carry set if passed parameters show no lines to transfer
;
;-----------------------------------------------------------------------------
;

div_shift_table db      4,3,0,2,0,0,0,1,0,0,0,0,0,0,0,0
mul_shift_table db      0,1,0,2,0,0,0,3,0,0,0,0,0,0,0,4

cProc   CalcBBBMSizes,<NEAR,PUBLIC>,<ds,si,di>
cBegin
; initialize number scans to transfer for banding calc later
        mov     word ptr BBltSrcVars.BBTotalScans,0
        mov     word ptr BBltDstVars.BBTotalScans,0
        mov     word ptr BBltSrcVars.BBScansSent,0
        mov     word ptr BBltDstVars.BBScansSent,0
        mov     DestIsBigger,0

; Calculate Source Variables
        test    BBflags,SRC_DATA
        jz      src_calcs_done
; set ds:si = src bitmap
; set ss:bx = Source Stack Vars
        lea     bx,BBltSrcVars
        mov     dx,SrcxOrg
        mov     cx,SrcyOrg
        call    DevMap
src_calcs_done:

        test    BBflags,DEST_DATA
        jz      dest_calcs_done
; set ds:si = dest bitmap
        mov     si,es
        mov     ds,si
        mov     si,di
; set ss:bx = dest Stack Vars
        lea     bx,BBltDstVars
        mov     dx,DstxOrg
        mov     cx,DstyOrg
        call    DevMap
dest_calcs_done:

; if memory to memory and blt is backwards then indicate it
        mov     ax,BBflags
        and     ax,SRC_DATA OR DEST_DATA
        xor     ax,SRC_DATA OR DEST_DATA
        jnz     maps_ok
        mov     ax,word ptr lpSrcDev+2
        cmp     ax,word ptr lpDstDev+2
        jnz     maps_ok
        mov     ax,SrcyOrg
        cmp     ax,DstyOrg  
        jae     maps_ok 
        inc     BBltSrcVars.BBBackWards         ;indicate abnormal xfer
        inc     BBltDstVars.BBBackWards
        
maps_ok:
        test    BBflags,SrcPresent              ; If there is no source,
        jz      bmsize_calc_done                ;     then we're done
        lds     si,lpSrcDev
        xor     bh,bh
        xor     dh,dh
        mov     dl,ds:[si].bmBitsPixel          ; Get Src PSIZE
        mov     bl,es:[di].bmBitsPixel          ; Get Dst PSIZE
        cmp     bx,dx                           ; Cmp S,D
        jz      bmsize_calc_done                ; S=D : no extra space needed
        jg      expand_required                 ; S<D : expand buffer needed
        dec     DestIsBigger                    ; S>D : shrink buffer needed
        xchg    bx,dx
        dec     bx
        dec     dx
        add     bx,OFFSET mul_shift_table
        mov     cl,cs:[bx]                      ; Get Dest Multiply Shift
        mov     bx,OFFSET mul_shift_table
        add     bx,dx
        sub     cl,cs:[bx]                      ; Sub off Src Multiply Shift
        mov     ax,BBltDstVars.BBScanSize       ; Get unscaled source line
        shl     ax,cl                           ; Scale by expand factor
        mov     BBltDstVars.BBExpandSize,ax
        jmp     short bmsize_calc_done
expand_required:
        inc     DestIsBigger                    ; Set xtra space flag
        dec     bx
        dec     dx
        add     bx,OFFSET mul_shift_table
        mov     cl,cs:[bx]                      ; Get Dest Multiply Shift
        mov     bx,OFFSET mul_shift_table
        add     bx,dx
        sub     cl,cs:[bx]                      ; Sub off Src Multiply Shift
        mov     ax,BBltSrcVars.BBScanSize       ; Get unscaled source line
        shl     ax,cl                           ; Scale by expand factor
        mov     BBltSrcVars.BBExpandSize,ax

bmsize_calc_done:
        jmp     BBCBMSExit      

;----------------------------------------------------------------------------
;DevMap - Initialize Bitmap Stack Vars
;
;  Called with:
;       CX      Yorg
;       DX      Xorg
;       SS:BX   Bitmap Stack Vars
;       DS:SI   Bitmap stucture
;  Notes:
;       Prevserve ES,DI
;----------------------------------------------------------------------------
DevMap:
        push    es
        push    cx                      ;save Yorg

        mov     ss:[bx].BBSwizzle,0
        mov     ss:[bx].BBBackWards,0   ;assume normal xfer
        mov     ax,word ptr [si].bmPlanes
        cmp     ax,101h                 ;mono bitmap ?
        jne     swizzle_set1
        mov     ss:[bx].BBSwizzle,1

swizzle_set1:
        mov     al,ah
        xor     ah,ah
        mov     ss:[bx].BBPsize,ax

; Calculate the byte pitch of the WORD ALIGNED
; rectangle to be sent to GSP.
        dec     ax
        add     ax,OFFSET div_shift_table
        xchg    ax,bx
        mov     cl,cs:[bx]
        xchg    ax,bx

        mov     ax,dx
        add     ax,xExt
        dec     ax
        shr     dx,cl
        shr     ax,cl
        sub     ax,dx
        inc     ax
        shl     dx,1
        mov     ss:[bx].BBx,dx          ; word aligned byte offset to rect
        shl     ax,1
        mov     ss:[bx].BBScanSize,ax   ; byte pitch of rectangle to xfer

        mov     ax,[si].bmWidthBytes
        mov     ss:[bx].BBHostPitch,ax
        mov     ax,yExt
        mov     ss:[bx].BBTotalScans,ax
        mov     ax,word ptr [si].bmBits
        mov     word ptr ss:[bx].BBHostAddr,ax
        mov     ax,word ptr [si].bmBits+2
        mov     word ptr ss:[bx].BBHostAddr+2,ax

        mov     ax,[si].bmSegmentIndex
        mov     ss:[bx].BBSegIndex,ax
        or      ax,ax
        jnz     huge_bitmap
        mov     ss:[bx].BBScansPerSeg,7fffh
        pop     cx
        mov     ss:[bx].BBy,cx
        jmp     short DevMExit

huge_bitmap:
        mov     dx,[si].bmScanSegment
        mov     ss:[bx].BBScansPerSeg,dx
        pop     cx
find_huge_seg:
        sub     cx,dx
        jc      huge_seg_found
        add     word ptr ss:[bx].BBHostAddr+2,ax
        jmp     short find_huge_seg
huge_seg_found:
        add     cx,dx
        mov     ss:[bx].BBy,cx

DevMExit:
        pop     es
        ret

BBCBMSExit:

cEnd

;----------------------------------------------------------------------------
;SetupGSPMemory2 - calculate the amount of source or dest. bitmap that
;                 will fit in gsp offscreen workspace in a single pass
;----------------------------------------------------------------------------

cProc   SetupGSPMemory2,<NEAR,PUBLIC>,<>
        assumes ds,Data
cBegin
        mov     ax,ds:OffScreenSize             ;get the available memory
        mov     dx,ds:OffScreenSize+2           ;
        or      dx,dx
        jz      bitsizeok
        xor     dx,dx
        mov     ax,-1                           ;Maximum xfer size = 0xFFFF
bitsizeok:
        xor     bx,bx
        test    BBflags,SRC_DATA
        jz      calc_space_needed
        mov     bx,BBltSrcVars.BBScanSize       ;source buffer must be big
        cmp     DestIsBigger,1                  ;enough to expand to dest's
        jnz     calc_space_needed               ;pixel size
        mov     bx,BBltSrcVars.BBExpandSize     ;calculate space needed for
calc_space_needed:
        test    BBflags,DEST_DATA
        jz      mem_set
        cmp     DestIsBigger,0                  ;if not doing a shrink
        jge     dest_mem_ok                     ;    then we don't need exbuf
        add     bx,BBltDstVars.BBExpandSize
        jmp     short mem_set
dest_mem_ok:
        add     bx,BBltDstVars.BBScanSize       ;else add one dest scanline
mem_set:                                
        div     bx                              ;now AX has nbr of lines
                                                ;allowed per pass of BLT
        mov     cx,ax                           ;get it into CX
;
SGMSaveAllowedLines:
        cmp     OurPalMod,1                     ;if scrn is source or dest and
        jne     set_scan_num                    ;we are xlating then we
                                                ;need to halve buffer size
        shr     cx,1                            ;to give gsp room to xlate

set_scan_num:
        mov     word ptr AllowedScans,cx
        assumes ds,nothing      
cEnd
        

;----------------------------------------------------------------------------;
; ValidateBlt - perform any validation required on user passed parms.        ;
;
;       On Entry:
;               Requires DS:SI point to src device bitmap structure;
;               Requires ES:DI point to dest. device bitmap structure;
;       On Exit:
;               AX = 0, success
;               Carry flag set if fatal error, else
;               AX = 1 if recoverable error
;----------------------------------------------------------------------------;

cProc   ValidateBlt,<NEAR,PUBLIC>
cBegin
        test    BBflags,PatternPresent  ;if no brush involved
        jz      brush_spec_ok
;  Rop involves a brush, make sure we have a valid one
        push    es
        les     bx,lpPBrush
        mov     ax,es
        or      ax,bx
        jnz     brush_ptr_exists
        pop     es
        jmp     fatal_1error
brush_ptr_exists:
        mov     bl,es:[bx]              ;get brush type
        cmp     bl,BS_HOLLOW            ;q:is brush hollow?
        pop     es
        jz      fatal_1error            ;y: Exit with error
brush_spec_ok:       
        mov     bx,seg_Rop
        or      bh,bh                   ;Outside the legal range?
        jnz     fatal_1error            ;  Yes, ignore it

        test    BBflags,SrcPresent      ;need to validate source ?
        jz      validate_dest           ;nope

        mov     ax,ds
        or      ax,si
        jz      fatal_1error

        mov     ax,[si]
        or      ax,ax
        jnz     validate_dest
        or      BBflags,SRC_DATA
validate_dest:
        mov     ax,es
        or      ax,di
        jz      fatal_1error
        mov     ax,es:[di]
        or      ax,ax
        jnz     devices_good
        or      BBflags,DEST_DATA
        jmp     short devices_good
fatal_1error:
        stc
        jmp     short validate_exit
devices_good:

; - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - ;
;       GDI doesn't do input clipping.  The source device must be clipped
;       to the device limits, otherwise an exception could occur while in
;       protected mode.
;
;       The destination X and Y, and the extents have been clipped by GDI
;       and are positive numbers (0-7FFFh).  The source X and Y could be
;       negative.  The clipping code will have to check constantly for
;       negative values.
; - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - ;

input_clipping:
input_clip_x:

        mov     cx,xExt                 ;X extent will be used a lot
        mov     dx,yExt                 ;Y extent will be used a lot

        test    BBflags,SrcPresent      ;Is there a source?
        jz      input_clip_chk_null_blt ;No source, no input clipping needed

        mov     ax,SrcxOrg              ;Will need source X org
        mov     bx,[si].bmWidth         ;Maximum allowable is width_bits-1

        or      ax,ax                   ;Any left edge overhang?
        jns     input_clip_rgt_edge     ;  No, left edge is on the surface


;       The source origin is off the left hand edge of the bitmap surface.
;       Move both the source and destination origins right by the amount
;       of the overhang and also remove the overhang from the extent.
;
;       There is no need to check for the destination being moved off the
;       right hand edge of the device's surface since the extent would go
;       zero or negative were that to happen.


        add     cx,ax                   ;Subtract overhang from X extent
        js      parameter_error                 ;Wasn't enough, nothing to BLT

        sub     DstxOrg,ax              ;Move destination left
        xor     ax,ax                   ;Set new source X origin

        mov     SrcxOrg,ax


;       The left hand edge has been clipped.  Now clip the right hand
;       edge.  Since both the extent and the source origin must be
;       positive numbers now, any sign change from adding them together
;       can be ignored if the comparison to bmWidth is made as an
;       unsigned compare (maximum result of the add would be 7FFFh+7FFFh,
;       which doesn't wrap past zero).


input_clip_rgt_edge:
        add     ax,cx                   ;Compute right edge + 1
        sub     ax,bx                   ;Compute right edge overhang
        jbe     input_clip_save_xext    ;No overhang
        sub     cx,ax                   ;Subtract overhang from X extent
        js      parameter_error                 ;Wasn't enough, nothing to BLT

input_clip_save_xext:

        mov     xExt,cx                 ;Save new X extent


;       Now clip the Y coordinates.  The procedure is the same and all
;       the above about positive and negative numbers still holds true.


input_clip_y:

        mov     ax,SrcyOrg              ;Will need source Y org
        mov     bx,[si].bmHeight        ;Maximum allowable is height-1
        or      ax,ax                   ;Any top edge overhang?
        jns     input_clip_btm_edge     ;  No, top is on the surface


;       The source origin is off the top edge of the device surface.
;       Move both the source and destination origins down by the amount
;       of the overhang, and also remove the overhang from the extent.
;
;       There is no need to check for the destination being moved off
;       the bottom of the device's surface since the extent would go
;       zero or negative were that to happen.


        add     dx,ax                   ;Subtract overhang from Y extent
        js      parameter_error                 ;Wasn't enough, nothing to BLT

        sub     DstyOrg,ax              ;Move destination down
        xor     ax,ax                   ;Set new source Y origin

        mov     SrcyOrg,ax


;       The top edge has been clipped.  Now clip the bottom edge. Since
;       both the extent and the source origin must be positive numbers
;       now, any sign change from adding them together can be ignored if
;       the comparison to bmWidth is made as an unsigned compare (maximum
;       result of the add would be 7FFFh+7FFFh, which doesn't wrap thru 0).


input_clip_btm_edge:

        add     ax,dx                   ;Compute bottom edge + 1
        sub     ax,bx                   ;Compute bottom edge overhang
        jbe     input_clip_save_yext            ;No overhang

        sub     dx,ax                   ;Subtract overhang from Y extent
        js      parameter_error                 ;Wasn't enough, nothing to BLT

input_clip_save_yext:

        mov     yExt,dx                 ;Save new Y extent

input_clip_chk_null_blt:

        or      cx,cx
        jz      parameter_error                 ;X extent is 0

        or      dx,dx
        jz      parameter_error                 ;Y extent is 0

input_clip_end:

        xor     ax,ax
        jmp     short validate_exit

parameter_error:
        mov     ax,1

validate_exit:              
cEnd


subttl          Get Raster Op  
page +
cProc           GetRop,<NEAR,PUBLIC>
cBegin
        assumes ds,Data
        mov     dx,seg_Rop              ;get the raster op code into DX
        or      dl,dl                   ;do we have a "complement" ROP?
                                        ;(is ROP code above 80h, ie: is a
                                        ; sign bit set?)
        jns     CRADGotRop              ;no, we use the ROP as is
        not     dl                      ;otherwise complement the ROP code
CRADGotRop:
        mov     si,dx                   ;
        add     si,DataOFFSET BBltRopTable
                                        ;add on the table base offset
;
;Now DS:SI points to the first byte of the ROP table entry.
;DX still contains the ROP code.
;
        lodsb                           ;get the length and operands present
        and     al,0f8h                 ;isolate the operands & no SC flag
        jnz     CRADCheckTrailingNOT    ;if there are operands, continue
        xor     ax,ax                   ;set error return code
        stc                             ;flag an error
        jmp     short CRADExit          ;and get out now
;
CRADCheckTrailingNOT:
;
        or      byte ptr BBflags,al             ;save the operands present
;
CRADGetDrawModeColours:
;
CRADExit:
cEnd
;

sEnd            Code
end

