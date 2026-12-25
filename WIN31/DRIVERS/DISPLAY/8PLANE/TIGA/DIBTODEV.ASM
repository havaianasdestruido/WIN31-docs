;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: DIBTODEV.ASM                                                    ;
;                                                                        ;
;  This module contains routines associated with Device Independent      ;
;  Bitmaps. The following routines are defined here:                     ;
;                                                                        ;
;  DIBScreenBlt    -                                                     ;
;  IntersectRects  -                                                     ;
;                                                                        ;
;------------------------------------------------------------------------;
; 01/31/91 - Fixed UAE caused by preclipping of RLE DIBs - J.G.Littleton ;
; 03/07/91 - Removed savescreen refs - JGL                               ;
; 05/01/91 - Added extra check to clipped BMP's          - MAD           ;
;------------------------------------------------------------------------;

break_wdeb386  equ 0
        page    ,132
.286c
        .xlist
incDrawMode equ 1               ;include drawmode defs from gdidefs.inc
        include cmacros.inc
        include gdidefs.inc
        include macros.mac
        include tiga.INC
        include externs.INC
        include debug.inc
        .list

;----------------------------------------------------------------------------;
; define the equates and externAs here.                              ;
;----------------------------------------------------------------------------;

    externA     __NEXTSEG   ; offset to next segment

MAP_IS_HUGE equ 10000000b   ; source maps spans segments
COLOR_BLT   equ 01000000b   ; the screen is a color device

;----------------------------------------------------------------------------;

        externA ScreenSelector          ; video segment address

createSeg   _DIMAPS,DIMapSeg,word,public,code
sBegin  DIMapSeg
        assumes cs,DIMapSeg
        assumes ds,Data
        assumes es,nothing

        externNP    ValidateDIB     ;in dibhdlr.asm
        externNP    CalcBMSizes
        externNP    SetupGSPMemory
        externNP    RawDataTransfer
        externNP    TransferNormalMap
        externNP    DownloadRLEMap
        externNP    CalcHeaderSize

cProc   DIBScreenBlt,<FAR,PUBLIC,WIN,PASCAL>,<es,si,di>
        parmD   lp_pdevice      ;pointer to device structure
        parmW   ScrXorg         ;Screen origin X coordinate
        parmW   ScrYorg         ;Screen origin Y coordinate
        parmW   StartScan       ;in the DIB
        parmW   NumScan         ;number of scans to blt
        parmD   lpClipRect      ;the clipping rectangle on the surface
        parmD   lpDrawMode      ;pointer to draw mode structure
        parmD   lp_bits         ;pointer to DI bits
        parmD   lp_bi           ;pointer to bitmap info block
        parmD   dwColorInfo     ;Conversion Xlate table

        include dibhdlr.inc     ;define local vars common to all dib code
        localV  actual_rect,8   ;storage for the actual rectangle
        localW  save_bmHeight
        localW  save_bmWidth
cBegin

if  trace_entries
        push    ax
        mov     ax,0E00h+techar_dibtodev
        int 10h
        pop ax
endif
if  break_wdeb386
        int 1
endif

;------------------------------------------------------------------------;
;  Do with a few validations:                                            ;
;   - pointer to bits must not be NULL                                   ;
;   - destination must be a device and not a bitmap                      ;
;   - calc actual blt rect on the screen. This has to be clipped         ;
;     against the clip rectangle and can't be empty                      ;
;------------------------------------------------------------------------;
        cld

        les di,lp_pdevice               ;get the pdevice structure
        assumes es,nothing

        lds     si,lp_bi                ;get pointer to the DIB info header
;------------------------------------------------------------------------;
;  Use DIB height:width as the Pdevice h:w, saving the real pdevice      ;
;  parms so they can be restored when we're done.                        ;
;------------------------------------------------------------------------;
        mov     bx,es:[di].bmHeight     ;get pdevice height
        mov     save_bmHeight,bx        ;save it
        mov     bx,wptr [si].biHeight   ;get DIB height
        mov     es:[di].bmHeight,bx     ;update pdevice struct
        mov     bx,es:[di].bmWidth      ;save pdevice width
        mov     save_bmWidth,bx         ;save it
        mov     bx,wptr [si].biWidth    ;get DIB width
        mov     es:[di].bmWidth,bx      ;update pdevice struct
;------------------------------------------------------------------------;
;  Make sure DIB pointer is valid                                        ;
;------------------------------------------------------------------------;
        mov     ax,off_lp_bits
        mov     bx,seg_lp_bits
        mov     cx,ax
        or      cx,bx                   ;q: DIB pointer NULL?
        jz      parameter_error_relay   ;y: parameter error...
        mov     wptr HostDIBAddr,ax     ;n: save pointer for use later
        mov     wptr HostDIBAddr+2,bx
; test for target to be a screen
        mov     cx,es:[di].bmType       ;q: is this the screen?
        jcxz    parameter_error_relay   ;n: can't support memory bitmaps here
; go verify some of the passed parameters
        cCall   ValidateDIB
        jc      parameter_error_relay
        mov     ColorsUsed,ax
; go calculate the size of the passed bitmap
        mov     cx,NumScan
        mov     ax,StartScan                
        mov     OurSetGet,SET_CODE
        cCall   CalcBMSizes
        jnc     sizeok

parameter_error_relay:
        jmp     parameter_error

sizeok:
        cCall   CalcHeaderSize
        cmp     seg_lpClipRect,0        ;any clipping rectangle?
        jne     have_clip_rect
        jmp     DTDNoCliprect           ;nope, continue
have_clip_rect:

; fill in the actual rectangle coordinates

        mov     ax,ScrYorg              ; starting Y on the surface
        add     ax,wptr [si].biHeight   ; bottom can is exclusive
        sub     ax,StartScan            ; last scan on the BLT RECT on surface
        mov     actual_rect.bottom,ax
        sub     ax,DIBSrcVars.NumScans  ; the number of can in the blt area
        mov     actual_rect.top,ax
        mov     ax,ScrXorg              ; the left edge of the rectangle
        mov     actual_rect.left,ax
        add     ax,wptr [si].biWidth    ; the width of the dib,right is excl.
        mov     actual_rect.right,ax


; the following routine will do the clipping and return the clipped rectangle
; coordinates in an area pointed by DS:SI.
; Also, AX --  will have number if scans clipped from the bottom
;       BX --  no of pels clipped from the left

        les     di,lpClipRect           ; es:[di] points to the clip rectangle
        lea     si,actual_rect          ; save the actual rectangle here
        smov    ds,ss
        cCall   IntersectRects          ; find out intersection
        jc      parameter_error_relay   ; nothing to blt
        test    DIBflags,SRC_IS_RLE
        jnz     this_seg_ok
    ;
        mov     cx,ScrYorg
        add     cx,bx
        mov     Yorg,cx
        add     bx,ax                    ;throw away clipped portion
        sub     DIBSrcVars.NumScans,bx
        sub     Yext,bx
        sub     scans_copied,bx
        jle     parameter_error_relay

chk_this_seg:                        ;calculate seg to start in
        cmp     ax,DIBSrcVars.NumScansThisSeg
        ja      seg_not_right
        mul     DIBSrcVars.ScanSize
        add     word ptr DIBSrcVars.HostAddr,ax
        jmp     short this_seg_ok

seg_not_right:
        mov bx,word ptr DIBSrcVars.HostAddr 
        mov word ptr DIBSrcVars.HostAddr,0
        mul DIBSrcVars.ScanSize         ;convert num scans clipped to bytes
        not bx
        inc bx
        or  bx,bx
        jnz sub_first_seg
        dec dx
        jmp short chk_nxt_seg
sub_first_seg:
        sub ax,bx                   ;subtract number of bytes in first seg
        sbb dx,0            
chk_nxt_seg:
        add word ptr DIBSrcVars.HostAddr+2,__NEXTSEG
        cmp dx,1
        ja  another_seg
        jb  mk_new_offset
        or  ax,ax
        jz  this_seg_ok
another_seg:
        dec dx
        jmp short chk_nxt_seg
mk_new_offset:
        mov word ptr DIBSrcVars.HostAddr,ax

this_seg_ok:

        lds si,lpClipRect       ;DS:SI --> clipping rect
        lodsw                   ;get starting X
        mov     dx,ax           ;into DX
        lodsw                   ;get starting Y
        mov     cx,ax           ;into CX
        lodsw                   ;get ending X
        mov     bx,ax           ;into BX
        lodsw                   ;get ending Y into AX
        push    ax              ;send the clip rectangle
        push    bx              
        push    cx              
        push    dx              
        mov     ax,4
        push    ax              ;send argument length = 4
        mov ax,SetClippingRect      ;send command
        push    ax
        cCall   _dm_cmd             ;
        add sp,12               ;fix the stack

DTDNoCliprect:

; get buffer size available on gsp

        mov ax,DataBASE
        mov ds,ax
        assumes ds,Data

        mov cx,SizeHeader
        add cx,SizeConvInfo
        cCall   SetupGSPMemory      ;ensure enough workspace for maps

; download the dib header

        mov     cx,SizeHeader       ;download the DIB header
        mov     ax,OffScreenAddr
        mov     dx,OffScreenAddr+2
        mov     word ptr GSPDIBAddr,ax
        mov     word ptr GSPDIBAddr+2,dx
        mov     transfer_type,DOWNLOAD
        lds     si,lp_bi
        assumes ds,nothing

        cCall   RawDataTransfer     ;ds:si still set to DIB from above

        mov firsttime,0
        mov straddle_amount,0   

; On entry dx:ax contain address where source map should be downloaded to
; on GSP. 

        mov word ptr DIBSrcVars.GSPAddr,ax
        mov word ptr DIBSrcVars.GSPAddr+2,dx

        mov ax,ss
        mov es,ax               ;es will point to locals on stack


; main download  loop starts here
; first see how many scan lines we can do at once

calc_scans_this_pass:
        mov     ax,DIBSrcVars.NumScans      ;tell gsp number of scans
        cmp     ax,AllowedScans
        jbe     got_scan_cnt
        mov     ax,AllowedScans
got_scan_cnt:

        mov num_scans_this_pass,ax

download_src:

        lea di,DIBSrcVars           ;point to stack vars for src
        mov cx,DOWNLOAD OR SRC_DATA     ;

        test    DIBflags,SRC_IS_RLE
        jnz     do_rle_xfer
        mul     es:[di].ScanSize        ;determine max # bytes to
        cCall   TransferNormalMap       ;download src to GSP
        jmp short map_downloaded

do_rle_xfer:

        mov ax,AllowedScans
        mul es:[di].ScanSize        ;determine max # bytes to
        cCall   DownloadRLEMap          ;that will fit
        mov num_scans_this_pass,ax      ;save number actually downloaded

map_downloaded:

        push    es              ;hosed by AI

        cmp firsttime,0             ;have we alreay done one pass?
        jne cont_dib_action

        les di,lpDrawMode               

        inc firsttime
        push    word ptr DIBSrcVars.GSPAddr+2       ;gsp - the src is here
        push    word ptr DIBSrcVars.GSPAddr
        push    word ptr GSPDIBAddr+2
        push    word ptr GSPDIBAddr
        mov ax,word ptr es:[di].bkColor+2
        push    ax
        mov ax,word ptr es:[di].bkColor
        push    ax
        mov ax,es:[di].Rop2
        push    ax
        mov ax,es:[di].bkMode
        push    ax
        push    num_scans_this_pass
        push    scans_copied
        push    StartScan
        push    Yext
        push    Xext
        test    DIBflags,SRC_IS_RLE    ;TMP CODE
        jz      yorg_not_rle           ;TMP CODE
        push    ScrYorg                ;TMP CODE
        jmp     cont_pushargs
yorg_not_rle:                      ;TMP CODE
        push    Yorg               
cont_pushargs:
        push    ScrXorg        

        push    15

        push    StartDIBToDev

        cCall   _dm_ret     

        add sp,34

        jmp short check_return_val

cont_dib_action:

        push    num_scans_this_pass
        push    1
        push    ContDIBToDev

        cCall   _dm_ret
        add sp,6
    

check_return_val:
        pop es
        lea di,DIBSrcVars

        sub es:[di].NumScans,ax
        jz  this_action_done
        jmp calc_scans_this_pass

this_action_done:
    
        mov ax,scans_copied
        jmp short DIScreenBlt_Ret

parameter_error:
        xor ax,ax
DIScreenBlt_Ret:
        cwd
; restore original pdevice values
        les di,lp_pdevice           ; get the pdevice structure
        mov bx,save_bmHeight
        mov es:[di].bmHeight,bx     ;save dev parms passed
        mov bx,save_bmWidth
        mov es:[di].bmWidth,bx      ;save dev parms passed

if  trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif

cEnd


;----------------------------------------------------------------------------;
; The following routine find the interection of two rectangles.              ;
;                                                                            ;
; ES:DI   ---   points to a clipping rectangle                               ;
; DS:SI   ---   points to a source rectangle                                 ;
;                                                                            ;
; Returns:                                                                   ;
;       rectangle pointed by ES:DI is not touched                            ;
;       DS:SI points to intersected rectangle                                ;
;       AX has no of scans clipped off the bottom (if any clip)              ;
;       BX has no of pels clipped off the top (if any)                       ;
;       Carry flag set if source completely clipped                          ;
;----------------------------------------------------------------------------;
cProc   IntersectRects,<NEAR,PUBLIC>
cBegin
; clip the top
        mov ax,[si].top
        mov bx,es:[di].top
        sub ax,bx
        mov cx,ax           ; save the amount of clip
        cwd
        not dx
        and ax,dx
        add ax,bx           ; get the max of the two
        not dx
        and cx,dx
        neg cx          ; make it positive
        mov bx,cx           ; have for return in bx
        mov [si].top,ax     ; save it
        push    bx

; clip the right

        mov ax,[si].right
        mov bx,es:[di].right
        min_ax  bx                              ; the intrsct is the min of 2
        mov [si].right,ax

; now  clip the bottom taking care to remember amount clipped

        mov ax,[si].bottom      
        mov bx,es:[di].bottom
        sub ax,bx                               ; if we do clip |ax| has amount of clip
        mov cx,ax                               ; save amount of clip
        cwd                                     ; DX = 0, if no clipping
        and ax,dx
        add ax,bx                               ; ax has minimum
        not dx
        and cx,dx                               ; cx has amount of clip
        mov [si].bottom,ax                      ; save

        push    cx                              ; save amount of clip at bottom

; now clip the left,

        mov ax,[si].left
        mov bx,es:[di].left
        max_ax  bx
        mov [si].left,ax        ; save new left
        pop ax          ; get back amount clipped on bottom 
        pop bx          ; get back amount clipped on top

; coud be possible that left > right or top > bottom this means that the
; rectangle was clipped in totality
    
        mov cx,[si].left
        cmp cx,[si].right
        ja  clip_error

check_total_clip_in_y:

        mov cx,[si].top
        cmp cx,[si].bottom
        ja  clip_error
        clc
        jmp short IntersectRectsRet
clip_error:
        stc
IntersectRectsRet:
cEnd

sEnd    DIMapSeg

    end


