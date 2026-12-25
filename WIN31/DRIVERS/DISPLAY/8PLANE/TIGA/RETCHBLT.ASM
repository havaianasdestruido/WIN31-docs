;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: STRETCH.ASM                                                     ;
;                                                                        ;
;------------------------------------------------------------------------;
; 06/14/91  Changed to not reference bitblt stack vars def         mda   ;
; 06/14/91  Disabled mono case                                     mda   ;
; 06/17/91  Fixed check for ROP CC                                 mda   ;
; 08/15/91  Aborts on shrinks, neg coords, and expands and munge   mad   ;
; 08/16/91  Re-enable color expands                                mad   ;
; 08/19/91 - Operation flag set for call optomization              JGL   ;
; 01/08/92  Abort on 'same on X' - Recode of upload section        mad   ;
;------------------------------------------------------------------------;
fail_stretchblt     equ     0
break_wdeb386       equ     0
break_symdeb        equ     0
;
page            ,132
title           TIGA StretchBLT Routine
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
;-----
        externFP TranslateBrush         ;translates the brush
        externFP TranslateTextColor     ;translates text colors
        externA __NEXTSEG
;-----
;
subttl          Data Declarations
page +
sBegin          Data
;
externB         PaletteModified                 ;0ffh if palette modified
externD         GspPatternBuff

;-----
;
sEnd            Data
;
;
subttl          External Declarations
page +
sBegin          Code
assumes         cs,Code
assumes         ds,Data
;
externW         _cstods                         ;in colour.ASM
externNP        upload_brush
;
page +
cProc           StretchBlt,<FAR,PUBLIC>,<si,di>

        parmD   lpDstDev                ;pointer to destination's PDEVICE
        parmW   DstxOrg                 ;X-origin on destination bitmap
        parmW   DstyOrg                 ;Y-origin on destination bitmap
        parmW   DstxExt                 ;dest. length in X
        parmW   DstyExt                 ;dest. length in Y
        parmD   lpSrcDev                ;pointer to source's PDEVICE
        parmW   SrcxOrg                 ;X-origin on source bitmap
        parmW   SrcyOrg                 ;Y-origin on source bitmap
        parmW   SrcxExt                 ;source length in X
        parmW   SrcyExt                 ;source length in Y
        parmD   Rop                     ;tertiary raster operation code
        parmD   lpPBrush                ;pointer to physical brush
        parmD   lpDrawMode              ;pointer to DRAWMODE data structure
        parmD   lpClipRect              ;pointer to clipping rectangle

        localV  BltSrcVars,%(SIZE BBltStkVars)
        localV  BltDestVars,%(SIZE BBltStkVars)
        localW  AllowedScans
        localW  firsttime
        localW  SBflags
        localW  GSPflags
        localW  num_scans_this_pass
        localW  transfer_type
        localW  transfer_size
        localD  GSPTempAddr
        localW  OurColorFormat
        localW  DestIsBigger
        localW  OurPalMod
;
cBegin
if      trace_entries
        push    ax
        mov     ax,0e00h+"s"
        int     10h
        mov     ax,0e00h+"t"
        int     10h
        mov     ax,0e00h+"r"
        int     10h
        mov     ax,0e00h+"e"
        int     10h
        mov     ax,0e00h+"t"
        int     10h
        mov     ax,0e00h+"c"
        int     10h
        mov     ax,0e00h+"h"
        int     10h
        pop     ax
endif

if      break_wdeb386
        int     1
endif

if fail_stretchblt
        jmp     AbortStretchBlt
endif
        mov     eLastOp,OP_STRETCHBLT

        cld                             ;set direction forward

        mov     SBflags,0               ;initialize the flags
        mov     OurPalMod,0  

        mov     ax,word ptr ePSize
        mov     OurColorFormat,ax

        assumes ds,Data

; Abort on any rop other than replace
        mov     dx,seg_Rop              ; get the raster op code into DX
        cmp     dx,0CCh                 ; abort if not copy 
        jnz     AbortStretchBlt

; Abort on negative destination coords
        cmp     DstxOrg,0
        jl      AbortStretchBlt         ; can't handle neg
        cmp     DstyOrg,0
        jl      AbortStretchBlt         ; can't handle neg

; Abort on 'shrinks'
        mov     ax,SrcyExt
        cmp     ax,DstyExt
        jg      AbortStretchBlt
        cmp     ax,0
        jl      AbortStretchBlt
        mov     ax,SrcxExt
        cmp     ax,DstxExt
        jge     AbortStretchBlt
        cmp     ax,0
        jl      AbortStretchBlt

        push    ds
        mov     ds,cs:_cstods
        cmp     PaletteModified,0ffh    ; was the palette modified
        pop     ds
        jz      AbortStretchBlt         ; abort if translate required
   
        les     di,lpDstDev
        lds     si,lpSrcDev

        mov     ax,es
        or      ax,di
        jz      AbortStretchBlt         ; abort if null destination
        or      SBflags,DstPresent
         
        mov     ax,ds
        or      ax,si
        jz      AbortStretchBlt         ; abort if null source
        or      SBflags,SrcPresent
         
        mov     ax,es:[di].bmType       ; get the type of the device
        or      ax,ax
        jz      AbortStretchBlt         ; abort if destination is memory
        
        mov     ax,ds:[si].bmType       ; get the type of the device
        or      ax,ax
        jnz     ContStretchBlt
        or      SBflags,SRC_DATA

ContStretchBlt:
if      trace_entries
        push    ax
        mov     ax,0e00h+"Y"
        int     10h
        pop     ax
endif

        mov     DestIsBigger,0
        mov     al,ds:[si].bmBitsPixel
        mov     bl,es:[di].bmBitsPixel
        cmp     bl,1
        jz      AbortStretchBlt
        cmp     al,bl
        jg      AbortStretchBlt
        jz      SetClipRect
        mov     DestIsBigger,1
        jmp     short SetClipRect

AbortStretchBlt:
        mov     ax,-1
        jmp     StretchBltExit

SBGoodExit:
        mov     ax,1
        jmp     StretchBltExit

if      break_wdeb386
        int     1
endif

SetClipRect:
        test    SBflags,SRC_DATA OR DEST_DATA
        jz      CheckClipRect
;        jmp     AbortStretchBlt

CheckClipRect:
        cmp     seg_lpClipRect,0                ;any clipping rectangle?
        jnz     ClipRectExists
        jmp     MakeCall
ClipRectExists:        
        lds     si,lpClipRect                   ;DS:SI --> clipping rect
        assumes ds,nothing
        lodsw                                   ;get starting X
        mov     dx,ax                           ;into DX
        lodsw                                   ;get starting Y
        mov     cx,ax                           ;into CX
        lodsw                                   ;get ending X
        mov     bx,ax                           ;into BX
        lodsw                                   ;get ending Y into AX
        assumes ds,Data
        cmp     bx,dx                           ;is clip window = 0?
        jbe     SBGoodExit                      ;yes, leave successfully
        cmp     ax,cx                           ;is clip window = 0?
        jbe     SBGoodExit                      ;yes, leave successfully
        dec     ax                              ;clip rect is 1 too big
        push    ax                              ;send the clip rectangle
        dec     bx                              ;clip rect is 1 too big
        push    bx                              ;
        push    cx                              ;
        push    dx                              ;
        push    4                               ;send argument length = 4
        push    SetClippingRect                 ;send command
        cCall   _dm_cmd                         ;
        add     sp,12                           ;fix the stack

        lds     si,lpSrcDev
        les     di,lpDstDev

        test    SBflags,SRC_DATA
        jnz     MemorySource

        push    SrcyOrg                 ;Y-origin of source bitmap
        push    SrcxOrg                 ;X-origin of source bitmap
        push    0
        push    0
        jmp     ContCall

MemorySource:
        cCall   CalcBMSizesSB           ; compute size of src and dest bitmaps

        push    ds
        mov     ax,DataBASE
        mov     ds,ax
        assumes ds,Data

        mov     ax,eHRes
        xor     bx,bx
        mov     bl,ePSize
        mul     bx
        mov     word ptr BltDestVars.BBScanSize,ax

        cCall   SetupGSPMemorySB        ;ensure enough workspace for maps

        mov     ax,OffScreenAddr
        mov     dx,OffScreenAddr+2
        pop     ds

; On entry dx:ax contain address where source map should be downloaded to
; on GSP. See if there is any source data (source could be the screen),
; and initialialize the source address stack variable. Then do same for
; Gsp dest addr.

        add     ax,word ptr BltDestVars.BBScanSize
        adc     dx,0
        mov     bx,ax                           ;get gsp src addr passed in
        mov     cx,dx

        mov     word ptr BltSrcVars.BBGSPAddr,ax
        mov     word ptr BltSrcVars.BBGSPAddr+2,dx

        mov     ax,AllowedScans
        cmp     DestIsBigger,1                  ;if dest psize is bigger we
        jne     gsp_addrs_right                 ;need to pack source data
        mul     BltSrcVars.BBExpandSize         ;at end of src buffer
        mov     cx,dx                           ;recover expanded source buffer size
        mov     bx,ax 

        mov     ax,BltSrcVars.BBScanSize   ;calc amt. actually needed for data
        mul     AllowedScans
        sub     bx,ax
        sbb     cx,dx                      ;figure distance to start of src data

trans_to_bits:  
        shl     bx,1
        rcl     cx,1
        shl     bx,1
        rcl     cx,1
        shl     bx,1
        rcl     cx,1

        add     word ptr BltSrcVars.BBGSPAddr,bx
        adc     word ptr BltSrcVars.BBGSPAddr+2,cx

gsp_addrs_right:
        mov     ax,ss
        mov     es,ax                   ;es will point to locals on stack

; main download/upload loop starts here
; first see how many scan lines we can do at once

calc_scans_this_pass2:
        mov     ax,BltSrcVars.BBTotalScans      ;tell gsp number of scans
        cmp     ax,AllowedScans
        jbe     got_scan_cnt

        push    -1
        sub     sp,6
        push    4                       ;send argument length = 4
        push    SetClippingRect         ;send command
        cCall   _dm_cmd                 
        add     sp,12                   ;fix the stack
        jmp     AbortStretchBlt

got_scan_cnt:
        mov     num_scans_this_pass,ax

        lea     di,BltSrcVars                   ;point to stack vars for src
        mov     cx,DOWNLOAD OR SRC_DATA         ;
        cCall   TransferHostMapSB               ;download src to GSP

MakeCall:
        push    word ptr BltSrcVars.BBGSPAddr+2
        push    word ptr BltSrcVars.BBGSPAddr
        push    word ptr BltSrcVars.BBScanSize
        push    SrcxOrg                 ;X-origin of source bitmap
ContCall:
        push    DstyOrg                 ;Y-origin of destination bitmap
        push    DstxOrg                 ;X-origin of destination bitmap
        push    DstyExt
        push    DstxExt

        xor     cx,cx
        xor     dx,dx
        cmp     DestIsBigger,1
        jnz     PushColors

        lds     si,lpDrawMode
        mov     cx,word ptr ds:[si].TextColor
        mov     dx,word ptr ds:[si].bkColor
 
PushColors:
        push    cx
        push    cx
        push    dx
        push    dx

        push    SrcyExt
        push    SrcxExt

        push    14

        push    StretchCopy

        cCall   _dm_cmd         ; 
        add     sp,32

        mov     ax,1        


StretchBltExit:

if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif

cEnd

div_shift_table db      4,3,0,2,0,0,0,1,0,0,0,0,0,0,0,0
mul_shift_table db      0,1,0,2,0,0,0,3,0,0,0,0,0,0,0,4

;-----------------------------------------------------------------------------
;CalcBMSizes - calculates the size paramters of the source and dest bitmaps.
;
;       On Entry:
;                DS:SI = lpSrcDev
;                ES:DI = lpDstDev
;       On Exit:
;               BltSrcVars and BltDestVars initialized
;               Carry set if passed parameters show no lines to transfer
;
;-----------------------------------------------------------------------------
;
cProc   CalcBMSizesSB,<NEAR,PUBLIC>,<ds,si,di>
cBegin
; initialize number scans to transfer for banding calc later
        mov     word ptr BltSrcVars.BBTotalScans,0
        mov     word ptr BltDestVars.BBTotalScans,0
        mov     word ptr BltSrcVars.BBScansSent,0
        mov     word ptr BltDestVars.BBScansSent,0

; Calculate Source Variables
        test    SBflags,SRC_DATA
        jz      src_calcs_done
; set ds:si = src bitmap
; set ss:bx = Source Stack Vars
        lea     bx,BltSrcVars
        mov     dx,SrcxOrg
        mov     cx,SrcyOrg
        call    DevMap
src_calcs_done:
        test    SBflags,SrcPresent              ; If there is no source,
        jz      bmsize_calc_done                ;     then we're done
        lds     si,lpSrcDev
        xor     bh,bh
        xor     dh,dh
        mov     dl,ds:[si].bmBitsPixel          ; Get Src PSIZE
        mov     bl,es:[di].bmBitsPixel          ; Get Dst PSIZE
        cmp     bx,dx                           ; Cmp S,D
        jz      bmsize_calc_done                ; S=D : no extra space needed
        dec     bx
        dec     dx
        add     bx,OFFSET mul_shift_table
        mov     cl,cs:[bx]                      ; Get Dest Multiply Shift
        mov     bx,OFFSET mul_shift_table
        add     bx,dx
        sub     cl,cs:[bx]                      ; Sub off Src Multiply Shift
        mov     ax,BltSrcVars.BBScanSize        ; Get unscaled source line
        shl     ax,cl                           ; Scale by expand factor
        mov     BltSrcVars.BBExpandSize,ax

bmsize_calc_done:
        jmp     SBCBMSExit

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
        add     ax,SrcxExt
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
        mov     ax,SrcyExt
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

SBCBMSExit:
cEnd


;----------------------------------------------------------------------------
; TransferHostMap - downloads or uploads bitmap data to from the gsp. Handles
;                   crossing of 64k boundaries.
;   On Entry:
;       ss:di --> stack var struc "BBltStkVars" - (in debug.inc)
;       cx    =   flags indicating source or dest & up or down
;       ax    =   number of scans to transfer
;----------------------------------------------------------------------------

cProc   TransferHostMapSB,<NEAR,PUBLIC>,<ds,si>

cBegin
        mov     transfer_type,cx
        mov     transfer_size,ax
        mov     si,word ptr ss:[di].BBGSPAddr
        mov     off_GSPTempAddr,si
        mov     si,word ptr ss:[di].BBGSPAddr+2
        mov     seg_GSPTempAddr,si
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
        cCall   RawXYTransferSB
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
cProc   RawXYTransferSB,<NEAR,PUBLIC>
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

;----------------------------------------------------------------------------
;SetupGSPMemory2 - calculate the amount of source or dest. bitmap that
;                 will fit in gsp offscreen workspace in a single pass
;----------------------------------------------------------------------------

cProc   SetupGSPMemorySB,<NEAR,PUBLIC>,<>
        assumes ds,Data
cBegin
        mov     ax,OffScreenSize                ;get the available memory
        mov     dx,OffScreenSize+2              ;
        sub     ax,BltDestVars.BBScanSize
        sbb     dx,0

        mov     bx,BltSrcVars.BBScanSize        ;source buffer must be big
        cmp     DestIsBigger,1
        jnz     calc_space_needed
        mov     bx,BltSrcVars.BBExpandSize      ;source buffer must be big
calc_space_needed:
        mov     cx,1000h                        ;assume divide will overflow
        cmp     bx,dx                           ;will the divide overflow?
        jbe     SGMSaveAllowedLines             ;yes, better just save 1000h
        div     bx                              ;now AX has nbr of lines
                                                ;allowed per pass of BLT
        mov     cx,ax                           ;get it into CX
;
SGMSaveAllowedLines:
        mov     word ptr AllowedScans,cx
        assumes ds,nothing      
cEnd
        
sEnd            Code
end

