;******************************************************************************
;
; NAME: MEMORY.ASM
;
; DESCRIPTION: General DOS dynamic memory handling routines for the world to
;              enjoy
;
; CHANGE HISTORY:
;
;    10/21/91 <KJE> - Creation
;
;******************************************************************************
Name  MEMORY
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
include   dmqsequ.inc
include   errcode.inc

;******************************************************************************
; Code Segment Section
;******************************************************************************
createSeg  _INIT, INITSEG, WORD PUBLIC, CODE
sBegin  INITSEG

assumes CS, INITSEG

;******************************************************************************
;
; FUNCTION: MemAlloc
;
; PREREQUISITES:
;
;  MemorySegment - The segment of the memory that was allocated via the
;                  MemAlloc routine; this free function will ONLY work on
;                  segments that were allocated via the DOS 21h/48h (Allocate
;                  Memory) service call.
;
; RETURN:
;
;  AX - Error code if CF has been set.
;  CF - If set, then error occurred in memory free request.
;
;******************************************************************************
cProc FreeMem,<FAR, PUBLIC>
  ParmW MemorySegment
cBegin

      push    es

      mov     ax, MemorySegment        ; Set the segment to free.
      mov     es, ax

      mov     ah, 49h                  ; Request DOS Function 49h (Free Memory).

      clc                              ; Clear carry flag before making DOS
                                       ;  service call.

      int     21h                      ; Allocate Memory Block.

      pop     es

cEnd

;******************************************************************************
;
; FUNCTION: MemAlloc
;
; PREREQUISITES:
;
;  BytesToAllocate - Number of bytes to allocate (Minimum of a 64K segment).
;
; RETURN:
;
;  AX - Segment address of allocated memory.
;  CF - If set, then error occurred in memory allocation request.
;
; NOTE: The offset into the allocated memory block will ALWAYS start from
;       ZERO (i.e. Address of first byte will be AX:0000).
;
;******************************************************************************
cProc MemAlloc,<FAR, PUBLIC>
  ParmW BytesToAllocate
cBegin

      mov     bx, BytesToAllocate

      add     bx, 0Fh                  ; Round UP the number of bytes to the
                                       ;  nearest paragraph by adding paragraph
                                       ;  size minus 1.

      shr     bx, 04h                  ; Convert number of bytes into
                                       ;  paragraphs.

      mov     ah, 48h                  ; Request DOS Function 48h (Allocate
                                       ;  Memory).

      clc                              ; Clear carry flag before making DOS
                                       ;  service call.

      int     21h                      ; Allocate Memory Block.

cEnd

;******************************************************************************
;
; FUNCTION: MemCpy - Copy the specified number of bytes from source to
;           destination.
;
; PREREQUISITES:
;
;  SrcSeg - Segment of the source memory area to copy.
;
;  SrcOffset - Offset of the source memory area to copy.
;
;  DestSeg - Segment of the destination area to copy to.
;
;  DestOffset - Offset of the memory area to copy to.
;
;  NumBytes - the number of bytes to copy.
;
; RETURN:
;
;  AX - RC_SUCCESS if success,
;       RC_FAILURE if failure.
;
;******************************************************************************
cProc MemCopy,<FAR, PUBLIC>
   ParmW SrcSeg
   ParmW SrcOffset
   ParmW DestSeg
   ParmW DestOffset
   ParmW NumBytes
cBegin

      pushf                            ; Save the flags.
      push    es                       ; Save the environment.
      push    di
      push    ds
      push    si
      cld                              ; Index in the forward direction.

      cmp     SrcSeg, 0h               ; Check for a bad segment
      je      MemCopyError             ;  and exit if zero.

      cmp     DestSeg, 0h              ; Check for a bad segment
      je      MemCopyError             ;  and exit if zero.

      mov     cx, NumBytes             ; Set loop count.

      mov     ds, SrcSeg               ; Prepare the registers for string copy.
      mov     si, SrcOffset

      mov     es, DestSeg
      mov     di, DestOffset

rep   movsb

      mov     ax, RC_SUCCESS
      jmp     MemCopyExit

MemCopyError:

      mov     ax, RC_FAILURE

MemCopyExit:

      pop     si                       ; Restore the environment.
      pop     ds
      pop     di
      pop     es
      popf                             ; Restore the flags.

cEnd

sEnd  CODE
end
