;============================================================================
;
; UNPACK.ASM - Copyright (c) Microsoft Corp. 1989
;
; Functions for decompressing an LZ compressed buffer.
;
; created 11-28-89 johnhe
; adapted 10-31-90 mikecole for use in Windows setup code
;
;============================================================================

RING_BUF_LEN         EQU   4096        ; 4096 bytes.
UNPB_BUF_LEN         EQU   (512 * 17)  ; 8704 bytes.
INDEX_LEN            EQU   2

WIN_MAX_STR_LEN      EQU   16
LANG_MAX_STR_LEN     EQU   (16 + INDEX_LEN)
MAX_STR_LEN          EQU   (LANG_MAX_STR_LEN + 2)

LANGUAGE_COMPRESS    EQU   1
WINDOWS_COMPRESS     EQU   2

;============================================================================

DOSSEG

.MODEL SMALL, C

.DATA

;============================================================================
;
; UnpackSeg must be allocated before a call to either ClearRingBuffer for
; Unpack.  It will contain a pointer to a segment allocated for use by the
; unpack functions.  When it is allocated, it must be normalizes to the
; allocated buffer + 16 so that it can be used with a zero offset by
; the unpack functions.
;
;============================================================================

PUBLIC UnpackSeg
UnpackSeg      dd    (?)

;============================================================================
;
; BUFFER_SEG is not a real segment in the program but is used to get the
; offsets into a buffer pointed to by UnpackSeg.  By using this dummy
; segment, we may set ds to WORD PTR UnpackSeg[2] and then access all of the
; area without using segment overrides.
;
;============================================================================

BUFFER_SEG     SEGMENT at 00

ORG 0

RingBuf        db    RING_BUF_LEN DUP (?)    ; Must org at 0.
RingBufEnd     LABEL BYTE

UnpackBuffer   db    UNPB_BUF_LEN DUP (?)
UnpackBufEnd   LABEL BYTE

lToDo          dd    ?     ; total bytes remaining in unpack buffer
lWritten       dd    ?     ; keeps track of total unpacked bytes

iOutFile       dw    ?     ; open file handle passed by caller
CtrlFlags      dw    ?     ; current control byte from upack buffer
RingIndex      dw    ?     ; start offset in RingBuffer
Char           db    ?     ; current char from packed buffer

SplitPoint     db    ?     ; determines where to start
OldSplitPoint  db    ?     ; saves last split point

BUFFER_SEG     ENDS

;============================================================================

.CODE


;============================================================================
;
; void FAR ClearRingBuffer(int iCompressType)
;
; Sets up the ring buffer for a new file by filling the buffer with spaces
; and setting the control flags and buffer index to known starting values.
;
; Arguments:   CompressType - Compression type (0 ==> Language group,
;                                               1 ==> Windows)
;
; Returns:     void
;
; Globals:     CtrlFlags
;              RingIndex
;              SplitPoint
;
;        RingIndex  = MAX_STR_LEN (depending on compression type)
;        CtrlFlags  = 0
;        SplitPoint = 0
;        memset(RingBuffer, ' ', RING_BUF_LEN - MAX_STR_LEN)
;
;============================================================================

ClearRingBuffer PROC FAR USES ds es di, CompressType:BYTE

         mov   ax, WORD PTR UnpackSeg[2]     ; Get the allocated segment.
         mov   ds, ax
         mov   es, ax

         ASSUME DS:BUFFER_SEG, ES:BUFFER_SEG

         xor   ax, ax                  ; ds:ax -> start of ring buffer
         mov   CtrlFlags, ax
         mov   SplitPoint, al
         mov   di, ax                  ; ds:di -> start of ring buffer

         mov   RingIndex, RING_BUF_LEN - LANG_MAX_STR_LEN
         cmp   CompressType, WINDOWS_COMPRESS
         jne   @F
         mov   RingIndex, RING_BUF_LEN - WIN_MAX_STR_LEN
@@:
         mov   ax, 2020h               ; ax == '  '
         mov   cx, (RING_BUF_LEN / 2)  ; Storing words, so use half.
         cld
         rep   stosw                   ; Fill buffer with ' ' chars.

         ret

ClearRingBuffer ENDP


;============================================================================
;
; long FAR Unpack(int doshOut, char FAR *lpchCompressedBuf,
;                 long lCompressedLen)
;
; Uncompresses a portion of a compressed file which was compressed using
; LZ compression algorithm.  Before the function is called the ring buffer
; and unpack buffer must be allocated.  Before each new file is unpacked
; a call must be done to ClearRingBuffer() to initialize the buffers and
; indices.  As the buffer is unpacked it is written to the destination
; file whenever the index in the unpack buffer reaches a point MAX_STR_LEN
; from the end of the buffer.  Each time the buffer is flushed the pointer to
; the packed buffer must be normalized to prevent a possible segment wrap of
; the pointer.
;
; Arguments:   doshOut    - DOS file handle associated with output file
;              lpchInBuf  - pointer to buffer to be unpacked
;              lPackedLen - length of buffer in bytes
;
; Returns:     long - number of bytes written to the file
;
; Globals:     lToDo
;              lWritten
;              iOutFile
;              CtrlFlags
;              RingIndex
;              Char
;              SplitPoint
;              OldSplitPoint
;
; Registers:   es:bx == next byte in packed buffer
;              ds:si == ring buffer
;              ds:di == next byte in unpack buffer
;              bp    == CtrlFlags
;              dx    == General use
;              cx    == General use
;
;============================================================================

Unpack PROC FAR USES DS ES DI SI, doshOut:WORD, lpchCompressedBuf:FAR PTR, lCompressedLen:DWORD

         mov   ax, WORD PTR UnpackSeg[2]     ; Get the allocated unpack segment
         mov   ds, ax

         ASSUME DS:BUFFER_SEG

         les   ax, lCompressedLen      ; es:ax == number of bytes to unpack
         mov   WORD PTR lToDo, ax      ; move number for faster access
         mov   WORD PTR lToDo[2], es   ; lToDo = total bytes to unpack

         mov   al, SplitPoint          ; Save split point in case this is
         mov   OldSplitPoint, al       ; a continuation of a previous unpack.
         mov   si, RingIndex           ; ds:si -> current position in ring buffer

         mov   ax, doshOut             ; Put doshOut into new segment.
         mov   iOutFile, ax

         les   bx, lpchCompressedBuf   ; Get input buffer and normalize.

         mov   di, offset UnpackBuffer ; ds:di -> unpack buffer

         xor   ax, ax                  ; Reset everything else to 0.
         mov   SplitPoint, al
         mov   WORD PTR lWritten, ax
         mov   WORD PTR lWritten[2], ax


         push  bp                      ; Save bp for cleanup later.
         mov   bp, CtrlFlags           ; bp will always hold the control flags.

         cmp   OldSplitPoint, 1        ; See if this is a continuation
         je    SplitPoint1             ; of a previous file, and if so, we
         mov   al, Char                ; may need the last byte from unpack
         cmp   OldSplitPoint, 2        ; buffer to start at the place where
         je    SplitPoint2             ; we left off last time.

MainLoop:      ; Start of loop which will continue until lToDo == 0.

         mov   ax, WORD PTR lToDo      ; See if all bytes are unpacked.
         or    ax, WORD PTR lToDo[2]
         jnz   CheckUnpackBuf          ; Continue if both bytes != 0.
         jmp   UnpackExit              ; Jump to successfull exit point.

CheckUnpackBuf:                        ; See if it's time to flush the buffer.
         and   si, 0fffh               ; Make pointer wrap back to 0 if
                                       ; it's > 4095.
         cmp   di, offset UnpackBufEnd - MAX_STR_LEN
         jl    GetNextChar             ; Buffer isn't full yet.

         call  FlushUnpackBuffer       ; Else flush the buffer.

         or    ax, ax                  ; ax will be -1 if error, else 0.
         jz    GetNextChar
         jmp   ErrorExit

GetNextChar:
         mov   al, es:[bx]             ; Get next byte from input buffer.
         inc   bx                      ; Increment packed buffer pointer.
         sub   WORD PTR lToDo, 1       ; Decrement remaining packed bytes.
         sbb   WORD PTR lToDo[2], 0

AnyFlagsLeft:
         shr   bp, 1                   ; High byte has bit mask of flags.
         test  bp, 0ff00h              ; Any flags left in this byte?
         jnz   TestFlag                ; If yes, go forward and check the flag.

         ; Set bit mask for next 8 characters.

         or    ax, 0ff00h              ; Set all bits in high byte for count.
         mov   bp, ax

         mov   ax, WORD PTR lToDo      ; See if all bytes are unpacked.
         or    ax, WORD PTR lToDo[2]
         jnz   SplitPoint1             ; Continue if both bytes != 0.

         ; If we get here it means we ran out of characters in the unpacked
         ; buffer, but there is still more to do on the next call.  So set up
         ; to continue where we left off, and then flush the buffer and
         ; return.  When we return on the next call, we already have the new
         ; control word, so we can continue where we left off.

         mov   SplitPoint, 1           ; Set starting point for next call
         jmp   short UnpackExit

SplitPoint1:                           ; At this point we just used the byte
         mov   al, es:[bx]             ; as ctrlbyte, so we need another byte.
         inc   bx                      ; Increment packed buffer pointer.
         sub   WORD PTR lToDo, 1       ; Decrement remaining packed count.
         sbb   WORD PTR lToDo[2], 0

TestFlag:
         test  bp, 1                   ; If flag == 1, byte is not encoded so
         jz    UnpackIt                ; just copy it

         mov   [di], al                ; Store byte in unpack buffer.
         mov   [si], al                ; Also store it in the ring buffer.
         inc   di                      ; Point to next byte in unpack
         inc   si                      ; buffer and in ring buffer.
         jmp   MainLoop

         ; Flag bit was 0 so get a string from ring buffer.

UnpackIt:
         mov   dx, WORD PTR lToDo      ; See if all bytes are unpacked.
         or    dx, WORD PTR lToDo[2]
         jnz   SplitPoint2             ; Continue if both bytes != 0.

         ; If we get here, we ran out of bytes in the unpack buffer, but
         ; there is still more to do on the next call.  So set up to continue
         ; where we left off, and then flush the buffer and return.  When we
         ; return on the next call we already have the first byte of the
         ; control word which determines the ring buffer offset and string
         ; count.

         mov   Char, al                ; Save byte for next call.
         mov   SplitPoint, 2           ; Save starting point for next call.
         jmp   short UnpackExit

SplitPoint2:   ; offset in ringbuf = ((next char & 0xf0) << 4) + al
               ; length to copy    = (nextchar & 0x0f) + 2

                                       ; al holds last byte from packed buffer.
         mov   ah, es:[BX]             ; Get the ctrl byte from packed buf
         inc   bx                      ; Increment packed buffer ptr
         sub   WORD PTR lToDo, 1       ; Decrement remaining packed bytes
         sbb   WORD PTR lToDo[2], 0

         xor   cx, cx                  ; Determine the str length in cx
         mov   cl, ah                  ; cx = ctrl byte from the packed buf
         and   cl, 0fh                 ; Mask off the high nibble of low byte
         add   cl, 3
;        inc   cl                      ; Add 2
;        inc   cl                      ; cx == count of bytes to copy


         shr   ah, 1                   ; Put high nibble into low nibble of
         shr   ah, 1                   ; ah.  Now ax will be a 12-bit value
         shr   ah, 1                   ; that holds the offset into the ring
         shr   ah, 1                   ; buffer.

CopyString:
         ; The string length may force a wrap of the ring buffer, so we have
         ; to anticipate this by having 2 methods of copying.  If the ring
         ; buffer wraps we do a slow copy that normalizes si after each movs
         ; instruction.

         ; Don't need a cx check because the value will always be >= 3
         ; because of the above 'add cx, 3'.

         push  es                      ; Save the unpack segment.

         mov   dx, si                  ; ds:dx --> destination location in ring buffer

         mov   si, ax                  ; ds:si --> source location in ring buffer
         mov   ax, ds
         mov   es, ax                  ; es:di --> destination location in unpack buffer

         cld

DoCopy:
         lodsb                         ; Get source byte from ring buffer.
         stosb                         ; Copy byte to unpack buffer.
         xchg  di, dx                  ; ds:di --> destination location in ring buffer
         stosb                         ; Copy byte to new location in ring buffer.
         xchg  di, dx                  ; ds:di --> next location in unpack buffer
         and   dx, 0fffh               ; Prevent wraps in the ring buffer.
         and   si, 0fffh               ; Need to do both source pointers.
         loop  DoCopy

         mov   si, dx                  ; ds:si --> next ring buffer offset
         pop   es                      ; es:bx --> unpack segment
         jmp   MainLoop

         ; Function exit points: If the unpack buffer has anything copied
         ; to it that needs to be written, it will be flushed as long as
         ; there were no errors.

UnpackExit:
         cmp   di, offset UnpackBuffer ; See if anything is left in the
         je    SetReturnCount          ; unpack buffer.

         call  FlushUnpackBuffer       ; Need to flush one last time.
         or    ax, ax                  ; Check for error.
         jnz   ErrorExit

SetReturnCount:
         les   ax, lWritten
         mov   dx, es                  ; dx:ax == number of unpacked bytes
         jmp   short UnpackExit2       ;          written to output file

ErrorExit:
         mov   ax, -1                  ; Signal error.
         cwd                           ; dx:ax == -1

UnpackExit2:
         mov   RingIndex, si           ; Save current ring buffer index.
         mov   CtrlFlags, bp
         pop   bp
         ret

Unpack   ENDP


;============================================================================
;
; int NEAR FlushUnpackBuffer(void)
;
; Flushes the unpack buffer to the output file, and then resets the output
; buffer indices to begin filling the buffer again.  After writing to the
; file a call is done to update the gage on the screen and then the unpack
; pointer is normalized.
;
; Arguments:   none
;
; Returns:     int - OK if disk write successful, else ERROR.
;
; Globals:     lWritten
;
;============================================================================

FlushUnpackBuffer PROC NEAR USES DS ES DI SI

         push  si
         mov   si, bx                  ; Save unpacked offset for normalizing.

         mov   dx, offset UnpackBuffer ; ds:dx --> start of unpacked buffer
         sub   di, dx                  ; di == count of bytes to write
         mov   cx, di                  ; cx == count of byte to write

         mov   ah, 40h                 ; DOS write handle function
         mov   bx, iOutFile            ; bx = open file handle

         int   21h
         jc    FlushError              ; Check for error.
         cmp   ax, di                  ; See if all bytes were written.
         jne   FlushError

         add   WORD PTR lWritten, cx   ; Update total bytes written to disk.
         adc   WORD PTR lWritten[2], 0

         mov   bx, si                  ; es:bx --> packed buffer

FlushExit:
         mov   di, offset UnpackBuffer ; Reset ds:di to start of unpack buffer.
         pop   si
         xor   ax, ax                  ; Return OK.
         ret

FlushError:
         pop   si
         mov   ax, -1                  ; Return ERROR.
         ret

FlushUnpackBuffer ENDP


;============================================================================
;
; LPSTR FAR NormalizePtr(LPSTR lpstrPtr)
;
; Function 'normalizes' a far pointer.  'Normalize' means converts a pointer
; of the form xxxx:xxxx to the form xxxx:0.
;
; Arguments:   lpstrPtr - far pointer to be normalized
;
; Returns:     LPSTR - normalized version of lpstrPtr
;
; Globals:     none
;
;============================================================================

NormalizePtr PROC FAR USES BX CX, lpstrPtr:FAR PTR

        mov  bx, WORD PTR lpstrPtr[2]  ; Put segment in bx
        mov  dx, bx                    ; and in dx.
        mov  ax, WORD PTR lpstrPtr     ; Put offset in ax.
        or   ax, ax                    ; If offset == 0
        jz   already_done              ; the pointer is already normalized.

        ; Normalize pointer.

        add  ax, 16d                   ; Add 16 to assure page boundary.
        shr  ax, 1                     ; Now divide offset by 16.
        shr  ax, 1
        shr  ax, 1
        shr  ax, 1
        add  ax, bx                    ; ax now contains normalized pointer.
        mov  cx, ax                    ; Save temporarily in cx.

        ; In real mode, bx = segment to CDS table.  If, however, we are in
        ; protected mode, we better trade this seg in for a selector.  First
        ; let's see if DPMI services are available.

        mov  ax, 1686h
        int  2fh
        or   ax, ax
        mov  ax, cx
        jnz  success

        ; Now we know we can make int 31h calls.

        mov  bx, ax                    ; Segment goes in bx for call.
        mov  ax, 2h
        int  31h                       ; DPMI segment to selector.
        jnc  success                   ; Selector returned in ax.
        mov  ax, cx                    ; Otherwise, use segment.

success:
        mov  dx, ax                    ; Return long in dx:ax.
        xor  ax, ax                    ; dx == segment, ax == offset

already_done:
        ret

NormalizePtr ENDP


END

