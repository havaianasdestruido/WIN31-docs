;******************************************************************************
;
; NAME: FILE.ASM
;
; DESCRIPTION: General DOS file I/O functions in MASM for the world to enjoy.
;
; CHANGE HISTORY:
;
;    10/17/91 <KJE> - Creation
;
;******************************************************************************
Name  FILE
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
; FUNCTION: CloseFile
;
; PREREQUISITES:
;
;  FileHandle - File Handle.
;
; RETURN:
;
;  AX - If error, DOS error code (Use DOS function 59h for obtaining details)
;       6 = Invalid file handle.
;
;******************************************************************************
cProc CloseFile,<FAR, PUBLIC>
  ParmW FileHandle
cBegin

      mov   bx, FileHandle
      mov   ah, 3Eh                    ; DOS Function 3Eh
      int   21h                        ; Close file

cEnd

;******************************************************************************
;
; FUNCTION: CreateFile
;
; PREREQUISITES:
;
;  FileAttribute - File attribute.
;
;     0 = Read Only
;     1 = Hidden
;     2 = System
;     3 = VolumeLabel
;     4 = Reserved (should be set to zero)
;     5 = Archive
;     6 thru 15 = Reserved (shoulde be set to zero)
;
;  FileNameSeg - Data segment of filename string.
;
;  FileNameOffset - Data offset of filename string.
;
; RETURN:
;
;  AX - If success (File Handle),
;       Else (DOS Error code with CARRY flag set)
;
;******************************************************************************
cProc CreateFile,<FAR, PUBLIC>
  ParmW  FileAttribute
  ParmW  FileNameSeg
  ParmW  FileNameOffset
cBegin

      push    ds

      mov     cx, FileAttribute
      mov     ds, FileNameSeg
      mov     dx, FileNameOffset

      mov     ah, 3Ch                  ; AH = function number.
      int     21h                      ; Create file.

      pop     ds

cEnd

;******************************************************************************
;
; FUNCTION: OpenFile
;
; PREREQUISITES:
;
;  AccessMode - Access code:
;
;     0 = Read
;     1 = Write
;     2 = Read/write
;     3 = Reserved (should be set to zero)
;     4 thru 6 =
;
;       000 = Compatability Mode
;       001 = Deny All
;       010 = Deny Write
;       011 = Deny Read
;       100 = Deny None
;
;     7 = 0 (Child process does NOT inherit handle)
;         1 (Child process does inherit handle)
;
;  FileNameSeg - Data segment of filename string.
;  FileNameOffset - Data offset of filename string.
;
; RETURN:
;
;  AX - If success (File Handle),
;       Else (DOS Error code with CARRY flag set)
;
;******************************************************************************
cProc OpenFile,<FAR, PUBLIC>
  ParmW  AccessMode
  ParmW  FileNameSeg
  ParmW  FileNameOffset
cBegin

      push  ds

      mov   ax, AccessMode
      mov   ds, FileNameSeg
      mov   dx, FileNameOffset
      mov   ah, 3Dh                    ; AH = function number.
      int   21h                        ; Open file.

      pop   ds

cEnd

;******************************************************************************
;
; FUNCTION: ReadFile
;
; PREREQUISITES:
;
;  FileHandle - File handle.
;  BytesToRead - Number of bytes to read.
;  BufferSeg - Segment of data buffer.
;  BufferOffset - Offset of data buffer.
;
; RETURN:
;
;  AX - Short integer number of bytes read.
;       RC_FILE_READ_FAILURE - If complete failure.
;       RC_FILE_PARTIAL_READ - If partial write done.
;
;******************************************************************************
cProc ReadFile,<FAR, PUBLIC>
  ParmW FileHandle
  ParmW BytesToRead
  ParmW BufferSeg
  ParmW BufferOffset
cBegin

      push  ds

      mov   bx, FileHandle
      mov   cx, BytesToRead
      mov   ds, BufferSeg
      mov   dx, BufferOffset

      mov   ah, 3Fh                   ; Request DOS read.
      int   21h                       ; Read File.
      jnc   DidReadSomeData
      mov   ax, RC_FILE_READ_FAILURE  ; Set error code.
      jmp   ReadFileExit

DidReadSomeData:

      cmp   ax, cx                    ; AX = CX implies all bytes successfully
      je    ReadFileExit              ;  read.
      mov   ax, RC_FILE_PARTIAL_READ  ; Else, only partial data read (error).

      pop   ds

ReadFileExit:

cEnd

;******************************************************************************
;
; FUNCTION: WriteFile
;
; PREREQUISITES:
;
;  FileHandle - File Handle.
;  BytesToWrite - Number of bytes to write.
;  BufferSeg - Segment of data buffer.
;  BufferOffset - Offset of data buffer.
;
; RETURN:
;
;  AX - Short integer number of bytes written.
;       RC_FILE_WRITE_FAILURE - If complete failure.
;       RC_FILE_PARTIAL_WRITE - If partial write done.
;
;******************************************************************************
cProc WriteFile,<FAR, PUBLIC>
  ParmW FileHandle
  ParmW BytesToWrite
  ParmW BufferSeg
  ParmW BufferOffset
cBegin

      push  ds

      mov   bx, FileHandle
      mov   cx, BytesToWrite
      mov   ds, BufferSeg
      mov   dx, BufferOffset

      mov   ah, 40h                   ; Request DOS write.
      int   21h                       ; Write File or Device.

      mov   bx, ax                    ; Get number of bytes written.
      mov   ax, RC_SUCCESS            ; Set error code to no error.

      jnc   DidWriteSomeData          ; If no carry then we did write data
      mov   ax, RC_FILE_WRITE_FAILURE ;  Else, no data written (error).
      jmp   WriteExit

DidWriteSomeData:

      cmp   bx, cx                    ; BX = CX implies all bytes successfully
      je    WriteExit                 ;  written.
      mov   ax, RC_FILE_PARTIAL_WRITE ; Else, only partial data written (error).

WriteExit:

      pop   ds

cEnd

sEnd CODE
end
