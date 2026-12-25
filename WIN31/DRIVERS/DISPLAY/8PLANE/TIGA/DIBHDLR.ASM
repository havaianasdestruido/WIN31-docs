;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: DIBHDLR.ASM                                                     ;
;                                                                        ;
;  This module contains routines associated with DIBS. This module       ;
;  contains all routines that support the main DIB entry point           ;
;  DeviceBitmapBits for TIGA. File is mostly a memory manager for        ;
;  Windows/TIGA, transferring the DIBs and device data back and forth    ;
;  between the host and 340 and letting the 340 actually do the work.    ;
;                                                                        ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  CreateBitmap      -                                                   ;
;  DeviceBitmapBits  -                                                   ;
;  ManageDIBTransfer -                                                   ;
;  TransferNormalMap -                                                   ;
;  DownloadRLEMap    -                                                   ;
;  FindEol           -                                                   ;
;  CalcBMSizes       -                                                   ;
;  SetupGSPMemory    -                                                   ;
;  RawDataTransfer   -                                                   ;
;  ValidateDIB       -                                                   ;
;  CalcHeaderSize    -                                                   ;
;                                                                        ;
;------------------------------------------------------------------------;
;  History                                                               ;
; 03/07/91 - Removed refs to savescreen - JGL                            ;
; 03/13/91 - Fixed UAE cause in backwards upload - mda                   ;
; 05/01/91 - Fixed various problems with RLE uploads/downloads - MAD     ;
; 05/10/91 - Fixed to use eFlags as defined in enable          - MAD     ;
; 06/12/91 - On RLE error, we finish drawing what we can       - MAD     ;
; 06/24/91 - Another EOF in the middle of an RLE patch         - MAD     ;
; 08/19/91 - Operation flag set for call optomization          - JGL     ;
; 11/05/91 - Patched to used default NbrOfClrs for Get Dib     - MAD     ;
; 12/13/91 - Abort on VGA format DDB                           - MAD     ;
; 01/08/92 - Added size calc for BMP sytle DIBS                - MAD     ;
;------------------------------------------------------------------------;
        page    ,132
break_wdeb386   equ     0
do_downloads_backwards  equ     1

.286c
        .xlist
        include cmacros.inc
        include gdidefs.inc
        include macros.mac
        include tiga.inc
        include externs.inc
        include debug.inc
        .list

SD_COLOR        equ     01000000b       ; surface is color


        externA __NEXTSEG

sBegin          Data

externW         eFlags
TIGAENABLED     equ     8

sEnd            Data

createSeg _DIMAPS,DIMapSeg,word,public,CODE
sBegin  DIMapSeg
        assumes cs,DIMapSeg
        assumes ds,nothing
        assumes es,nothing

NumColors       equ     this word       ; has the number of rgb quads in hdr
        dw      2
        dw      16
        dw      256
        dw      0                       ;assume no tbl in hdr for 24bits/pix

;----------------------------------------------------------------------------;
; A dummy procedure to handle the Create call for independent bitmaps        ;
;----------------------------------------------------------------------------;

cProc   CreateBitmap,<FAR,PUBLIC,WIN,PASCAL>

; do not even bother about parameters

cBegin
        xor     ax,ax                   ; success code
cEnd

;----------------------------------------------------------------------------;
; Main WIN 3.0 entry point for DIB management.                               ;
;----------------------------------------------------------------------------;

cProc   DeviceBitmapBits,<FAR,PUBLIC,WIN,PASCAL>,<si,di,es>

        parmD   lp_dst_dev              ; -> pointer to own bitmap structure
        parmW   set_or_get              ; 0 => set, 1 => get
        parmW   iStart                  ; start copy at this scan
        parmW   num_scans               ; number of scans to copy
        parmD   lp_bits_ind             ; -> pointer to independent format
        parmD   lpbi                    ; -> Pointer to info block
        parmD   lpDrawMode              ; -> pointer to draw mode
        parmD   lpConversionInfo             ; Extra stuff passed by GDI
        
        include dibhdlr.inc
cBegin

        assumes ds,Data

if      trace_entries
        push    ax
        mov     ax,0e00h+techar_dibs
        int     10h
        pop     ax
endif
        mov     eLastOp,OP_DEVICEBITMAPBITS
        mov     ax,word ptr ePSize
        mov     OurColorFormat,ax
        lds     si,lp_bits_ind
        mov     word ptr HostDIBAddr,si
        mov     word ptr HostDIBAddr+2,ds
        lds     si,lpbi                 ; pointer to the bitmap header
        assumes ds,nothing

        les     di,lp_dst_dev           ; pointer to target device

if     break_wdeb386
        int     1
endif

        xor     ax,ax
        mov     scans_copied,ax
        mov     word ptr SizeDIB,ax
        mov     word ptr SizeDIB+2,ax
        
header_right:

        cCall   ValidateDIB             ; go make sure passed parms are good
        jnc     valid_dib
        jmp     dibhdlr_exit            ; if c flag set then exit

valid_dib:
        mov     ColorsUsed,ax

        mov     ax,iStart
        mov     cx,num_scans
        mov     dx,set_or_get
        mov     OurSetGet,dx
        cCall   CalcBMSizes             ; compute size of src and dest bitmaps
        jnc     bm_size_good
        jmp     dibhdlr_exit            ; jmp if coordinates not right

bm_size_good:
        cmp     set_or_get,GET_CODE     ; check for a size only request
        jne     do_transfer
        test    word ptr [si].biCompression,BI_RLE8 OR BI_RLE4
        jnz     do_transfer             ; if RLE sizing request let gsp do it
        mov     ax,off_lp_bits_ind
        or      ax,seg_lp_bits_ind
        jnz     do_transfer     
; We must calulate the DIB size using the formula:
;       bytes = ns * ( (((dx * psize) + 0x1F) & ~0x1F )) / 8 )
        lds     si,lpbi
        mov     cx,ds:[si].biBitCount
        mov     ax,word ptr ds:[si].biWidth ;TMP added word ptr
        mul     cx                      ; DX:AX = psize * dx
        add     ax,01fh                 ; + 0x1F
        adc     dx,0
        and     ax,NOT 01Fh             ;TMP added NOT1f. & ~0x1F
        shr     dx,1
        rcr     ax,1
        shr     dx,1
        rcr     ax,1
        shr     dx,1
        rcr     ax,1                    ; /8
        mov     cx,num_scans
        mul     cx                      ; * ns
        mov     scans_copied,cx
        mov     word ptr [si].biSizeImage,ax
        mov     word ptr [si].biSizeImage+2,dx
        jmp     short dibhdlr_exit      ; if normal dib then we're done
        
do_transfer:
        cCall   CalcHeaderSize

        push    ds
        mov     ax,DataBASE
        mov     ds,ax
        assumes ds,Data

        mov     cx,SizeHeader
        add     cx,SizeConvInfo

        cCall   SetupGSPMemory          ;ensure enough workspace for maps

        mov     cx,SizeHeader           ;download the DIB header
        mov     ax,OffScreenAddr
        mov     dx,OffScreenAddr+2
        mov     word ptr GSPDIBAddr,ax
        mov     word ptr GSPDIBAddr+2,dx
        pop     ds
        mov     transfer_type,DOWNLOAD
        assumes ds,nothing

        push    si
        cCall   RawDataTransfer         ;ds:si still set to DIB from above

        mov     cx,SizeConvInfo
        jcxz    conv_downloaded
        push    ds
        lds     si,lpConversionInfo
        cCall   RawDataTransfer
        pop     ds
conv_downloaded:

        pop     si

        cCall   ManageDIBTransfer       ;go transfer, decode or encode and

        cmp     set_or_get,GET_CODE     ;do we need the header back ?
        jne     dibhdlr_exit

        push    si
        mov     cx,SizeHeader             ; upload the DIB header
        mov     ax,word ptr GSPDIBAddr
        mov     dx,word ptr GSPDIBAddr+2
        mov     transfer_type,UPLOAD

        cCall   RawDataTransfer           ; ds:si still set to DIB from above

        pop     si
        mov     word ptr [si].biClrUsed,0 ; Zap color used (GDI expects default)
        mov     ax,off_lp_bits_ind
        or      ax,seg_lp_bits_ind        ; is this a sizing request ?
        jnz     dibhdlr_exit
        mov     ax,word ptr SizeDIB
        mov     word ptr [si].biSizeImage,ax
        mov     ax,word ptr SizeDIB+2
        mov     word ptr [si].biSizeImage+2,ax
        
dibhdlr_exit:

        mov     ax,scans_copied         ;indicate DIB action success

if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif

xfer_done:
        cwd
cEnd


;---------------------------------------------------------------------------;
; ManageDIBTransfer -
;
;               This routine transfers the DIB and device dependent bitmaps
;               between the host and the GSP. It handles source segments
;               greater than 64k and also breaks up the source and dest
;               maps into smaller blocks if the GSP workspace is not large
;               enough to do the job in a single pass. This routine calls
;               the GSP DIB entry point continuosly until the complete DIB
;               is processed.
;
;       On Entry:
;               ds:si = DIB header address
;               dx:ax = GSP addr where src map goes
;               DIBflags set to indicate it there is a source and/or a dest.
;       On Exit:
;               AX = 1 if success, 0 if error
;---------------------------------------------------------------------------;

cProc   ManageDIBTransfer,<NEAR,PUBLIC>,<es,di>

cBegin

        mov     firsttime,0
        mov     straddle_amount,0       

; On entry dx:ax contain address where source map should be downloaded to
; on GSP. See if there is any source data (source could be the screen),
; and initialialize the source address stack variable. Then do same for
; Gsp dest addr.

        mov     bx,ax                           ;get gsp src addr passed in
        mov     cx,dx
        test    DIBflags,SRC_DATA               ;indicate if this action
        jnz     src_right                       ;involves a src map
        xor     ax,ax
        mov     dx,ax
src_right:
        mov     word ptr DIBSrcVars.GSPAddr,ax
        mov     word ptr DIBSrcVars.GSPAddr+2,dx
        jz      dest_addr_known                 ;zero set from xor
        mov     ax,AllowedScans
        mul     DIBSrcVars.ScanSize             ;gsp Dest. buffer
        shl     ax,1
        rcl     dx,1
        shl     ax,1
        rcl     dx,1
        shl     ax,1                            ;do 32 bit shl by 3
        rcl     dx,1
        add     bx,ax
        adc     cx,dx
dest_addr_known:
        mov     word ptr DIBDestVars.GSPAddr,bx ;download dest of GSP
        mov     word ptr DIBDestVars.GSPAddr+2,cx 

        mov     ax,ss
        mov     es,ax                           ;es will point to locals on stack

; main download/upload loop starts here
; first see how many scan lines we can do at once

calc_scans_this_pass:
        mov     ax,DIBSrcVars.NumScans          ; tell gsp number of scans
        test    DIBflags,SRC_DATA               ; to process this pass
        jnz     do_scans_check
        mov     ax,DIBDestVars.NumScans         ; tell gsp number of scans

do_scans_check:
        cmp     ax,AllowedScans
        jbe     got_scan_cnt

not_enough_space:
        mov     ax,AllowedScans

got_scan_cnt:
        mov     num_scans_this_pass,ax

; if there is any source data, download it now  

download_src:
        test    DIBflags,SRC_DATA               ;any src to download ?
        jz      map_downloaded

        lea     di,DIBSrcVars                   ;point to stack vars for src
        mov     cx,DOWNLOAD OR SRC_DATA         ;
        test    DIBflags,SRC_IS_RLE
        jnz     do_rle_xfer

        mul     es:[di].ScanSize                ;determine max # bytes to
        cCall   TransferNormalMap               ;download src to GSP
        jmp     short map_downloaded

do_rle_xfer:
        mov     ax,AllowedScans
        mul     es:[di].ScanSize                ;determine max # bytes to
        cCall   DownloadRLEMap                  ;that will fit
        mov     num_scans_this_pass,ax          ;save number actually downloaded

map_downloaded:
        push    es                              ;hosed by the ai
        cmp     firsttime,0                     ;have we alreay done one pass?
        jne     cont_dib_action
        inc     firsttime
        les     di,lp_dst_dev
        mov     ax,word ptr es:[di].bmPlanes
        cmp     ax,101h
        jne     give_em_color
        xor     ah,ah
        jmp     short color_format_set

give_em_color:
        mov     ax,OurColorFormat

color_format_set:
        push    word ptr DIBDestVars.GSPAddr+2          ;gsp - put dest data here
        push    word ptr DIBDestVars.GSPAddr
        push    word ptr DIBSrcVars.GSPAddr+2           ;gsp - the src is here
        push    word ptr DIBSrcVars.GSPAddr
        push    word ptr GSPDIBAddr+2
        push    word ptr GSPDIBAddr
        push    ax
        push    num_scans_this_pass
        push    scans_copied
        push    iStart
        push    set_or_get
        push    Yext
        push    Xext
        push    Yorg                   
        push    Xorg           
        push    15
        push    StartDIBAction
        cCall   _dm_ret
        add     sp,34

        jmp     short check_return_val

cont_dib_action:

        push    num_scans_this_pass
        push    1
        push    ContDIBAction
        cCall   _dm_ret
        add     sp,6

check_return_val:
        push    ax                              ;save returned parms
        push    dx      
        push    0                               ;no parms
        push    GetOutputSize
        cCall   _dm_ret
        add     sp,4

        mov     bx,ax
        mov     cx,dx
        pop     dx
        pop     ax
        pop     es
; Adjust Count on RLE Destination
        test    DIBflags,DEST_DATA
        jz      no_RLE_patch
        test    DIBflags,DEST_IS_RLE
        jz      no_RLE_patch

        lea     di,DIBDestVars
        cmp     ax,es:[di].NumScans
        jnc     no_RLE_patch
        sub     bx,2
        sbb     cx,0
no_RLE_patch:
        mov     word ptr byte_count,bx
        mov     word ptr byte_count+2,cx
        add     word ptr SizeDIB,bx
        adc     word ptr SizeDIB+2,cx

upload_dest:
        lea     di,DIBSrcVars
        test    DIBflags,DEST_DATA              ;any dest. to download ?
        jz      got_full_amount

        push    ax                              ;save # scans returned by gsp

        lea     di,DIBDestVars                  ;point to stack vars for dest
        mov     bx,word ptr es:[di].HostAddr    ;is lp_bits_ind NULL ?
        or      bx,word ptr es:[di].HostAddr+2  ;if so we're just sizing a RLE
        jz      this_pass_done
        mov     cx,UPLOAD OR DEST_DATA          ;tell transfer to get some dest.
        mov     ax,word ptr byte_count          ;dx:ax = # bytes gsp has told
        mov     dx,word ptr byte_count+2        ;us are available in output
        cCall   TransferNormalMap               ;upload dest. from GSP

this_pass_done:
        lea     di,DIBSrcVars
        test    DIBflags,SRC_DATA
        jnz     any_scans_left
        lea     di,DIBDestVars

any_scans_left:

; check to see if the gsp gave us back as many scans as we requested. If not
; go upload some more without downloading any more source
; this can happen if the output buffer is not big enough to hold the encoded
; or (decoded for that matter) data.

        pop     bx                              ;see if we got all we requested
        mov     ax,num_scans_this_pass
        cmp     ax,bx
        jbe     got_full_amount
        sub     ax,bx                           ;how many do we need to go
        mov     num_scans_this_pass,ax          ;upload again
count_ok:

        sub     es:[di].NumScans,bx             ;go get some more dest.
        push    es                              ;preserve across ai call
        jmp     cont_dib_action

got_full_amount:
        sub     es:[di].NumScans,ax
        jz      this_action_done
        jmp     calc_scans_this_pass

this_action_done:

MDTExit:

cEnd

;----------------------------------------------------------------------------
; TransferNormalMap - downloads or uploads bitmap data to from the gsp. Handles
;               crossing of 64k boundaries.
;       On Entry:
;               es:di point to stack var struc "DIBStkVars" - (in debug.inc)
;               cx    contains flag indicating source or dest & up or down
;               dx:ax = number of bytes to transfer
;----------------------------------------------------------------------------

cProc   TransferNormalMap,<NEAR,PUBLIC>,<ds,si>

cBegin
        mov     si,word ptr es:[di].GSPAddr
        mov     off_GSPTempAddr,si
        mov     si,word ptr es:[di].GSPAddr+2
        mov     seg_GSPTempAddr,si
        mov     transfer_type,cx 

        cmp     es:[di].BackWards,0             ;do we have to do it PM style?
        jne     chk_for_seg_chg

forward_xfer:
        lds     si,es:[di].HostAddr

; calculate how many bytes in this seg, so we dont rollover

calc_xfer_amt:
        mov     cx,si                           ;si = offset of data
        neg     cx                              ;cx = # bytes left in seg
cur_segcount_set:
        or      cx,cx
        jnz     got_xfer_amt
        mov     cx,OPTIMAL_CNT                  ;can't do 64k cause of rollover
got_xfer_amt:

        or      dx,dx                           ;is there more than 64k to go
        jnz     xfer_this_seg
        cmp     ax,cx                           ;is amt. of data less than cx?
        jae     xfer_this_seg
        mov     cx,ax                           ;yes do last pass

xfer_this_seg:
        cmp     es:[di].BackWards,0
        je      si_right
        sub     si,cx
        mov     word ptr es:[di].HostAddrEnd,si
        mov     word ptr es:[di].HostAddrEnd+2,ds

si_right:
        sub     ax,cx                           ;calculate amt. for next pass
        sbb     dx,0
        push    dx
        push    ax                              ;and save it

; handle case where we are uploading backwards and we can't grab all the
; data at once because dest. segment is too small. In this case we have to
; upload from bottom of gsp buffer too!
        mov     bx,ax
        or      bx,dx                           ;is data too big ?
        jz      xfer_it
        cmp     es:[di].BackWards,0             ;and are we doing it backwards
        je      xfer_it
ife     do_downloads_backwards
        test    transfer_type,UPLOAD            ;and is this an upload ?
        jz      xfer_it
endif
        shl     ax,1
        rcl     dx,1
        shl     ax,1
        rcl     dx,1
        shl     ax,1                            ;convert num bytes remaining
        rcl     dx,1                            ;in gsp buffer to bits
        add     ax,off_GSPTempAddr              ;and form gsp addr of data
        adc     dx,seg_GSPTempAddr              ;we want this pass
        cCall   RawDataTransfer
        jmp     short data_xfered

xfer_it:
        mov     ax,off_GSPTempAddr
        mov     dx,seg_GSPTempAddr
        cCall   RawDataTransfer
        mov     off_GSPTempAddr,ax
        mov     seg_GSPTempAddr,dx              ;save new gsp addr

data_xfered:
        pop     ax
        pop     dx                              ;recover the xfer count
        mov     cx,ax
        or      cx,dx                           ;any left ?
        jz      norm_xfer_done

        cmp     es:[di].BackWards,0
        je      si_right2
chk_for_seg_chg:
        mov     si,word ptr es:[di].HostAddrEnd
        mov     cx,word ptr es:[di].HostAddrEnd+2
        or      si,si
        jz      cur_segcount_not_set
        mov     ds,cx
        mov     cx,si
        jmp     short cur_segcount_set
cur_segcount_not_set:
        sub     cx,__NEXTSEG
        cmp     cx,word ptr es:[di].HostAddr+2                          ;any full segs left ?
        je      base_seg_now
        sub     si,es:[di].FillPerSeg
        jmp     short ds_right
base_seg_now:
        sub     si,es:[di].ExtraBytesThisSeg
        jmp     short ds_right

si_right2:
        or      si,si                           ;any more this seg ?
        jz      update_ds
        jmp     calc_xfer_amt
update_ds:
        mov     cx,ds
        add     cx,__NEXTSEG                    ;adjust ds
ds_right:
        mov     ds,cx
        assumes ds,nothing
        mov     cx,OPTIMAL_CNT                  ;can't do 64k cause of rollover
        jmp     got_xfer_amt
        
norm_xfer_done:
        cmp     es:[di].BackWards,0
        jne     xferexit
        mov     word ptr es:[di].HostAddr,si 
        mov     word ptr es:[di].HostAddr+2,ds 
xferexit:

cEnd


;----------------------------------------------------------------------------
; DownloadRLEMap - downloads RLE data to the gsp. Handles
;                  crossing of 64k boundaries.
;       On Entry:
;               es:di point to stack var struc "DIBStkVars" - (in debug.inc)
;               cx has transfer type
;               dx:ax = maximum number of bytes there is room for on gsp
;               num_scans_this_pass = number of scans we'd like to download
;       On Exit:
;               ax = number of scan lines actually downloaded
;----------------------------------------------------------------------------

cProc   DownloadRLEMap,<NEAR,PUBLIC>,<ds,si>

cBegin
        
if      break_wdeb386
        int     1
endif
        mov     num_scans_this_call,0
        mov     si, word ptr es:[di].GSPAddr
        mov     off_GSPTempAddr,si
        mov     si, word ptr es:[di].GSPAddr+2
        mov     seg_GSPTempAddr,si
        lds     si,es:[di].HostAddr
        mov     transfer_type,cx        

; Restrict Buffer to < 64k
        or      dx,dx
        jz      DRE_BufferOk
        mov     ax,-1                   ; 65535 max bytes
DRE_BufferOk:
        mov     dx,ax                   ; DX = Max Byte Count
        xor     bx,bx                   ; BX = Bytes to Send
        push    ds
        push    si                      ; Save current RLE pointer (DS:SI)
DRE_ParseLine:
        call    FindEol                 ; Returns CX = Bytes to EOL
        sub     dx,cx
        jc      DRE_SendData            ; We don't have enough space
        or      ax,ax                   ; If EOF not found
        jnz     DRE_SpaceLeft           ;     then continue on as normal
        mov     ax,es:[di].NumScans     ; Else say we've got all the lines
        mov     num_scans_this_pass,ax
        mov     num_scans_this_call,ax
        add     bx,cx                   ; count # bytes parsed
        jmp     short DRE_SendData
DRE_SpaceLeft:
        inc     num_scans_this_call     ;seg if zero flag set
        add     bx,cx                   ;count # bytes parsed
        mov     ax,num_scans_this_pass
        cmp     ax,num_scans_this_call
        jnz     DRE_ParseLine

; We've run out of space, or uploaded all our lines
DRE_SendData:
        pop     si
        pop     ds                      ; Restore RLE pointer (DS:SI)
DRE_DataLoop:
; At this point:
;       BX          = Bytes to Send
;       DS:SI       = Source Pointer
;       GSPTempAddr = Destination Pointer
        mov     cx,si
        or      si,si
        jnz     DRE_NotFullSeg
        inc     cx                      ; Set Max bytes to 65535, not 65536
DRE_NotFullSeg:
        neg     cx                      ; CX = Max Bytes this Segment
        sub     bx,cx                   ; Take off of count
        jnc     DRE_BytesLeft           ; Jump if more bytes than seg space
        add     cx,bx                   ; Else make CX the full byte count
        xor     bx,bx                   ;    and clear bytes remaining
DRE_BytesLeft:
        push    ds
        push    si
        push    bx                      ; Save bytes to go
        push    cx                      ; Save byte count
        mov     bx,cx
        xor     cx,cx
        shl     bx,1
        rcl     cx,1
        shl     bx,1
        rcl     cx,1
        shl     bx,1
        rcl     cx,1                    ; CX:BX = Bits Sent this call
        mov     ax,off_GSPTempAddr
        mov     dx,seg_GSPTempAddr      ; get gsp address
        add     off_GSPTempAddr,bx
        adc     seg_GSPTempAddr,cx      ; index gsp address for next call
        pop     cx                      ; Get back byte count
; DS:SI - Source Pointer
; CX    - Bytes to send
; DX:AX - GSPADDR to download to/upload from
        cCall   RawDataTransfer
        pop     bx                      ; Restore Bytes Remaining
        or      bx,bx                   ; If no more bytes left
        jz      DRE_Done                ;     then we're done
        pop     si
        pop     ds                      ; Restore Source Pointer
        xor     si,si                   ; Else reset to next segment
        mov     cx,ds
        add     cx,__NEXTSEG
        mov     ds,cx
        jmp     short DRE_DataLoop

DRE_Done:
        add     sp,4
        mov     ax,num_scans_this_call
        mov     word ptr es:[di].HostAddr,si 
        mov     word ptr es:[di].HostAddr+2,ds
cEnd
        


;-----------------------------------------------------------------------------
; FindEol - Parses a RLE DIB looking for the EOL code. Does not parse past
;           end of a segment.
;
;       On Entry:
;               ds:si = RLE DIB
;       On Exit:
;               ax = Return Code (1=Ok, 0=EOF Found)
;               cx = number of bytes parsed
;               si = address of next word of unparsed data
;               carry flag set if no EOL found
;       Preserves:
;               BX,DX
;
;-----------------------------------------------------------------------------

FindEol proc    near
        push    bx
        cld
        xor     cx,cx
FE_ScanBytes:
        lodsw                           ;pick up a word of rle
        or      si,si
        jnz     FE_NoNewSeg
        mov     bx,ds
        add     bx,__NEXTSEG
        mov     ds,bx
FE_NoNewSeg:
        add     cx,2
        or      al,al                   ;is it an encoded run ?
        jnz     FE_ScanBytes            ;no, go process it
        or      ah,ah                   ;EOL ?
        jz      FE_FoundEOL
        cmp     ah,1                    ;EOF ?
        jz      FE_FoundEOF
        cmp     ah,2                    ;delta record?
        jne     FE_Unencoded
        add     si,2
        or      si,si
        jnz     FE_NoNewSeg2
        mov     bx,ds
        add     bx,__NEXTSEG
        mov     ds,bx
FE_NoNewSeg2:
        add     cx,2
        jmp     short FE_ScanBytes

FE_Unencoded:
        mov     al,ah                   ;fetch number of unencoded pels
        xor     ah,ah
        test    DIBflags,BIT4RLE        ;if we're 4bit rle then 2 pels/byte
        jz      FE_CountCorrect
        shr     ax,1
        adc     ax,0
FE_CountCorrect:
        test    al,1                    ;string might have filler byte
        jz      FE_CountEven
        inc     ax
FE_CountEven:
        mov     bx,si                   ;make sure run doesnt straddle seg
        add     si,ax
        cmp     si,bx
        jnc     FE_NoNewSeg3
        mov     bx,ds
        add     bx,__NEXTSEG
        mov     ds,bx
FE_NoNewSeg3:
        add     cx,ax
        jmp     short FE_ScanBytes
FE_FoundEOF:
        pop     bx
        xor     ax,ax
        ret
FE_FoundEOL:
        pop     bx
        mov     ax,1
        ret
FindEol endp

        
;-----------------------------------------------------------------------------
;CalcBMSizes - calculates the size paramters of the source and dest bitmaps.
;               Assumes worst case size for RLE DIBs of NO encoding.
;
;       On Entry:
;               ax = StartScan
;               cx = NumScan
;               ds:si = DIB header
;               es:di = pdevice structure
;
;       On Exit:
;               DIBSrcVars and DIBDestVars initialized
;               [si].biSizeImage initialized if action is non-RLE GET
;               Carry set if passed parameters show no lines to transfer
;
;-----------------------------------------------------------------------------
;
; The following two jump tables are used to decide which parameters should
; be used to calculate the ssrc or dest bitmap parameters. they are based on
; the truth table:
;
;Action     Pdevice     Source BM Location & Type       Dest BM Location &Type
;-------    -------     ------------------------        ----------------------
;Set DIB    Memory      Host DIB Data                   Host Device Data
;Get DIB    Memory      Host Device Data                Host DIB Data
;Set DIB    Display     Host DIB Data                   Display Device Data
;Get DIB    Display     Display Device Data             Host DIB Data
;Set RLE    Memory      Host RLE Data                   Host Device Data
;Get RLE    Memory      Host Device Data                Host RLE Data
;Set RLE    Display     Host RLE Data                   Display Device Data
;Get RLE    Display     Display Device Data             Host RLE Data
;
;-----------------------------------------------------------------------------

SrcProcs:                                       
        dw      DIMapSegOFFSET DIBMap
        dw      DIMapSegOFFSET DevMap
        dw      DIMapSegOFFSET DIBMap
        dw      DIMapSegOFFSET DevMap
        dw      DIMapSegOFFSET RLEMap
        dw      DIMapSegOFFSET DevMap
        dw      DIMapSegOFFSET RLEMap
        dw      DIMapSegOFFSET DevMap

DestProcs:                                      
        dw      DIMapSegOFFSET DevMap
        dw      DIMapSegOFFSET DIBMap
        dw      DIMapSegOFFSET DevMap
        dw      DIMapSegOFFSET DIBMap
        dw      DIMapSegOFFSET DevMap
        dw      DIMapSegOFFSET RLEMap
        dw      DIMapSegOFFSET DevMap
        dw      DIMapSegOFFSET RLEMap


cProc   CalcBMSizes,<NEAR,PUBLIC>

cBegin

        mov     DIBflags,0

        xchg    ax,cx
        mov     bx,word ptr [si].biHeight       ; no of scans in the map
        sub     bx,cx                   ; no of scans from start point to end
        ja      copy_needed             ; not noting to copy case

parm_error:

        stc                             ; error condition
        jmp     CBMSExit                ; carry flag set to indicated no copy

copy_needed:

        mov     MapScanOffset,bx
        min_ax  bx                      ; get minimum of ax and bx in ax
        mov     DIBSrcVars.NumScans,ax  ; validated no of lines to copy
        mov     DIBDestVars.NumScans,ax ; validated no of lines to copy
        mov     scans_copied,ax         ; we will return this value


; calculate index into initialization procedure table

        xor     cx,cx
        test    word ptr [si].biCompression,BI_RLE8 OR BI_RLE4  ;compression on ?
        jz      do_dest_check                           ;if not normal DIB
        mov     cx,4

do_dest_check:

        mov     ax,es:[di].bmType
        or      ax,ax                                   ;memory or display ?
        jz      do_set_check
        add     cx,2

do_set_check:

        cmp     OurSetGet,SET_CODE
        je      have_index
        inc     cx

have_index:

        shl     cx,1                                    ;make word offset
        push    cx                                      ;save for dest. calcs

; do source calculations 
        
        mov     bx,DIMapSegOFFSET SrcProcs
        add     bx,cx
        lea     dx,DIBSrcVars
        mov     ax,SRC_IS_RLE           ;flag for DIBMap to set if RLE=TRUE
        call    word ptr cs:[bx]

; indicate presence of source data to be downloaded,unless display is the source

        pop     cx                      ;recover jmp tbl index

show_src:

        or      DIBflags,SRC_DATA
        mov     ax,es:[di].bmType
        or      ax,ax
        jz      src_calcs_done
        cmp     OurSetGet,SET_CODE
        je      src_calcs_done
        and     DIBflags,NOT SRC_DATA           
        mov     word ptr DIBSrcVars.NumScans,0
        mov     word ptr DIBSrcVars.ScanSize,0

src_calcs_done:


        mov     bx,DIMapSegOFFSET DestProcs
        add     bx,cx
        lea     dx,DIBDestVars
        mov     ax,DEST_IS_RLE          ;flag for DIBMap to set if RLE=TRUE
        call    word ptr cs:[bx]

; indicate presence of dest data to be uploaded,unless display is the dest.

show_dest:

        or      DIBflags,DEST_DATA
        mov     cx,es:[di].bmType
        jcxz    dest_calcs_done
        cmp     OurSetGet,GET_CODE
        je      dest_calcs_done
        and     DIBflags,NOT DEST_DATA          
        mov     word ptr DIBDestVars.NumScans,0
        mov     word ptr DIBDestVars.ScanSize,0

dest_calcs_done:

        mov     ax,scans_copied
        push    ax                      ; find minimum of NumScans and
        mov     bx,DIBSrcVars.NumScansThisSeg
        min_ax  bx                      ; NumScansThisSeg for Src and Dest
        mov     DIBSrcVars.NumScansThisSeg,ax
        pop     ax
        mov     bx,DIBDestVars.NumScansThisSeg
        min_ax  bx                      ; NumScansThisSeg for Src and Dest
        mov     DIBDestVars.NumScansThisSeg,ax

        test    DIBflags,SRC_DATA OR DEST_DATA
        jnz     maps_ok                 ;no source and no destination ???
        stc
        mov     scans_copied,0
        jmp     CBMSExit

maps_ok:

        clc
        jmp     CBMSExit        


DevMap:

        push    ds
        push    si
        push    di

        mov     ax,ss                   ;point ds:bx to stack vars
        mov     ds,ax
        mov     bx,dx

        xor     ah,ah
        mov     al,es:[di].bmBitsPixel
        mov     dx,es:[di].bmWidth
        mul     dx
        add     ax,000Fh                ; Dont forget 16 bit aligned
        and     ax,0FFF0h
        shr     ax,3
        mov     [bx].ScanSize,ax

        mov     cx,word ptr es:[di].bmBits+2
        mov     word ptr [bx].HostAddr+2,cx
        mov     cx,word ptr es:[di].bmBits
        mov     word ptr [bx].HostAddr,cx

        push    ax
        xor     ax,ax                   ;calculate  how many full scans fit in
        mov     [bx].NumScansThisSeg,ax
        mov     [bx].ExtraBytesThisSeg,ax
        mov     dx,1
        sub     ax,cx                   ;first segment
        sbb     dx,0    
        pop     cx
        div     cx
        mov     [bx].NumScansThisSeg,ax

set_extra1:

        mov     [bx].ExtraBytesThisSeg,dx       ;store the first segs filler length

; now calculate how many scans in a complete segment
        
        mov     dx,1                    ; dx:ax = 64k
        xor     ax,ax
        div     cx
        mov     [bx].ScansPerSeg,ax
        mov     [bx].FillPerSeg,dx

; calculate the very end of the bitmap if it is in memory

        mov     [bx].BackWards,0                ;assume normal xfer
        mov     ax,es:[di].bmType               ;is bitmap inmemory ?
        or      ax,ax
        jnz     DevMExit
        inc     [bx].BackWards                  ;indicate reverse download/uplaod
        mov     ax,MapScanOffset
        mov     di,word ptr [bx].HostAddr+2
        mov     si,word ptr [bx].HostAddr

; room for bitmap in this seg ?

        cmp     ax,[bx].NumScansThisSeg
        jbe     fits_this_seg
        sub     ax,[bx].NumScansThisSeg

        xor     si,si

adjust_loop:

        add     di,__NEXTSEG
        cmp     ax,[bx].ScansPerSeg
        jbe     fits_this_seg
        sub     ax,[bx].ScansPerSeg
        jmp     short adjust_loop

fits_this_seg:
        mov     word ptr [bx].HostAddrEnd+2,di
        mul     [bx].ScanSize
        add     si,ax
        mov     word ptr [bx].HostAddrEnd,si
        or      dx,dx                   ;is last seg exactly 64k ??
        jz      DevMExit
        add     word ptr [bx].HostAddrEnd+2,__NEXTSEG   ;dummy inc to next seg
DevMExit:
        pop     di
        pop     si
        pop     ds
        ret

RLEMap:
        push    es

        test    word ptr [si].biCompression,BI_RLE8 OR BI_RLE4  ;compression on ?
        jz      rle_type_set
        or      DIBflags,ax             ;ax passed in with src or dest flag     
        test    word ptr [si].biCompression,BI_RLE4             ;compression on ?
        jz      rle_type_set
        or      DIBflags,BIT4RLE

rle_type_set:
        mov     ax,ss                   ;point es:bx to stack vars
        mov     es,ax
        mov     bx,dx

        mov     es:[bx].BackWards,0
        mov     ax,wptr [si].biBitCount
        mov     dx,wptr [si].biWidth
        mul     dx
        mov     cx,ax                   ;
        shr     cx,2                    ;
        add     ax,cx                   ; Add in 25%
        add     ax,001Fh                ; Dont forget 32 bit aligned
        and     ax,0FFE0h
        shr     ax,3
        mov     es:[bx].ScanSize,ax

        mov     cx,seg_HostDIBAddr
        mov     word ptr es:[bx].HostAddr+2,cx
        mov     cx,off_HostDIBAddr
        mov     word ptr es:[bx].HostAddr,cx

; calculate  how many full scans fit in
        xor     ax,ax
        mov     es:[bx].ExtraBytesThisSeg,ax
        dec     ax
        mov     es:[bx].NumScansThisSeg,ax

; now calculate how many scans in a complete segment
        xor     ax,ax
        mov     es:[bx].FillPerSeg,ax
        dec     ax
        mov     es:[bx].ScansPerSeg,ax
        pop     es                      ;es:di = pdevice

; if this is a GET then use extents of dib 

        cmp     OurSetGet,GET_CODE
        jne     RLEis_set
        mov     ax,word ptr [si].biWidth                ;get extents from DIB header
        mov     dx,word ptr [si].biHeight       

        jmp     short RLEMExit

RLEis_set:
        mov     ax,es:[di].bmWidth
        mov     dx,es:[di].bmHeight     

RLEMExit:
        mov     Xext,ax
        mov     Yext,dx
        xor     ax,ax                   ;X,Y hardcoded to 0 by MS VGA driver!
        mov     Xorg,ax                 ;see bmc_main.asm
        mov     Yorg,ax
        ret


DIBMap:
        push    es

        test    word ptr [si].biCompression,BI_RLE8 OR BI_RLE4  ;compression on ?
        jz      DIBrle_type_set
        or      DIBflags,ax             ;ax passed in with src or dest flag     
        test    word ptr [si].biCompression,BI_RLE4             ;compression on ?
        jz      DIBrle_type_set
        or      DIBflags,BIT4RLE

DIBrle_type_set:

        mov     ax,ss                   ;point es:bx to stack vars
        mov     es,ax
        mov     bx,dx

        mov     es:[bx].BackWards,0
        mov     ax,wptr [si].biBitCount
        mov     dx,wptr [si].biWidth
        mul     dx
        add     ax,001Fh                ; Dont forget 32 bit aligned
        and     ax,0FFE0h
        shr     ax,3
        mov     es:[bx].ScanSize,ax

        mov     cx,seg_HostDIBAddr
        mov     word ptr es:[bx].HostAddr+2,cx
        mov     cx,off_HostDIBAddr
        mov     word ptr es:[bx].HostAddr,cx

        push    ax
        xor     ax,ax                   ;calculate  how many full scans fit in
        mov     es:[bx].NumScansThisSeg,ax
        mov     es:[bx].ExtraBytesThisSeg,ax
        mov     dx,1
        sub     ax,cx                   ;first segment
        sbb     dx,0
        pop     cx
        div     cx
        mov     es:[bx].NumScansThisSeg,ax
        mov     es:[bx].ExtraBytesThisSeg,dx    ;store the first segs filler length

; now calculate how many scans in a complete segment
        mov     dx,1                    ; dx:ax = 64k
        xor     ax,ax
        div     cx
        mov     es:[bx].ScansPerSeg,ax
        mov     es:[bx].FillPerSeg,dx
        pop     es                      ;es:di = pdevice

; if this is a GET then use extents of dib 
        cmp     OurSetGet,GET_CODE
        jne     DIBis_set
        mov     ax,word ptr [si].biWidth                ;get extents from DIB header
        mov     dx,word ptr [si].biHeight       

        jmp     short DIBMExit

DIBis_set:
        mov     ax,es:[di].bmWidth
        mov     dx,es:[di].bmHeight     

DIBMExit:
        mov     Xext,ax
        mov     Yext,dx
        xor     ax,ax                   ;X,Y hardcoded to 0 by MS VGA driver!
        mov     Xorg,ax                 ;see bmc_main.asm
        mov     Yorg,ax
        ret

CBMSExit:

cEnd


;----------------------------------------------------------------------------
;SetupGSPMemory - calculate the amount of source or dest. bitmap that
;                 will fit in gsp offscreen workspace in a single pass
; On Entry:
;               cx = amount of header requested                                 
;----------------------------------------------------------------------------

cProc   SetupGSPMemory,<NEAR,PUBLIC>,<>
        assumes ds,Data
cBegin
        mov     ax,OffScreenSize                ;get the available memory
        mov     dx,OffScreenSize+2              ;

        sub     ax,cx
        sbb     dx,0

        mov     bx,DIBSrcVars.ScanSize          ;calculate space needed for
        add     bx,DIBDestVars.ScanSize         ;one src/dest scanline
mem_set:                                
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
        

;----------------------------------------------------------------------------;
; RawDataTransfer - download/upload raw data to 34010                                   ;
;
;       On Entry:
;                       DS:SI - address to download from or upload to
;                          CX - number of bytes to download/upload
;                       DX:AX - GSPADDR to download to/upload from
;                       transfer_type - set to indicate upload or download
;       Assumptions:
;                       host map is less than 64k and does not cross
;                       segment boundary.
;       On Exit:
;                       DX:AX - next available GSPADDR
;                       DS:SI - next available HOSTADDR
;----------------------------------------------------------------------------;

cProc   RawDataTransfer,<NEAR,PUBLIC>,<es,bx>

cBegin

        push    dx                              ;save parms trashed by 
        push    ax                              ;_synchronize
        push    cx
        call    _synchronize                    ;make sure GSP is done with
        pop     cx                              ;off-screen memory
        pop     ax
        pop     dx


        push    ds
        push    si
        push    cx
        push    dx                              ;save parms for next available
        push    ax                              ;calculation
        push    cx

        push    0                               ;assume no bit reverse
        push    cx                              ;push nbr of bytes to send
                                                ;off-screen memory
        test    transfer_type,DOWNLOAD
        jz      do_upload

        push    dx                              ;send target address for send
        push    ax                              ;
        push    ds                              ;send address of bitmaps
        push    si                              ;

        cCall   _host2gsp                       ;send the bitmaps

        jmp     short raw_done

do_upload:

        push    ds                              ;send address of bitmaps
        push    si                              ;
        push    dx                              ;send target address for send
        push    ax                              ;

        cCall   _gsp2host                       ;send the bitmaps

raw_done:
        add     sp,12                           ;fix the stack
        pop     bx                              ;recover number of bytes sent
        xor     cx,cx
        shl     bx,1
        rcl     cx,1
        shl     bx,1
        rcl     cx,1
        shl     bx,1
        rcl     cx,1                            ;CX:BX = number of bits sent
        pop     ax
        pop     dx                              ;recover original gsp addr
        add     ax,bx
        adc     dx,cx                           ;add in number of bits sent
        pop     cx                              ;recover num. bytes sent
        pop     si                              ;and the src ptr
        pop     ds
        add     si,cx                           ;and update si
cEnd


;----------------------------------------------------------------------------;
; ValidateDIB - perform any validation required on user passed parms.        ;
;
;       On Entry:
;               Requires DS:SI point to DIB header on entry;
;               Requires ES:DI point to dest. device bitmap structure;
;       On Exit:
;               AX = 0, Carry flag set, if error, else
;               AX = number of colors used in colors array in DIB header
;----------------------------------------------------------------------------;

cProc   ValidateDIB,<NEAR,PUBLIC>

cBegin

        mov     ax,[si].biBitCount      ; get the bits per pel
        cmp     [si].biPlanes,1         ; no of color planes has to be 1
        jne     parameter_error         ; its an error
        cmp     es:[di].bmPlanes,1      ; no of color planes has to be 1
        jne     parameter_error         ; its an error

;----------------------------------------------------------------------------;
; validate the bits/pel count at this point. It has to be 1/4/8 or 24        ;
;----------------------------------------------------------------------------;

        xor     cx,cx                   ; will build up the serial no
        IRP     x,<1,4,8,24>
        cmp     ax,x
        je      bit_count_ok            ; valid count
        inc     cl
        ENDM
parameter_error_relay:
        jmp     short parameter_error
bit_count_ok:
        
;----------------------------------------------------------------------------;
; if the destination device is the display make sure it is enabled           ;
;----------------------------------------------------------------------------;

        mov     ax,es:[di].bmType
        or      ax,ax
        jz      dest_ok
        push    ds
        mov     ax,DataBASE
        mov     ds,ax
        assumes DS,Data
        test    eFlags,TIGAENABLED      ;is Screen enabled
        pop     ds
        assumes ds,nothing
        jz      parameter_error 
                
dest_ok:

;----------------------------------------------------------------------------;
; set up the number of color entries in the DIB header color table           ;
;----------------------------------------------------------------------------;

        mov     bl,cl
        xor     bh,bh
        shl     bx,1
        mov     ax,cs:NumColors[bx]
        cmp     set_or_get,GET_CODE     ; check for get code
        jz      short got_colors_used   ; if get, assume full color table
standard_color_calc:
        mov     bx,wptr [si].biClrUsed  ; just use the low word
        or      bx,bx
        jz      got_colors_used
        min_ax  bx
got_colors_used:
        clc
        jmp     short validate_exit

parameter_error:
        stc                

validate_exit:              

cEnd


;---------------------------------------------------------------------------
; CalcHeaderSize - determine the size and source of the DIB header and color
;                  translation table that will be passed to the GSP.
;--------------------------------------------------------------------------

cProc   CalcHeaderSize,<NEAR,PUBLIC>

; determine if we will use color table in DIB hdr, or the one pointed to by
; lpConversionInfo or none at all

cBegin
        mov     SizeConvInfo,0          ;assume no special download
        mov     ax,word ptr [si].biSize
        mov     SizeHeader,ax

        cmp     es:[di].bmBitsPixel,8   ;if less than 8 we'll use header tbl
        jne     check_dib_format

        cmp     OurSetGet,GET_CODE      ;if SET DIB then no special hdling
        je      calc_get_hdr_size
        
        mov     cx,wptr [si].biBitCount
        cmp     cx,24                   ;24 bit dib ?
        je      CHSExit

        mov     ax,1
        shl     ax,cl                   ;get number of colors
        shl     ax,1                    ;*2 for bytes per color in table
        add     SizeHeader,ax
        jmp     short CHSExit

calc_get_hdr_size:
        cmp     wptr [si].biBitCount,24 ; if 24bpp dib lpConv is 1024 bytes
        jne     dib_is84_or1
        mov     SizeConvInfo,1024
        jmp     short CHSExit

dib_is84_or1:

        cmp     wptr [si].biBitCount,8
        je      CHSExit
        mov     SizeConvInfo,256
        jmp     short CHSExit

check_dib_format:
        cmp     wptr [si].biBitCount,8  ;if dev is 4 or 1 and dib 8 or less
        ja      CHSExit                 ;color table is in dib header

        mov     ax,ColorsUsed
        mov     bx,SIZE RGBQuad         ;calculate and save size of header
        mul     bx
        add     SizeHeader,ax

CHSExit:
        
cEnd


sEnd    DIMapSeg

        end
