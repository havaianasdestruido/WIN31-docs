        page    58,132
;******************************************************************************
        title   8042ASM - (C) Copyright COMPAQ Computer Corp. 1988
;******************************************************************************
;
;   Title:      8042ASM
;
;   Module:     8042ASM
;
;   Version:    1.0
;
;******************************************************************************
;
;   Change log:
;
; C Date      Revision  Description
; - --------  --------  -------------------------------------------------------
;   03/03/88  Original
;   04/15/88            changed far pascal routine to near routine
;
;******************************************************************************
.lfcond                                 ; list false conditionals

        .286p

        page

;******************************************************************************
;               L O C A L   C O N S T A N T S
;******************************************************************************

        INCLUDE         8042.EQU
        INCLUDE         KP.EQU


IF1
        %OUT    Pass One
ELSE
        %OUT    Pass Two
ENDIF

;*********************************************************************

_TEXT   SEGMENT  BYTE PUBLIC 'CODE'     ; An IOPL segment
_TEXT   ENDS
_DATA   SEGMENT  WORD PUBLIC 'DATA'
_DATA   ENDS
CONST   SEGMENT  WORD PUBLIC 'CONST'
CONST   ENDS
_BSS    SEGMENT  WORD PUBLIC 'BSS'
_BSS    ENDS
DGROUP  GROUP   CONST, _BSS, _DATA

;*********************************************************************
;********************** I O P L   S E G M E N T **********************
;*********************************************************************

_TEXT       SEGMENT                     ; IOPL Segment

        ASSUME  CS:_TEXT, DS:DGROUP, SS:DGROUP, ES:DGROUP

;*********************************************************************
;   wait_for_obuf_full - Wait for the 8042's output buffer to become
;                       'full'.
;
;               Not callable by 'C'.  Internal function used by IOPL
;               subroutines.
;
;   ENTRY:
;   EXIT:       AX = 0 obuf never became full
;               AX <> 0 obuf is full
;   USED:       AX, CX
;   STACK:
;---------------------------------------------------------------------
wait_for_obuf_full      PROC    NEAR
        push    cx
        mov     cx, BIG_WAIT            ; store a 'wait' value
loop_ofull_01:
        in      al, STATUS_REG_8042     ; get the 8042 status
        test    al, OBUF_FULL_8042      ; Q: Output buffer full
        loopz   loop_ofull_01           ; keep looping until obuf is full
        xchg    ax, cx                  ; use count as return code
        pop     cx
        ret                             ; *** Return ***
wait_for_obuf_full      ENDP

;*********************************************************************
;   wait_for_iobuf_empty - Wait for the 8042's input and output
;                          buffer to become 'empty'.
;
;               Not callable by 'C'.  Internal function used by IOPL
;               subroutines.
;
;   ENTRY:
;   EXIT:       AX = 0 ibuf & obuf never became empty
;               AX <> 0 ibuf & obuf are empty
;   USED:       AX, CX
;   STACK:
;---------------------------------------------------------------------
wait_for_iobuf_empty    PROC    NEAR
        push    cx
        mov     cx, BIG_WAIT            ; store a 'wait' value
loop_iompte_01:
        in      al, STATUS_REG_8042     ; get the 8042 status
                                        ; Q: Input & Output buffer full
        test    al, (IBUF_FULL_8042 OR OBUF_FULL_8042)
        loopnz  loop_iompte_01          ;  Y: keep looping until ibuf&obuf empty
        xchg    ax, cx                  ; use count as return code
        pop     cx
        ret                             ; *** Return ***
wait_for_iobuf_empty    ENDP

;*********************************************************************
;   send_8042_cmd - send a command to the 8042.  Waits for the
;                        input & output buffers to be empty.
;
;               Not callable by 'C'.  Internal function used by IOPL
;               subroutines.
;
;   ENTRY:      AL - contains the command
;   EXIT:       AX = 0 command unsuccessfully sent
;               AX <> 0 command successfully sent
;   USED:
;   STACK:
;---------------------------------------------------------------------
send_8042_cmd   PROC    NEAR
        push    bx
        push    ax                      ; save the command
        call    wait_for_iobuf_empty    ; wait for in & out buffers to empty
        pop     bx                      ; restore the command
        and     ax, ax                  ; Q: wait fail
        jz      s_8_c_ret               ;  Y: don't output
        xchg    ax, bx                  ; move command into AX
        out     COMMAND_REG_8042, al
        mov     al, 1                   ; data sent successfully
s_8_c_ret:
        pop     bx
        ret                             ; *** Return ***
send_8042_cmd   ENDP

;*********************************************************************
;   send_8042_data - send data to the 8042.  Waits for the
;                        input & output buffers to be empty.
;
;               Not callable by 'C'.  Internal function used by IOPL
;               subroutines.
;
;   ENTRY:      AL - contains the data
;   EXIT:       AX = 0 data unsuccessfully sent
;               AX <> 0 data successfully sent
;   USED:
;   STACK:
;---------------------------------------------------------------------
send_8042_data  PROC    NEAR
        push    bx
        push    ax                      ; save the data
        call    wait_for_iobuf_empty    ; wait for in & out buffers to empty
        pop     bx                      ; restore the data
        and     ax, ax                  ; Q: wait fail
        je      s_8_d_ret               ;  Y: don't send data
        xchg    ax, bx                  ; move the data into AX
        out     DATA_REG_8042, al
        mov     al, 1                   ; data sent successfully
s_8_d_ret:
        pop     bx
        ret                             ; *** Return ***
send_8042_data  ENDP

;*********************************************************************
;   get_8042_data - get data from the 8042.  Waits for the
;                   output buffer to be full.
;
;               Not callable by 'C'.  Internal function used by IOPL
;               subroutines.
;
;   ENTRY:
;   EXIT:       AX >= 0 contains the data, AX < 0 failure.
;   USED:
;   STACK:
;---------------------------------------------------------------------
get_8042_data   PROC    NEAR
        call    wait_for_obuf_full      ; wait for data to read
        and     ax, ax                  ; did the wait "time out"
        jz      g_8_d_f                 ; jump if so
        in      al, DATA_REG_8042       ; get the data
        xor     ah, ah                  ; remove hi-byte
        ret                             ; *** Return ***
g_8_d_f:
        mov     ax, GET_D_TO            ; error return code
        ret                             ; *** Return ***
get_8042_data   ENDP

;*********************************************************************
;   test_8042_type - Determine the type of 8042 in this machine.
;
;   Function Prototype:
;       extern int test_8042_type( void );
;
;   ENTRY: None.
;   EXIT: Returns AX=0 (8042 of PS2)
;                 AX<>0 (see 8042.equ and 8042.h)
;   USED:
;   STACK:
;---------------------------------------------------------------------
        PUBLIC  _test_8042_type
_test_8042_type PROC    NEAR
        mov     al, WRITE_KBD_OBUF      ; determine whether this is PS2
        call    send_8042_cmd           ; hardware by sending a new
                                        ; 8042 command
        and     ax, ax                  ; Q: send successful
        jnz     t_8_t_1                 ;  Y: continue
        mov     ax, ALR_LKD_EXIT        ; return already locked error code
        ret                             ; *** Return ***
t_8_t_1:                                ; send a bad character
        mov     al, BAD_CHAR            ; this character should be echoed
        call    send_8042_data          ; when read
        and     ax, ax                  ; Q: send successful
        jnz     t_8_t_2                 ;  Y: continue
        mov     ax, ALR_LKD_EXIT        ; return already locked error code
        ret                             ; *** Return ***
t_8_t_2:
        call    get_8042_data           ; was the bad character echoed
        cmp     ax, BAD_CHAR            ; Q: echo
        je      t_8_t_3                 ;  Y: continue
        mov     ax, INV_ENV_EXIT        ; return bad h/w error code
        ret                             ; *** Return ***
t_8_t_3:
        xor     ax, ax                  ; ZERO -> success
        ret                             ; *** Return ***
_test_8042_type ENDP

;*********************************************************************
;   ex_send_8042_command_get_data - send a command and get the data
;
;   Function Prototype:
;       extern int ex_send_8042_command_get_data( int );
;
;
;   ENTRY:
;   EXIT: AX >= 0 success, AX < 0 fail.
;   USED:
;   STACK:
;---------------------------------------------------------------------
        PUBLIC  _ex_send_8042_command_get_data
_ex_send_8042_command_get_data PROC    NEAR
        push    bp
        mov     bp, sp
        mov     ax, WORD PTR [bp+4]     ; get argument from stack to AX
        cli
        call    send_8042_cmd           ;;; send the requested command
        and     ax, ax                  ;;; Q: did send 'time out'
        jnz     ex_s_8_c_g_d_01         ;;;  N: continue
        sti
        mov     ax, SEND_C_TO           ; error return value (time out)
        jmp     short ex_s_8_c_g_d_ret
ex_s_8_c_g_d_01:
        call    get_8042_data           ;;; wait for the response
        sti
ex_s_8_c_g_d_ret:
        pop     bp
        ret                             ; *** Return and remove 2 bytes ***
_ex_send_8042_command_get_data ENDP

;*********************************************************************
;   send_8042_command_get_data - send a command and get the data
;
;   Function Prototype:
;       extern int send_8042_command_get_data( int );
;
;
;   ENTRY:
;   EXIT: AX >= 0 success, AX < 0 fail.
;   USED:
;   STACK:
;---------------------------------------------------------------------
        PUBLIC  _send_8042_command_get_data
_send_8042_command_get_data PROC    NEAR
        push    bp
        mov     bp, sp
        mov     ax, WORD PTR [bp+4]     ; get argument from stack to AX
        call    send_8042_cmd           ; send the requested command
        and     ax, ax                  ; Q: did send 'time out'
        jnz     _s_8_c_g_d_01           ;  N: continue
        mov     ax, SEND_C_TO           ; error return value (time out)
        jmp     short _s_8_c_g_d_ret
_s_8_c_g_d_01:
        call    get_8042_data           ; wait for the response
_s_8_c_g_d_ret:
        pop     bp
        ret                             ; *** Return and remove 2 bytes ***
_send_8042_command_get_data ENDP

;*********************************************************************
;   send_8042_command_data - send a command folowed by a data byte
;
;   Function Prototype:
;       extern int send_8042_command_data( int cmd, int data);
;
;
;   ENTRY:      Command and data are on the stack
;   EXIT:       0 - Success
;               SEND_C_TO, SEND_D_TO - failure
;   USED:
;   STACK:
;---------------------------------------------------------------------
        PUBLIC  _send_8042_command_data
_send_8042_command_data PROC    NEAR
        push    bp
        mov     bp, sp
        mov     ax, WORD PTR [bp+4]     ; get command from stack to AX
        call    send_8042_cmd           ; send the command in AX
        and     ax, ax                  ; Q: did send 'time out'
        jnz     _s_8_c_d_01             ;  N: continue
        mov     ax, SEND_C_TO           ; error return value (time out)
        jmp     short _s_8_c_d_ret
_s_8_c_d_01:
        mov     ax, [bp+6]              ; get data from stack to AX
        call    send_8042_data          ; send the data
        and     ax, ax                  ; Q: send successful
        jnz     _s_8_c_d_03             ;  Y: signify success
        mov     ax, SEND_D_TO           ; return send data timed out
        jmp     short _s_8_c_d_ret
_s_8_c_d_03:
        xor     ax, ax                  ; return success
_s_8_c_d_ret:
        pop     bp
        ret                             ; *** Return and remove 4 bytes ***
_send_8042_command_data ENDP

_TEXT       ENDS

            END
