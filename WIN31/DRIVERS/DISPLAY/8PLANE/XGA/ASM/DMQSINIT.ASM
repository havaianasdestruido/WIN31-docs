;******************************************************************************
;
; NAME: DMQSINIT.ASM
;
; DESCRIPTION: Program to setup the XGA environment based on the EBIOS
;              DMQS (Display Mode Query/Set) services.
;
; CHANGE HISTORY:
;
;    10/25/91 <KJE> - Creation
;
;******************************************************************************
Name  DMQSINIT
page  60,132

;******************************************************************************
; Set up assembler environment.
;******************************************************************************
.286
.MODEL LARGE

;******************************************************************************
; Includes
;******************************************************************************
include   cmacros.inc
include   errcode.inc
include   message.inc
include   file.inc
include   memory.inc
include   string.inc
include   dmqsvga.inc
include   dmqsequ.inc
include   dmqsstrc.inc
include   dmqsdata.inc

;******************************************************************************
; Data Segment Definition Section
;******************************************************************************
; The DMQSDATA.ASM file contains the GLOBAL data area to be used by the below
; routines.

;******************************************************************************
; Data Segment Definition Section
;******************************************************************************
sBegin DATA

DMQSEnvVarName DB DMQS_ENV_STRING, 0

DMQSDefPath    DB DMQS_DEF_PATH, 0

DMQSPath       DB 100h DUP(0)

MCFPrefix      DB MCF_FILENAME_PREFIX, 0

MCFExtension   DB MCF_FILENAME_EXTENSION, 0

ExtDivider     DB FILENAME_EXT_DIVIDER, 0

FileNameBuffer DB 100h DUP(0)

TempBuffer     DB 100h DUP(0)

NullString     DB 0h

LastDMQSFound  DB FALSE

MCFFileHandle  DW ?

PathDividerStr DB PATH_DIVIDER_CHAR, 0

;========================================================================
; Data definition area for DMQS INT 10h Structure creation.
;========================================================================
len_sa   DW ?

savearea DB 'save area save area '
         DB 'save area save area '
         DB 'save area save area '
         DB 'save area save area '
         DB 'save area save area '
         DB 'save area save area '
         DB 'save area save area '
         DB 'save area save area '
         DB 'save area save area '
;========================================================================
; End data defintion area for DMQS INT 10h structure.
;========================================================================

sEnd

;******************************************************************************
; Code Segment Section
;******************************************************************************
createSeg  _INIT, INITSEG, WORD PUBLIC, CODE
sBegin  INITSEG

assumes CS, INITSEG
assumes DS, DATA
assumes ES, DATA

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc GetDMQSData,<FAR, PUBLIC>
cBegin

DATA_LEN EQU   20h

      push di
      push ax
      push es
      push bx

      mov  ax,ds
      mov  es,ax                     ; place to save data
      mov  di, OFFSET savearea
      mov  len_sa, 0
      mov  ax, 0C400h                ; get pos base from sys svcs
      int  15h
      mov  cx, 09h                   ; max slots + 1

slot:
      cli
      dec  cx
      cmp  cx,0                      ; is it planar?
      jnz  e1
      mov  al,0DFh
      out  94h,al                    ; enable planar for setup
      jmp  c1

e1:
      mov  ax,0C401h                 ; enable xga for setup
      mov  bx,cx                     ; slot number to bx
      int  15h

c1:
      in   ax,dx                     ; dx returned from c400, int 15
      cmp  ax,08fdah                 ; check pos id, for mwni
      jz   xga
      cmp  ax,08fdbh                 ; check for motorway too
      jz   xga                       ; not xga, next slot
      jmp  next

      ;========================================================================
      ; get data for int 10
      ;========================================================================

xga:
      mov  word ptr es:[di],020h     ; offset to next data block
      mov  byte ptr es:[di+5],cl     ; slot number
      mov  byte ptr es:[di+6],03h    ; xga funct level (hardcoded for mw)
      mov  byte ptr es:[di+7],0h     ; xga res level (hardcoded for mw)
      mov  byte ptr es:[di+8],0h     ; vendor
      mov  byte ptr es:[di+9],0h     ; vendor field
      xor  ax,ax
      push dx
      add  dx,2
      in   al,dx                     ; pos 102
      pop  dx
      mov  bx,ax
      and  ax,0Eh
      shl  ax,3                      ; calc i/o base
      add  ax,2100h
      mov  word ptr es:[di+0Ah],ax

      ;========================================================================
      ; mem mapped regs
      ;========================================================================

      mov  ax,bx                     ; calc rom base
      and  ax,0Eh
      shl  ax,2                      ; times 80h
      and  bx,0F0h                   ; bx = pos 2
      shl  bx,5
      add  bx,0C1C0h
      add  bx,ax
      mov  word ptr es:[di+0Ch],bx

      ;========================================================================
      ; Loc of  1 meg window
      ;========================================================================

      xor  ax,ax
      push dx
      add  dx,5
      in   al,dx                     ; pos 105
      and  ax,0Fh
      pop  dx
      mov  word ptr es:[di+0Eh],ax   ; loc of 1 meg window

      ;========================================================================
      ; loc of 4 meg window
      ;========================================================================

      xor  ax,ax
      push dx
      add  dx,4
      in   al,dx                     ; pos 104
      pop  dx
      mov  bx,ax
      and  bx,01
      cmp  bx,01h
      jz   yesap
      mov  word ptr es:[di+10h],0
      jmp  vmem

yesap:
      and  ax,0FEh
      shl  ax,4
      mov  bx,ax
      push dx
      add  dx,2
      in   al,dx                     ; pos 102
      pop  dx
      and  ax,0Eh
      shl  ax,1
      add  ax,bx
      mov  word ptr es:[di+10h],ax

      ;========================================================================
      ; video mem location
      ;========================================================================

vmem: mov  word ptr es:[di+12h],ax

      ;========================================================================
      ; monitor id
      ;========================================================================

      push dx
      mov  ax,word ptr es:[di+0Ah]   ; get io base
      mov  dx,ax
      add  dx,0Ah
      mov  al,052h
      out  dx,al                     ; select index reg 50
      add  dx,1
      in   al,dx                     ; read monitor type dont worry about
      pop  dx
      mov  bl,al                     ;    vsync, hsync for prototype
      and  bl,1
      mov  bh,bl
      mov  bl,al
      and  bl,2
      shl  bl,1
      add  bh,bl
      mov  bl,al
      and  bl,4
      shl  bl,2
      add  bh,bl
      mov  bl,al
      and  bl,8
      shl  bl,3
      add  bh,bl
      mov  byte ptr es:[di+14h],bh
      mov  byte ptr es:[di+15h],0

      ;========================================================================
      ; vram amount
      ;========================================================================

      push dx
      mov  ax,word ptr es:[di+0Ah]   ; get io base
      mov  dx,ax
      add  dx,0Ah
      mov  al,0
      out  dx,al                     ; select index reg 0
      add  dx,1
      in   al,dx                     ; read monitor mem config reg
      pop  dx
      and  al,03
      shl  al,1
      mov  byte ptr es:[di+16h],al

      add  di,data_len               ; point to next data block
      add  len_sa,data_len           ; increment length variable

      ;========================================================================
      ; reenable slot, go to next slot
      ;========================================================================
next:
      cmp  cx,0                      ; is it planar?
      jnz  e2
      mov  ax,0FFh
      out  094h,al                   ; enable planar
      jmp  c2

e2:
      mov  ax,0C402h                 ; enable xga
      mov  bx,cx                     ; slot number to bx
      int  15h

c2:   sti

      ;========================================================================
      ; loop on slot
      ;========================================================================
      cmp  cx,0
      jz   a1
      jmp  slot

a1:

      mov  word ptr es:[di-data_len],0h   ; last block has 0 pointer

      pop  bx
      pop  es
      pop  ax
      pop  di

      ;========================================================================
      ; Copy DMQS data structure to requested area before returning.
      ;========================================================================
      mov      si, offset savearea
      mov      cx, len_sa
      rep      movs byte ptr es:[di], ds:[si]
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc LoadDMQSData,<FAR, PUBLIC>
cBegin

      push    es

      mov     ax, ds
      mov     es, ax                   ; ES = Data segment of data buffer.

      mov     di, OFFSET DMQSConfig    ; DI = Offset of buffer.

      mov     ax, 1D01h                ; Read the DMQS data into the memory
                                       ;  area pointed to by ES:DI.

;     int     10h                      ; Issue the int 10h/1Dh DMQS service
                                       ;  call.

;KJE - Fix since DMQS TSR does not work correctly...it throws system into
; virtual mode and ES is corrupted.
      cCall   GetDMQSData

      pop     es

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc DMQSConvertSegToSel,<FAR, PUBLIC>
 ParmW SegmentValue
cBegin

      ;======================================================================
      ; Does DOS Support int 31h Handler (i.e. Are We In Protect Mode)?
      ;======================================================================
      mov     ax,1686h                ; Load service request.
      int     2Fh                     ; Ask the DOS 386 Interrupt to help.
      test    ax,ax                   ; Test the previous result.
      jnz     SkipSegmentConversion   ; Jump over if we are in real mode.

      ;======================================================================
      ; If we are in protect mode then we need to convert, otherwise
      ; indicate that no segemnt conversion is needed.
      ;======================================================================
      mov     bx, SegmentValue
      mov     ax, 2h                  ; FUNCTION: Convert segment to selector.
      int     31h                     ;  Call DOS 386 Interrupt handler: the
                                      ;  DPMI (DOS Protect Mode Interface)
                                      ;  handler.

      jmp     ConvertSegmentExit

SkipSegmentConversion:

      mov     ax, 0

ConvertSegmentExit:

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc MoveToNextMCF,<FAR, PUBLIC>
cBegin

      push    es

      mov     es, MCFSeg               ; Work in the segment of the MCF array.
      mov     si, CurrentMCF           ; Point to the offset of the current
                                       ;  MCF structure.

      mov     ax, es:[si].MCFModeSize  ; Load the offset of the next MCF.

      add     si, ax                   ; Add the total offset to the offset
                                       ;  of the current MCF structure.

      mov     CurrentMCF, si           ; Store the resulting offset in the
                                       ;  global.
      pop     es
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc CalcMCFRegIndex,<FAR, PUBLIC>
cBegin

      mov     si, MCFRegIndex
      mov     ax, SIZE MCFRegSetStruc
      mul     si
      mov     si, ax
      add     si, OFFSET MCFRegSet

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc CalcMCFIndex,<FAR, PUBLIC>
cBegin

      mov     si, DMQSIndex
      mov     ax, SIZE MCFModeStruc
      mul     si
      mov     si, ax
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc CalcDMQSIndex,<FAR, PUBLIC>
cBegin

      mov     si, DMQSIndex
      mov     ax, SIZE DMQSStruc
      mul     si
      mov     si, ax
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc SetEmptyMCFEntry,<FAR, PUBLIC>
cBegin

      mov     si, DMQSIndex            ; Set the weight to indicate no monitor
      shl     si, 1                    ;  is available.

      mov     WORD PTR ConfigWeights[si], NO_MONITOR_ATTACHED

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc DMQSIsColorMonitor,<FAR, PUBLIC>
cBegin

      mov     ax, MCFHeader.MonitorType
      cmp     ax, COLOR_CRT
      je      IsColor
      cmp     ax, COLOR_LCD
      je      IsColor

IsMono:

      mov     ax, FALSE
      jmp     DMQSIsColorExit

IsColor:

      mov     ax, TRUE

DMQSIsColorExit:

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc DMQSIsXGAInVGAMode,<FAR, PUBLIC>
  ParmW DMQSArrayIndex
cBegin

      push    ds                       ; Save environment.
      push    DMQSIndex
      push    dx

      mov     ax, SEG DMQSConfig
      mov     ds, ax

      mov     ax, DMQSArrayIndex
      mov     DMQSIndex, ax

      cCall   CalcDMQSIndex            ; Calculate index into DMQS array.

      add     si, OFFSET DMQSConfig    ; Add base offset to index.

      mov     dx, ds:[si].IORegBase
                                       ; Get the IO register base for the
                                       ;  XGA adapter card the DMQS structure
                                       ;  is referring to.

      in      al, dx                   ; Read the contents of the XGA
                                       ;  Adapter's Operating Mode Register
                                       ;  (Offset 0 from I/O register base).

      test    al, XGA_EXT_GRAPHICS_MODE
                                       ; Check if card is in Extended Graphics
                                       ;  Mode (Native Mode).
      jnz     DMQSIsInExtGraphMode

      mov     ax, TRUE

      jmp     DMQSIsXGAInVGAExit

DMQSIsInExtGraphMode:

      mov     ax, FALSE

DMQSIsXGAInVGAExit:

      pop     dx                       ; Restore environment.
      pop     DMQSIndex
      pop     ds
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc ChooseBestMCF,<FAR, PUBLIC>
  LocalW Factor
  LocalW Weight
  LocalW WeightIndex
cBegin


      push    es
      mov     es, MCFSeg

      mov     CurrentMCF, 0h           ; Initialize MCF array offset index.
      mov     MCFCount, 0              ; Initialize MCF count.

      mov     si, DMQSIndex            ; Initialize the weight value.
      shl     si, 1
      mov     WeightIndex, si          ; Save index away for future use.
      mov     WORD PTR ConfigWeights[si], 0

TestNextMCF:

      mov     Weight, 0                ; Initialize weight for next MCF.

      ;========================================================================
      ; Compute XGA Level weight.
      ;========================================================================
      cCall   CalcDMQSIndex
      add     si, OFFSET DMQSConfig
      mov     ah, 0
      mov     al, ds:[si].XGAFLevelId
      mov     Factor, DMQS_LEVEL_FACTOR
      mul     Factor
      mov     Weight, ax

      ;========================================================================
      ; Compute XGA Color Weight.
      ;========================================================================
      cCall   DMQSIsColorMonitor
      cmp     ax, TRUE
      jne     MonoMonitorFound

ColorMonitorFound:

      mov     ax, 1
      jmp     ComputeColorWeight

MonoMonitorFound:

      mov     ax, 0

ComputeColorWeight:

      mov     Factor, DMQS_COLOR_FACTOR
      mul     Factor
      add     Weight, ax

      ;========================================================================
      ; Compute XGA VRAM size weight.
      ;========================================================================
      cCall   CalcDMQSIndex
      add     si, OFFSET DMQSConfig
      mov     ah, 0
      mov     al, ds:[si].VRAMSize
      mov     Factor, DMQS_VRAM_FACTOR
      mul     Factor
      add     Weight, ax

      ;========================================================================
      ; Compute XGA Resolution and Glass Size weight.
      ;========================================================================
      mov     si, CurrentMCF
      mov     ax, es:[si].ResWidth
      mov     bx, es:[si].ResHeight
      add     ax, bx                   ; Add Resolution width and height.

      mov     bx, DMQS_BASE_HOR_RES
      add     bx, DMQS_BASE_VERT_RES
      mov     dx, 0
      div     bx                       ; Divide by normalized base value.

      mov     cx, ax                   ; Store results in CX

      cmp     dx, 0                    ; Check for remainder.
      je      ComputeWidthHeight       ; If none go to next section.

      sub     bx, dx                   ; Obtain roundup value.
      cmp     bx, dx
      jge     ComputeWidthHeight
      inc     cx                       ; Add roundup to CX results.

ComputeWidthHeight:

      mov     ax, MCFHeader.MilWidth
      mov     bx, MCFHeader.MilHeight
      add     ax, bx                   ; Add Screen width and height.

      mov     bx, DMQS_BASE_WIDTH
      add     bx, DMQS_BASE_HEIGHT
      mov     dx, 0
      div     bx                       ; Divide by normalized base value.

      add     cx, ax                   ; Add results to CX.

      cmp     dx, 0                    ; Check for remainder.
      je      AddWidthHeight

      sub     bx, dx                   ; Obtain roundup value.
      cmp     bx, dx
      jge     AddWidthHeight
      inc     cx                       ; Add roundup to CX results.

AddWidthHeight:

      mov     ax, cx
      mov     Factor, DMQS_RES_FACTOR
      mul     Factor

      add     Weight, ax               ; DX will contain the resulting
                                       ;  weighting value.

      ;========================================================================
      ; Compare the weight of this mode with the weight of the currently
      ; "Best" mode and see if we have found a "Better" mode. If so, then
      ; set the best mode to be the current mode found....a bubble sort type
      ; thing...where the best will surface once all comparisons have been
      ; completed.
      ;========================================================================
      mov     si, WeightIndex
      mov     dx, WORD PTR ConfigWeights[si]
      cmp     dx, Weight
      jl      SwapWithBetterMode
      jmp     GotoNextMCF

SwapWithBetterMode:

      ;========================================================================
      ; Copy the structure into the global MCF array containing the best Mode.
      ;========================================================================
      cCall   CalcMCFIndex             ; Calculate the index into the global
                                       ;  MCF array based on the current DMQS
                                       ;  index.

      add     si, OFFSET MCFConfig     ; Add the base address to the offset
                                       ;  returned in SI.
      mov     di, CurrentMCF
      mov     ax, es:[di].MCFModeSize  ; Get the number of bytes to copy.

      cCall   MemCopy <es, CurrentMCF, ds, si, ax>

      ;========================================================================
      ; Save away into the weight array the better weight, corresponding to
      ; the MCF just copied.
      ;========================================================================
      mov     si, WeightIndex
      mov     dx, Weight
      mov     WORD PTR ConfigWeights[si], dx

GotoNextMCF:

      cCall   MoveToNextMCF
      inc     MCFCount

      mov     al, MCFHeader.ModeCount
      cmp     MCFCount, al

      jge     ExitChooseBest
      jmp     TestNextMCF

ExitChooseBest:

      pop     es
cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc ChooseBestDMQS,<FAR, PUBLIC>
  LocalW NextWeight
cBegin

      mov     cx, DMQSCount            ; Set loop count.
      dec     cx                       ; Exclude the first DMQS entry, since
                                       ;  it becomes the best choice to start
                                       ;  things off.

      mov     NextWeight, 1            ; Start at SECOND weight record.
      mov     BestDMQSIndex, 0         ; Initialize index: first entry
                                       ;  automatically becomes best to
                                       ;  start things off.

      cmp     cx, 0                    ; See if there is only one XGA
                                       ;  available.

      je      BestDMQSExit

CheckNextWeight:

      mov     si, NextWeight           ; Get the next weight to compare.
      shl     si, 1                    ; Adjust for DW size of array.
      mov     ax, WORD PTR ConfigWeights[si]

      cmp     ax, NO_MONITOR_ATTACHED
      je      BestDMQSLoop

      mov     si, BestDMQSIndex        ; Get the currently best weight.
      shl     si, 1                    ; Adjust for DW size of array.
      mov     bx, WORD PTR ConfigWeights[si]

      cmp     ax, bx                   ; Compare the two weights.
      jle     BestDMQSLoop             ; If not better then skip to the next.

      mov     ax, NextWeight
      mov     BestDMQSIndex, ax

BestDMQSLoop:

      inc     NextWeight
      loop    CheckNextWeight

BestDMQSExit:

cEnd

;******************************************************************************
;
; FUNCTION: ReadMCFFile
;
; PARAMETERS:
;
;  FileHandle - File handle of the MCF file opened with READ access.
;
; RETURN:
;
;  AX - RC_SUCCESS - If data successfully read in.
;       RC_FAILURE - If error occurred and data not read in.
;
;******************************************************************************
cProc ReadMCFFile,<FAR, PUBLIC>
cBegin

      mov     cx, SIZE MCFHeaderStruc  ; CX = byte count for file read service
                                       ;  call.

      mov     dx, offset MCFHeader     ; DX = Offset of buffer.
      mov     bx, MCFFileHandle        ; BX = MCF File handle.
      cCall   ReadFile <bx, cx, ds, dx>; Read MCF data from file.

      cmp     ax, RC_FILE_READ_FAILURE ; Check for any file access errors
      je      MCFReadFailure           ;  and handle them appropriately.

      cmp     ax, RC_FILE_PARTIAL_READ
      je      MCFReadFailure

      mov     ax, MCFHeader.FileSize   ; Calculate the remaining bytes to
                                       ;  read in for the MCF Mode Data.

      sub     ax, SIZE MCFHeaderStruc

      mov     MCFArraySize, ax         ; Save away byte size of MCF mode
                                       ;  data array.

      cCall   MemAlloc <ax>            ; Do request to obtain memory.

      jc      MCFAllocFailure          ; If carry bit set then memory
                                       ;  allocation failed.

      mov     MCFSeg, ax               ; Move segment address of newly allocated
                                       ;  memory into global mode ptr variable.

      mov     cx, MCFArraySize         ; CX = byte count for file read service
      mov     dx, 0h                   ; DX = Offset of buffer.
      mov     bx, MCFFileHandle        ; BX = DMQS File handle.
      push    ds                       ; Save current data segment.
      mov     ds, MCFSeg               ; DS = Data segment of data buffer
                                       ;  allocated.
      cCall   ReadFile <bx, cx, ds, dx>; Read MCF data into array.

      pop     ds                       ; Restore previous data segment.

      cmp     ax, RC_FILE_READ_FAILURE ; Check for any file access errors
      je      MCFReadFailure           ;  and handle them appropriately.

      cmp     ax, RC_FILE_PARTIAL_READ
      je      MCFReadFailure

      mov     ax, RC_SUCCESS           ; Completed function, indicate
                                       ;  success and return.
      jmp     MCFCloseUp

MCFAllocFailure:

      cCall   DisplayMessage <RC_MEM_ALLOC_FAILURE, 0, 0>
      jmp     MCFFailure

MCFReadFailure:

      cCall   DisplayMessage <ax, 0, 0>

MCFFailure:

      mov     ax, RC_FAILURE

MCFCloseUp:

      mov     bx, MCFFileHandle        ; Get file handle to close the file.
      cCall   CloseFile <bx>           ; Close the MCF data file.
      jmp     ReadMCFExit

ReadMCFExit:

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc GetDMQSPath,<FAR, PUBLIC>
cBegin

      ;========================================================================
      ; Get the DMQS path from the DOS environment variable.
      ;========================================================================
      mov     ax, OFFSET DMQSEnvVarName
      mov     bx, OFFSET DMQSPath
      cCall   GetDOSEnvVar <ds, ax, ds, bx>

      cmp     ax, RC_FAILURE
      je      UseDefaultDMQSPath

      ;========================================================================
      ; Check the end of the path string to make sure there is a path divider
      ; character. If there is not a path divider character, then add one.
      ;========================================================================
      mov     ax, OFFSET DMQSPath
      cCall   StrLen <ds, ax>

      ;========================================================================
      ; Locate ourselves at the last character in the DMQS path string and
      ; determine if there is a path divider at the end.
      ;========================================================================
      dec     si
      add     si, OFFSET DMQSPath
      cmp     BYTE PTR [si], PATH_DIVIDER_CHAR
      je      GetDMQSPathExit

      ;========================================================================
      ; Add a path divider character at the end of the DMQS path.
      ;========================================================================
      mov     ax, OFFSET PathDividerStr
      mov     bx, OFFSET DMQSPath
      cCall   StrCat <ds, ax, ds, bx>
      jmp     GetDMQSPathExit

UseDefaultDMQSPath:

      ;========================================================================
      ; Copy the default DMQS path into the DMQS Path buffer.
      ;========================================================================
      mov     ax, OFFSET DMQSDefPath
      mov     bx, OFFSET DMQSPath
      cCall   StrCopy <ds, ax, ds, bx>

GetDMQSPathExit:

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc BuildMCFFileName,<FAR, PUBLIC>
  ParmW MonitorIDNumber
cBegin

      ;========================================================================
      ; Copy filename prefix into filename.
      ;========================================================================
      mov     ax, OFFSET MCFPrefix
      mov     bx, OFFSET FilenameBuffer
      cCall   StrCat <ds, ax, ds, bx>

      ;========================================================================
      ; Append the monitor ID number to the file name prefix.
      ;========================================================================
      mov     ax, OFFSET FileNameBuffer
      cCall   StrLen <ds, ax>
      add     si, OFFSET FileNameBuffer

      mov     bx, MonitorIDNumber
      cCall   BinToHexString <bx, ds, si>

      ;========================================================================
      ; Append the file/ext divider (".") to the file name.
      ;========================================================================
      mov     ax, OFFSET ExtDivider
      mov     bx, OFFSET FileNameBuffer
      cCall   StrCat <ds, ax, ds, bx>

      ;========================================================================
      ; Append the MCF filename extension to the file name.
      ;========================================================================
      mov     ax, OFFSET MCFExtension
      mov     bx, OFFSET FileNamebuffer
      cCall   StrCat <ds, ax, ds, bx>

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc OpenMCFFile,<FAR, PUBLIC>
cBegin

      ;========================================================================
      ; Copy the DMQS path into our file name buffer.
      ;========================================================================
      mov     ax, OFFSET DMQSPath
      mov     bx, OFFSET FileNameBuffer
      cCall   StrCopy <ds, ax, ds, bx>

      ;========================================================================
      ; Get the monitor ID number associated with the next DMQS structure.
      ;========================================================================
      cCall   CalcDMQSIndex
      add     si, OFFSET DMQSConfig
      mov     bx, [si].CompMonID

      cCall   BuildMCFFileName <bx>    ; Build the file name for the MCF
                                       ;  file.

      ;========================================================================
      ; Now make the file open request to open the MCF file.
      ;========================================================================
      mov     ax, 0h                   ; AL = Access mode (Read).
      mov     dx, OFFSET FileNameBuffer; DX = Filename in ASCIIZ string format.
      cCall   OpenFile <ax, ds, dx>    ; Open MCF Data file.

      jnc     OpenMCFFileExit          ; Check for a file open error.

OpenMCFError1:

      cmp     ax, OPEN_FILE_NOT_FOUND  ; If file not found report error.
      jne     OpenMCFError2

      cCall   DisplayMessage <RC_FILE_NOT_FOUND, ds, dx>

      jmp     MCFFileMissing

OpenMCFError2:

      cmp     ax, OPEN_PATH_NOT_FOUND  ; If path not found report error.
      jne     MCFFileMissing

      cCall   DisplayMessage <RC_PATH_NOT_FOUND , ds, dx>

MCFFileMissing:

      cCall   CalcDMQSIndex
      add     si, OFFSET DMQSConfig

      mov     bh, 0
      mov     bl, ds:[si].SlotNumber
      mov     si, OFFSET TempBuffer
      cCall   BinToHexString <bx, ds, si>

      cCall   DisplayMessage <RC_MCF_FILE_MISSING, ds, si>

      ;========================================================================
      ; If we have reached this point, then we have failed to locate the
      ; MCF file. So, display the appropriate error message and set the
      ; return code to exit the Device Driver initialization.
      ;========================================================================

OpenMCFErrorExit:

      mov     ax, RC_FAILURE

OpenMCFFileExit:

cEnd

;******************************************************************************
; FUNCTION
;******************************************************************************
cProc LoadMCFFile,<FAR, PUBLIC>
cBegin

      cCall   OpenMCFFile              ; Find and open the MCF File.

      cmp     ax, RC_FAILURE
      je      LoadMCFError

      mov     MCFFileHandle, ax        ; Save the file handle for the MCF
                                       ;  file.

      cCall   ReadMCFFile              ; Now that the MCF file is open, read
                                       ;  in the data into the internal array
                                       ;  for processing.

      cmp     ax, RC_FAILURE           ; Check to see if errors occurred.
      je      LoadMCFError

      mov     ax, RC_SUCCESS
      jmp     LoadMCFExit

LoadMCFError:

      mov     ax, RC_FAILURE           ; Indicate failure in finding the MCF
                                       ;  file.
LoadMCFExit:

cEnd

;*****************************************************************************
; FUNCTION
;*****************************************************************************
cProc BuildPhyDevInfoStruc,<FAR, PUBLIC>
  LocalW DevInfoOffset
  LocalW DMQSOffset
  LocalW MCFOffset
  LocalW PelsPerInch
  LocalW LogPelsPerInch
cBegin

      mov     ax, OFFSET DMQSPhyDevInfo
      mov     DevInfoOffset, ax        ; Set the offset value for the
                                       ;  physical device info structure.


      mov     ax, BestDMQSIndex        ; Set base index to calulate offsets
      mov     DMQSIndex, ax            ;  from.

      cCall   CalcDMQSIndex            ; Set the offset to the DMQS structure
      add     si, OFFSET DMQSConfig    ;  with the information for the best
      mov     DMQSOffset, si           ;  choice.

      cCall   CalcMCFIndex             ; Set the offset to the MCF structure
      add     si, OFFSET MCFConfig     ;  with the information for the best
      mov     MCFOffset, si            ;  choice.

      ;=======================================================================
      ; Set the VRAM size of the PhyDevInfo structure.
      ;=======================================================================
      mov     si, DMQSOffset
      mov     ah, 0
      mov     al, [si].VRAMSize
      mov     si, DevInfoOffset
      mov     [si].PdiVramSize, ax

      ;=======================================================================
      ; Set the Pels Per Inch of the PhyDevInfo structure.
      ;=======================================================================
      mov     si, MCFOffset
      mov     ax, [si].ResWidth

      mov     si, OFFSET MCFHeader
      mov     bx, [si].MilWidth
      mov     dx, 0

      div     bx
      mov     cx, MM_TO_INCH_FACTOR
      mul     cx

      mov     si, DevInfoOffset
      mov     [si].PdiPelsPerInch, ax
      mov     PelsPerInch, ax          ; Save away for later use

      ;=======================================================================
      ; Set the Horizontal Size of the PhyDevInfo structure.
      ;=======================================================================
      mov     si, OFFSET MCFHeader
      mov     ax, [si].MilWidth

      mov     si, DevInfoOffset
      mov     [si].PdiHorzSize, ax

      ;=======================================================================
      ; Set the Vertical Size of the PhyDevInfo structure.
      ;=======================================================================
      mov     si, OFFSET MCFHeader
      mov     ax, [si].MilHeight

      mov     si, DevInfoOffset
      mov     [si].PdiVertSize, ax

      ;=======================================================================
      ; Set the Logical Pels Per Inch of the PhyDevInfo structure.
      ;=======================================================================
      cmp     PelsPerInch, LOGICAL_PEL_HIGH
      jl      CheckLogPelLow

      mov     LogPelsPerInch, LOGICAL_PEL_HIGH
      jmp     SetLogPelValue

CheckLogPelLow:

      cmp     PelsPerInch, LOGICAL_PEL_LOW
      jg      FingNearestLogPelValue

      mov     LogPelsPerInch, LOGICAL_PEL_LOW
      jmp     SetLogPelValue

FingNearestLogPelValue:

      mov     ax, LOGICAL_PEL_HIGH     ; Compute middle range value.
      add     ax, LOGICAL_PEL_LOW      ; (HIGH + LOW) / 2
      shr     ax, 1                    ; Divide by 2.

      cmp     PelsPerInch, ax
      jl      ChooseLowLogPels

      mov     LogPelsPerInch, LOGICAL_PEL_HIGH
      jmp     SetLogPelValue

ChooseLowLogPels:

      mov     LogPelsPerInch, LOGICAL_PEL_LOW
      jmp     SetLogPelValue

SetLogPelValue:

      mov     si, DevInfoOffset
      mov     ax, LogPelsPerInch
      mov     [si].PdiLogicalPels, ax

;.386
;      mov     si, MCFOffset
;
;      xor     eax, eax                 ; Multiply Pels/Inch by ResWidth/16
;      mov     ax, [si].ResWidth
;      shr     ax, 4
;      xor     ebx, ebx
;      mov     bx, PelsPerInch
;      mul     bx
;
;      xor     edx, edx                 ; Divide result in AX by ResHeight/16
;      xor     ebx, ebx
;      mov     bx, [si].ResHeight
;      shr     bx, 4
;      div     bx
;
;      mov     si, DevInfoOffset
;      mov     [si].PdiLogicalPels, ax
;.286

      ;=======================================================================
      ; Set the Horizontal Resolution of the PhyDevInfo structure.
      ;=======================================================================
      mov     si, MCFOffset
      mov     ax, [si].ResWidth

      mov     si, DevInfoOffset
      mov     [si].PdiHorzRes, ax

      ;=======================================================================
      ; Set the Vertical Resolution of the PhyDevInfo structure.
      ;=======================================================================
      mov     si, MCFOffset
      mov     ax, [si].ResHeight

      mov     si, DevInfoOffset
      mov     [si].PdiVertRes, ax

      ;=======================================================================
      ; Set the Bits Per Pixel of the PhyDevInfo structure.
      ;=======================================================================
      mov     si, DMQSOffset
      mov     al, [si].XGAFLevelID
      cmp     al, EXPRESSWAY_3_ID      ; Compare XGA Function Level with
      jle     SetPhyDevInfo8BPP        ;  the level 3 ID. If less than Level
                                       ;  3 then the XGA can only support
                                       ;  at most 8 BPP.

      mov     ax, 16
      jmp     MoveBPPtoPhyDevInfo

SetPhyDevInfo8BPP:

      mov     ax, 8

MoveBPPtoPhyDevInfo:

      mov     si, DevInfoOffset
      mov     [si].PdiBitsPixel, ax

cEnd

;*****************************************************************************
; FUNCTION
;*****************************************************************************
cProc DMQSGetLowResForBestXGA,<FAR, PUBLIC>
  LocalW MCFSelected
  LocalW LastResWidth
  LocalB MCFCurrentCount
cBegin

      push    es
      push    DMQSIndex

      mov     ax, MCFSeg
      mov     es, ax

      mov     LastResWidth, 07FFFh     ; Set Max width to start things off.

      mov     CurrentMCF, 0            ; Set GLOBAL index.
      mov     MCFCurrentCount, 0       ; Initialize MCF count; used to know
                                       ;  when we have reached the last MCF
                                       ;  structure in the dynamic array.

      mov     si, 0                    ; Start off with the first MCF
                                       ;  structure.

CompareNextRes:

      mov     ax, es:[si].ResWidth
      cmp     ax, LastResWidth
      jge     SkipToNextMCF

      mov     ax, CurrentMCF
      mov     MCFSelected, ax

      jmp     SkipToNextMCF

SkipToNextMCF:

      inc     MCFCurrentCount

      mov     al, MCFHeader.ModeCount
      cmp     MCFCurrentCount, al

      jge     FoundLowResMode

      cCall   MoveToNextMCF
      jmp     CompareNextRes

FoundLowResMode:

      ;========================================================================
      ; Copy the structure into the global MCF array containing the best Mode.
      ;========================================================================
      mov     ax, BestDMQSIndex        ; Need the index of the BEST XGA.
      mov     DMQSIndex, ax

      cCall   CalcMCFIndex             ; Calculate the index into the global
                                       ;  MCF array based on the current DMQS
                                       ;  index.

      add     si, OFFSET MCFConfig     ; Add the base address to the offset
                                       ;  returned in SI.
      mov     di, CurrentMCF
      mov     ax, es:[di].MCFModeSize  ; Get the number of bytes to copy.

      cCall   MemCopy <es, CurrentMCF, ds, si, ax>

      pop     DMQSIndex
      pop     es

cEnd

;*****************************************************************************
; FUNCTION
;*****************************************************************************
cProc DMQSSetXGAAddrBases,<FAR, PUBLIC>
  ParmW VRAMBaseSeg
  ParmW VRAMBaseOff
  ParmW IORegBaseSeg
  ParmW IORegBaseOff
  ParmW MemRegBaseSeg
  ParmW MemRegBaseOff
  ParmW DMQSIndexOffset
cBegin

      push    ds
      push    si
      push    es
      push    di
      push    DMQSIndex

      ;=======================================================================
      ; Position ourselves to the DMQS structure corresponding to the BEST
      ; XGA available on the system.
      ;=======================================================================
      mov     ax, DMQSIndexOffset
      mov     DMQSIndex, ax
      cCall   CalCDMQSIndex
      add     si, OFFSET DMQSConfig
      mov     ax, SEG DMQSConfig
      mov     ds, ax

      ;=======================================================================
      ; Set the VRAM Base.
      ;=======================================================================
      mov     es, VRAMBaseSeg
      mov     di, VRAMBaseOff
      mov     ax, ds:[si].VRAMBase
      shl     ax, 4                    ; Move Segment value into the high end
                                       ;  of the word.
      mov     WORD PTR es:[di], ax

      ;=======================================================================
      ; Set the I/O Register Base.
      ;=======================================================================
      mov     es, IORegBaseSeg
      mov     di, IORegBaseOff
      mov     ax, ds:[si].IORegBase
      mov     WORD PTR es:[di], ax

      ;=======================================================================
      ; Set the Memory Mapped Register Base.
      ;
      ; !!NOTE!!
      ;
      ; The value for the Memory Register base segement does not account for
      ; virtual memory mapping (i.e. Protect Mode). Therefore, any reference
      ; to this segemt must be made using the computed SELECTOR value that
      ; is derived from this MemRegBase value.
      ;
      ;=======================================================================
      mov     es, MemRegBaseSeg
      mov     di, MemRegBaseOff
      mov     ax, ds:[si].MemRegBase
      mov     WORD PTR es:[di], ax

      pop     DMQSIndex
      pop     di
      pop     es
      pop     si
      pop     ds

cEnd

;*****************************************************************************
; FUNCTION
;*****************************************************************************
cProc DMQSSetVGAMode,<FAR, PUBLIC>
  ParmW DMQSArrayIndex

  LocalW IndexRegPort
  LocalW MCFOffset
  LocalW VRAMBaseLocal
  LocalW IndexRegBase
  LocalW MemBase
cBegin

      push    ds
      push    es
      push    DMQSIndex

      mov     ax, DMQSArrayIndex
      mov     DMQSIndex, ax

      mov     ax, SEG MCFConfig
      mov     ds, ax

      ;=======================================================================
      ; Get the offset to the MCF structure corresponding to the index
      ; provided.
      ;=======================================================================
      cCall   CalcMCFIndex
      add     si, OFFSET MCFConfig
      mov     MCFOffset, si

      ;=======================================================================
      ; Get the base registers for the selected DMQS structure corresponding
      ; to an XGA.
      ;=======================================================================
      lea     ax, VRAMBaseLocal
      lea     bx, IndexRegBase
      lea     cx, MemBase
      cCall   DMQSSetXGAAddrBases <ss, ax, ss, bx, ss, cx, DMQSIndex>

      ;=======================================================================
      ; Convert the Memory Register base address to the DPM selector, if
      ; necessary.
      ;=======================================================================
      mov     ax, MemBase
      cCall   DMQSConvertSegToSel <ax>

      cmp     ax, 0
      je      VGAModeNoSegConversion

      mov     MemBase, ax

VGAModeNoSegConversion:

      mov     ax, MemBase
      mov     es, ax                   ; Put the XGA Memory mapped register
                                       ;  segment in ES for future reference.

      ;=======================================================================
      ; Get the Index Register port number to output to for XGA Indexed
      ; Register setting.
      ;=======================================================================
      mov     ax, IndexRegBase
      add     ax, XGA_INDEX_REGISTER
      mov     IndexRegPort, ax


      ;=======================================================================
      ; Write the VGA mode data to the XGA hardware.
      ;=======================================================================
      mov     di, IndexRegBase         ; Get the Index Register Base value.
      mov     bx, 1h                   ; Aperture Control Register.
      add     di, bx                   ; Add Memory Base Offset.
      mov     ah, 0h                   ; ACR <= 0h
      mov     BYTE PTR es:[di], ah     ; Move data to memory mapped register
                                       ;  offset [DI].


      mov     di, IndexRegBase         ; Get the Index Register Base value.
      mov     bx, 4h                   ; Interrupt Disable.
      add     di, bx                   ; Add Memory Base Offset.
      mov     ah, 0h                   ; ID <= 0h
      mov     BYTE PTR es:[di], ah     ; Move data to memory mapped register
                                       ;  offset [DI].


      mov     di, IndexRegBase         ; Get the Index Register Base value.
      mov     bx, 5h                   ; Clear Interrupts.
      add     di, bx                   ; Add Memory Base Offset.
      mov     ah, 0FFh                 ; CI <= 0FFh
      mov     BYTE PTR es:[di], ah     ; Move data to memory mapped register
                                       ;  offset [DI].

      ;=======================================================================
      ; Set Indexed Register Information.
      ;=======================================================================
      mov     dx, IndexRegPort         ; Get the Index Register Port Number.

      mov     ah, 0FFh                 ; Data to write (Blank Display).
      mov     al, 64h                  ; REG = Pallete Mask.
      out     dx, ax                   ; Do the write to the Index Register.

      mov     ah, 15h                  ; Data to write (Prepare for reset).
      mov     al, 50h                  ; REG = Display Control 1.
      out     dx, ax                   ; Do the write to the Index Register.

      mov     ah, 14h                  ; Data to write (Reset CRTC).
      mov     al, 50h                  ; REG = Display Control 1.
      out     dx, ax                   ; Do the write to the Index Register.

      mov     ah, 00h                  ; Data to write (Scale Normal).
      mov     al, 51h                  ; REG = Display Control 2.
      out     dx, ax                   ; Do the write to the Index Register.

      mov     ah, 04h                  ; Data to write (Select VGA Oscillator).
      mov     al, 54h                  ; REG = Clock freq select 1.
      out     dx, ax                   ; Do the write to the Index Register.

      mov     ah, 00h                  ; Data to write (VGA Clock).
      mov     al, 70h                  ; REG = Clock freq select 2.
      out     dx, ax                   ; Do the write to the Index Register.

      mov     ah, 20h                  ; Data to write (No VSYN Interrupts).
      mov     al, 2Ah                  ; REG = VSYNC Pulse End.
      out     dx, ax                   ; Do the write to the Index Register.

      ;=======================================================================
      ; Set VGA mode in operating mode memory base register.
      ;=======================================================================
      mov     di, IndexRegBase         ; Get the Index Register Base value.
      mov     bx, 0h                   ; Operating Mode.
      add     di, bx                   ; Add Memory Base Offset.
      mov     ah, 1h                   ; OM <= 1h
      mov     BYTE PTR es:[di], ah     ; Move data to memory mapped register
                                       ;  offset [DI].

      ;=======================================================================
      ; Set DOS VGA environment.
      ;=======================================================================
      cCall   GetVGAMode               ; Query the DOS VGA mode and use
      cCall   SetVGAMode <ax>          ;  that mode to reset the XGA into
                                       ;  queried VGA mode.

      pop     DMQSIndex
      pop     es
      pop     ds

cEnd

;*****************************************************************************
; FUNCTION
;*****************************************************************************
cProc DMQSInitXGAModeRegs,<FAR, PUBLIC>
  ParmW DMQSArrayIndex

  LocalW MCFOffset
  LocalW VRAMBaseLocal
  LocalW IndexRegBase
  LocalW MemBase
  LocalW LastTripletOffset
  LocalW IndexRegPort
cBegin

      push    ds
      push    es
      push    DMQSIndex

      mov     ax, DMQSArrayIndex
      mov     DMQSIndex, ax

      mov     ax, SEG MCFConfig
      mov     ds, ax

      ;=======================================================================
      ; Get the offset to the MCF structure corresponding to the index
      ; provided.
      ;=======================================================================
      cCall   CalcMCFIndex
      add     si, OFFSET MCFConfig
      mov     MCFOffset, si

      ;=======================================================================
      ; Get the base registers for the selected DMQS structure corresponding
      ; to an XGA.
      ;=======================================================================
      lea     ax, VRAMBaseLocal
      lea     bx, IndexRegBase
      lea     cx, MemBase
      cCall   DMQSSetXGAAddrBases <ss, ax, ss, bx, ss, cx, DMQSIndex>

      ;=======================================================================
      ; Convert the Memory Register base address to the DPM selector, if
      ; necessary.
      ;=======================================================================
      mov     ax, MemBase
      cCall   DMQSConvertSegToSel <ax>

      cmp     ax, 0
      je      XGAInitNoSegConversion

      mov     MemBase, ax

XGAInitNoSegConversion:

      mov     ax, MemBase
      mov     es, ax                   ; Put the XGA Memory mapped register
                                       ;  segment in ES for future reference.

      ;=======================================================================
      ; Get the Index Register port number to output to for XGA Indexed
      ; Register setting.
      ;=======================================================================
      mov     ax, IndexRegBase
      add     ax, XGA_INDEX_REGISTER
      mov     IndexRegPort, ax

      ;=======================================================================
      ; Get the offset value within the selected MCF that will point us to
      ; the triplet structures to be written to the XGA hardware.
      ;=======================================================================
      mov     si, MCFOffset
      mov     ax, [si].MCFModeSize
      add     ax, MCFOffset
      mov     LastTripletOffset, ax

      mov     MCFRegIndex, 0

OutputNextRegister:

      cCall   CalcMCFRegIndex          ; Get the offset to the next triplet
      add     si, MCFOffset            ;  structure to be written.

      cmp     si, LastTripletOffset    ; Check if we are beyon the last
      jge     FinishedTriplets         ;  triplet structure. If so, then
                                       ;  we have completed setting the
                                       ;  XGA hardware registers.

      mov     ah, [si].RegValue        ; AL contains value to write to the
                                       ;  register w/ AH being cleared out.

      mov     bl, [si].RegType         ; Determine the type of register
      cmp     bl, DMQS_INDEXED_REG     ;  we are setting (Memory Mapped OR
      je      InitXGAIndexRegister     ;  Indexed).

InitXGADirectRegister:

      mov     di, [si].IORegBase       ; Get the Index Register Base value.
      mov     bh, 0
      mov     bl, [si].RegIndex        ; Add to the Index Register Base the
      add     di, bx                   ;  index register offset to be written
                                       ;  to.

      mov     BYTE PTR es:[di], ah     ; Move data to memory mapped register
      jmp     SkipToNextTriplet        ;  offset [DI].

InitXGAIndexRegister:

      mov     dx, IndexRegPort         ; Get the Index Register Port Number.

      mov     al, [si].RegIndex        ; Place the data to be written into
                                       ;  AL, AH will already contain the
                                       ;  indexed register to be written to.

      out     dx, ax                   ; Do the write to the Index Register
                                       ;  Access port.

SkipToNextTriplet:

      inc     MCFRegIndex
      jmp     OutputNextRegister

FinishedTriplets:

      pop     DMQSIndex
      pop     es
      pop     ds

cEnd

;*****************************************************************************
; FUNCTION
;*****************************************************************************
cProc DMQSGetXGAConfig,<FAR, PUBLIC>
  ParmD pInfoPtr                       ; Returns pointer to data structure.

  LocalW XGAFound
cBegin

      push    ds
      mov     ax, SEG DMQSPhyDevInfo
      mov     ds, ax

      ;=======================================================================
      ; When we enter this routine we assume that the EBIOS INT 10h/1Dh
      ; service is supported and that it will not fail.
      ;=======================================================================
      mov     ax, 1D00h                ; Obtain the size of the DMQS
                                       ;  Data array to be read in (AL=00).

      int     10h                      ; Issue the int 10h/1Dh DMQS service
                                       ;  call.

      mov     DMQSConfigSize, bx       ; On return BX contains the number of
                                       ;  bytes in the DMQS data array.

      mov     bx, MAX_SYSTEM_SLOTS

      mov     ax, SIZE DMQSStruc
      mul     bx                       ; Calculate size of in memory array
      jnc     CheckActualDMQSSize      ;  and make sure it is inside the
                                       ;  64K segment size.

      jmp     GetDMQSConfigError

CheckActualDMQSSize:

      cmp     DMQSConfigSize, ax       ; Compare the size of our internal
      jle     DMQSSizeOK               ;  array and the DMQS service memory
      jmp     GetDMQSConfigError       ;  size.

DMQSSizeOK:

      cCall   LoadDMQSData             ; Load in the DMQS data for all
                                       ;  XGA's on the current system.

      cCall   GetDMQSPath              ; Read in the DMQS path environment
                                       ;  variable, if available.

      mov     DMQSIndex, 0             ; Initialize index into the DMQS
                                       ;  data array.

      mov     LastDMQSFound, FALSE     ; Initialize loop exit flag.

      mov     XGAFound, FALSE          ; Initialize XGA found flag.

;=============================================================================
; Process loop to check each DMQS entry and choose the best Monitor Display
; Mode available on the XGA Adapter installed in the system.
;=============================================================================
NextDMQSEntry:                         ; Loop to process each DMQS entry.

      ;=======================================================================
      ; Check to see if we are on the last DMQS entry.
      ;=======================================================================
      cCall   CalcDMQSIndex            ; Next offset will indicate if there
      add     si, OFFSET DMQSConfig    ;  is another DMQS record after this.
      mov     ax, [si].NextOffset
      cmp     ax, 0

      jne     CheckForMonitor          ; If we are not on the last entry,
                                       ;  then continue as usual.

      mov     LastDMQSFound, TRUE      ; Else, we are at the last entry, so
                                       ;  set flag to terminate loop next
                                       ;  time around.
CheckForMonitor:

      mov     ax, [si].CompMonID
      cmp     ax, NO_MONITOR_ATTACHED

      jne     CheckForVGAMode          ; If a monitor is present then process
                                       ;  the MCF file associated with it.

      cCall   SetEmptyMCFEntry         ; Indicate that no monitor can be
                                       ;  associated with the XGA adapter.

      jmp     SkipToNextDMQS           ; Go process the next DMQS entry.

CheckForVGAMode:

      cCall   DMQSIsXGAInVGAMode <DMQSIndex>
                                       ; Determine if the selected XGA
                                       ;  adapter is in VGA mode.

      cmp     ax, TRUE                 ; Check if XGA Adapter is in VGA Mode.
      jne     ProcessMCF

      cmp     LastDMQSFound, TRUE      ; Is this the LAST monitor found?
      jne     SkipToNextDMQS           ;  If NOT, then ignore the XGA and
                                       ;  look for one that is in
                                       ;  Enhanced Graphics Mode (Native
                                       ;  Mode).

      cmp     XGAFound, TRUE           ; If we get this far, we know that
      je      SkipToNextDMQS           ;  we are at the last DMQS. If this
                                       ;  is the only XGA available and
                                       ;  it is in VGA mode we must
                                       ;  use it! Otherwise, there are more
                                       ;  XGAs out there, so look for one
                                       ;  that is in Natvive Mode.

ProcessMCF:

      cCall   LoadMCFFile              ; Load the MCF (Monitor Configuration)
                                       ;  file for the next corresponding
                                       ;  XGA adapter.

      cmp     ax, RC_FAILURE           ; Check for an error in loading MCF
      jne     GetDMQSConfigContinue    ;  file and skip to the next DMQS
                                       ;  if the MCF file was not available.

      cCall   SetEmptyMCFEntry         ; Indicate that no monitor can be
                                       ;  associated with the XGA adapter.

      cCall   DisplayMessage <RC_SKIP_TO_NEXT_XGA, 0 , 0>

      cCall   KeyBoardPause

      jmp     SkipToNextDMQS           ; Go process the next DMQS entry.

GetDMQSConfigContinue:

      cCall   ChooseBestMCF            ; Choose the best MCF out of the
                                       ;  available list read in from the
                                       ;  MCF file.

      mov     XGAFound, TRUE           ; Set flag to indicate that an XGA
                                       ;  has been found.

      ;=======================================================================
      ; We are done accessing the MCF array for the associated monitor so
      ; free the MCF array that was dynamically allocated on Load MCF.
      ;=======================================================================
      mov     ax, MCFSeg
      cCall   FreeMem <ax>             ; Free the segment.

      mov     MCFSeg, 0                ; Set the MCF segment to zero to
                                       ;  indicate that the data has been
                                       ;  freed.

SkipToNextDMQS:

      inc     DMQSIndex                ; Increment index to next DMQS entry.

      cmp     LastDMQSFound, TRUE      ; Check if we just processed the last
      je      AllDMQSChecked           ;  DMQS entry.

      jmp     NextDMQSEntry            ; Go process the next DMQS record.

AllDMQSChecked:

      mov     ax, DMQSIndex            ; Save away the number of DMQS records
      mov     DMQSCount, ax            ;  processed in the global variable.

      cCall   ChooseBestDMQS           ; Now review all the DMQS configurations
                                       ;  and choose the best XGA configuration
                                       ;  available.

      mov     si, BestDMQSIndex        ; Get the currently best weight.
      shl     si, 1                    ; Adjust for DW size of array.
      mov     bx, WORD PTR ConfigWeights[si]

      cmp     bx, NO_MONITOR_ATTACHED  ; If no XGAs are available at all, then
      je      GetDMQSConfigError       ;  exit with a failure.

      ;=======================================================================
      ; Initialize the PhyDevInfo structure to pass back to the device driver
      ; for initialization.
      ;=======================================================================
      cCall   BuildPhyDevInfoStruc

      ;=======================================================================
      ; Load the MCF file associated to the Monitor of the BEST choice. This
      ; is done should we need to access the MCF data later on (i.e. The
      ; Device Driver wishes to select a different mode other than the BEST
      ; mode, for example the Low Resolution mode of the selected XGA).
      ;=======================================================================
      mov     ax, BestDMQSIndex
      mov     DMQSIndex, ax
      cCall   LoadMCFFile

      ;=======================================================================
      ; Setup to point to PhyDevInfo before returning. This structure
      ; will be used later within the ENABLE routine to access the PhyDevInfo
      ; structure.
      ;=======================================================================
      mov     ax, ds                   ; Save DS to store in return value.
      mov     bx, OFFSET DMQSPhyDevInfo

      push    ds                       ; Save DS.
      lds     si, DWORD PTR pInfoPtr   ; Load the return value pointer.
      mov     ds:[si], bx              ; Set the PdiInfo Offset.
      mov     ds:[si+2],ax             ; Set the PdiInfo Segment.
      pop     ds                       ; Restore DS.

      mov     ax, 0                    ; Return the return code expected
                                       ;  for success.
      jmp     GetDMQSConfigExit

GetDMQSConfigError:

      mov     ax, -1                   ; Return the return code expected
                                       ;  for failure.
GetDMQSConfigExit:

      pop     ds
cEnd

sEnd CODE
end