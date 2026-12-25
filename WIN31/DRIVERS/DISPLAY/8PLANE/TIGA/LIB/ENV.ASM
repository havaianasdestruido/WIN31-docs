use_extrn	equ	1
;--------------------------------------------------------------------------;
;                                   TIGA                                   ;
;                Copyright (c) 1988,89,90 Texas Instruments Inc.              ;
;--------------------------------------------------------------------------;
; TIGA - Applications Interface                                            ;
;                                                                          ;
; Windows 3.0 version for Bi-Modal TiGA 		                   ;
;                                                                          ;
; This module contains code to support DOS environment checking.           ;
;--------------------------------------------------------------------------;
; 10/20/89  Converted from TiGA 1.1 to Rational Compatible   Michael Denio ;
; 03/05/90  Converted from RAI to WinAI 3.0 Compatible       Binar Graphics;
;--------------------------------------------------------------------------;

        include defs.inc

; Tell Windows we prefer 'C' calling convention 

?PLM = 0

	include	cmacros.inc

if	use_extrn
	extrn	GetDOSEnvironment:far
else
	externFP GetDOSEnvironment
endif	;use_extrn


sBegin	Data

tigaenv1        db      'TIGA'
LEN_T1_STR	equ	$ - tigaenv1
tigaenv2        db      'TIGA '
LEN_T2_STR	equ	$ - tigaenv2
options         db      'm','l','i'
NUM_OPTIONS	equ	($ - options) 
                EVEN                            
tempstr         db      80 DUP (?)

sEnd	Data


sBegin	Code

        assumes	cs,Code
	assumes	ds,Data


;-------------------------------------------------------------------------;
;                                                                         ;
;    syntax         char far *get_env(str_len,str)                        ;        ;
;                      short str_len;  char far *str;                     ;               ;
;                                                                         ;
;    description    This function searches the environment section        ;
;                   for an environment variable string of length str_len  ;	  ;
;		    that matches the str parameter.If it finds it it 	  ;
;		    returns a pointer to the start of the value string of ;
;		    that variable, if not it returns 0.		          ;             ;
;                                                                         ;
;-------------------------------------------------------------------------;

cProc	_get_env,<NEAR>,<ds,es,si,di>
	parmW	str_len
	parmD	search_str
cBegin
        cld

;-------------------------------------------------------------------------;
;  Get pointer to DOS Environment from Windows 3.0                        ;
;-------------------------------------------------------------------------;

	cCall	GetDOSEnvironment,<>,<0>
        mov     ds,dx           ; get enivironment segment address
        mov     si,ax           ; 

;-------------------------------------------------------------------------;
;  Get pointer to string in es:di from parameter on the stack             ;
;-------------------------------------------------------------------------;

        les     di,search_str      

;-------------------------------------------------------------------------;
;  Get length of string to match                                          ;
;-------------------------------------------------------------------------;

        mov     cx,str_len      ; cx now contains the string length
        mov     bx,cx           ; save in bx

;-------------------------------------------------------------------------;
;  Search the environment structure stopping at end                       ;
;-------------------------------------------------------------------------;

main_loop:
        cmp     BYTE PTR ds:[si],0
        jne     continue
        jmp     short no_match  ; end of environment string found                    

;-------------------------------------------------------------------------;
;  Restore di with the offset of the pointer to the string to match       ;
;-------------------------------------------------------------------------;

continue:
        mov     di,WORD PTR (search_str)      

;-------------------------------------------------------------------------;
;  Compare the target string with the next environment variable           ;
;-------------------------------------------------------------------------;

check_string:
        mov     cx,bx           ; bx contains the length of the string
        repe    cmpsb
        jne     check_done
        cmp     BYTE PTR ds:[si],'='    ; if a match, check next character is '='
        jne     check_done              ; if not it isn't a match

;-------------------------------------------------------------------------;
;  A match has been found return a far pointer to the value string of     ;
;  the environment variable.                                              ;
;-------------------------------------------------------------------------;

match:
        inc     si
        mov     ax,si
        mov     dx,ds                   ; return far pointer to string
        jmp     short done

;-------------------------------------------------------------------------;
;  Skip to end of current environment variable and repeat                 ;
;-------------------------------------------------------------------------;

skip_to_null:
        inc     si      
check_done:
        cmp     BYTE PTR ds:[si],0
        jne     skip_to_null
        inc     si
        jmp     short main_loop

;-------------------------------------------------------------------------;
;  If the end has been found then no match, return 0                      ;
;-------------------------------------------------------------------------;

no_match:
        xor     ax,ax
        xor     dx,dx
done:

cEnd

;-------------------------------------------------------------------------;
;                                                                         ;
;    syntax         char far *get_envop(op)                               ;
;                       int op;                                           ;
;                                                                         ;
;    description    Return a pointer to a string associated with the      ;
;                   specified environment option. The following option    ;
;                   numbers are defined:                                  ;
;                                                                         ;
;                        Option 0 = TIGA Main directory (-m option)       ;
;                               1 = TIGA Lib directory  (-l option)       ;
;                               2 = TIGA Interrupt number (-i option)     ;
;                                                                         ;
; History: 11/05/88 - J.G.Littleton                                       ;
;          12/08/88 - Graham Short  - Converted to assembler              ;
;          05/05/89 - W.S.Egr       - Added upper case option check       ;
;          03/05/90 - Binar Graphics  Converted to Windows 3.0 compatible ;                                                               ;
;-------------------------------------------------------------------------;

cProc	_get_envop,<NEAR,PUBLIC>,<ds,es,di>
	parmW	opcode
cBegin
        cld
                
;-------------------------------------------------------------------------;
;  Try to get pointer to environment variable                             ;
;-------------------------------------------------------------------------;
	mov	dx,LEN_T1_STR
        mov     ax, DataOFFSET tigaenv1
	farPtr	str1,ds,ax
        cCall   _get_env,<dx,str1>        
	mov	cx,ax
        or      cx,dx		; address of value string in dx:ax ?
        jnz     env_found

;-------------------------------------------------------------------------;
;  Try to get pointer to environment variable with space                  ;
;-------------------------------------------------------------------------;

	mov	dx,LEN_T2_STR
        mov     ax, DataOFFSET tigaenv2
	farPtr	str2,ds,ax
        cCall   _get_env,<dx,str2>        
	mov	cx,ax
        or      cx,dx
        jne     env_found

;-------------------------------------------------------------------------;
;  No environment variable found, error exit                              ;
;-------------------------------------------------------------------------;

        jmp     short error_exit

;-------------------------------------------------------------------------;
;  Find string length                                                     ;
;-------------------------------------------------------------------------;

env_found:
        mov     di,ax
        mov     bx,ax           ; also save start of string in bx 
        mov     es,dx           ; point es:di to string
        xor     ax,ax           ; search for a NULL (0)
        mov     cx,0FFFFh
        repne   scasb
        not     cx
        dec     cx              ; cx now contains the string length

;-------------------------------------------------------------------------;
;  Main scanning loop                                                     ;
;-------------------------------------------------------------------------;

        mov     di,bx                      ; restore di to the start of string
        mov     bx,opcode      
	cmp	bx,NUM_OPTIONS
	jae	error_exit
        mov     dl,options[bx]             ; get the option character in dx
        mov     dh,dl                      ; copy upper case option
        sub     dh,'m'-'M'                 ;  into dh        
scan_loop:
        mov     al,'-'                     ; search for a '-'
        repne   scasb
        jcxz    error_exit                 ; end of string ? if so, option not found

;-------------------------------------------------------------------------;
;  Check if the current option is the one desired                         ;
;-------------------------------------------------------------------------;

        cmp     es:[di],dl
        je      extract                 ; if a match, then extract it
        cmp     es:[di],dh		; check upper case option match
        jne     scan_loop

;-------------------------------------------------------------------------;
;  If so extract the sub-string from the environment variable             ;
;-------------------------------------------------------------------------;

extract:
        inc     di              ; skip option number
        xor     bx,bx           ; index into tempstr
extract_loop:
        mov     al,es:[di]
        or      al,al
        jz      end_scan
        cmp     al,'-'
        je      end_scan
        cmp     al,' '
        je      skip
        mov     tempstr[bx],al 
        inc     bx
skip:   inc     di
        jmp     short extract_loop

;-------------------------------------------------------------------------;
;  Having scanned target option, check it wasn't all null                 ;
;-------------------------------------------------------------------------;

end_scan:
        or      bx,bx
        jz      error_exit

;-------------------------------------------------------------------------;
;  Otherwise complete the target string with a null and return a pointer  ;
;-------------------------------------------------------------------------;

        xor     ax,ax
        mov     tempstr[bx],al      ; terminate with a NULL
        mov     ax,DataOFFSET tempstr
        mov     dx,ds                           ; pointer to return string
        jmp     short return                    ; normal return

;-------------------------------------------------------------------------;
;  Error exit                                                             ;
;-------------------------------------------------------------------------;

error_exit:
        xor     ax,ax
        xor     dx,dx

;-------------------------------------------------------------------------;
;  Return to caller                                                       ;
;-------------------------------------------------------------------------;

return:

cEnd

;-------------------------------------------------------------------------;
;                                                                         ;
;    syntax         int stoi(str)                                         ;
;                       char far *str;                                    ;
;                                                                         ;
;    description    Converts the string passed to it to a 16-bit integer  ;
;                   which is returned in AX. If the number starts "0x"    ;
;                   it is treated as a hexadecimal number. The string     ;
;                   is terminated by the first non-number  character.     ;
;                                                                         ;
;-------------------------------------------------------------------------;


cProc	_stoi,<NEAR,PUBLIC,es,di>
	parmD	int_str
cBegin
        cld

;-------------------------------------------------------------------------;
;  Get pointer to string in es:di from parameter on the stack             ;
;-------------------------------------------------------------------------;

	les	di,int_str
	mov	bx,di			;save in bx

;-------------------------------------------------------------------------;
;  Find string length                                                     ;
;-------------------------------------------------------------------------;

        xor     ax,ax           ; search for a NULL (0)
        mov     cx,0FFFFh
        repne   scasb
        not     cx
        dec     cx              ; cx now contains the string length

;-------------------------------------------------------------------------;
;  Check for zero length string                                           ;
;-------------------------------------------------------------------------;

	or	cx,cx
	jnz	skip_spaces
        jmp	finish

;-------------------------------------------------------------------------;
;  Check for string full of spaces                                        ;
;-------------------------------------------------------------------------;

skip_spaces:
        mov     di,bx           ; restore di
        mov     al,' '          ; skip spaces, note cx contains string length
        repe    scasb
        dec     di
        xor     ax,ax           ; return value 0
	or	cx,cx
	jnz	check_for_hex
        jmp	finish

;-------------------------------------------------------------------------;
;  Parse string, first check for hex prefix                               ;
;-------------------------------------------------------------------------;

check_for_hex:
        cmp     BYTE PTR es:[di],'0'
        jne     get_decimal 
        cmp     BYTE PTR es:[di+1],'x'  ; check for 0x preceding number
        je      get_hex
        cmp     BYTE PTR es:[di+1],'X'  ; check for 0X preceding number
        jne     get_decimal             ; which indicates a hex number
        jmp     short get_hex

;-------------------------------------------------------------------------;
;  Parse decimal number, i is the working value, stored in ax,            ;
;-------------------------------------------------------------------------;

get_decimal:  
        mov     cl,es:[di]
        cmp     cl,'0'
        jb      finish
        cmp     cl,'9'
        ja      finish
        mov     bx,10
        mul     bx                      ; ax = i * 10
        mov     bl,cl
        sub     bl,'0'                    
        sub     bh,bh
        add     ax,bx                   ; ax = (i * 10) + ch - '0'
        inc     di
        jmp     short get_decimal   

;-------------------------------------------------------------------------;
;  Parse hexadecimal number, i is the working value, stored in ax,        ;
;-------------------------------------------------------------------------;

get_hex:  
        inc     di
        inc     di                      ; skip past 0x 
hex_loop:
        mov     cl,es:[di]
        cmp     cl,'0'
        jb      check_hex_upper
        cmp     cl,'9'
        ja      check_hex_upper
        shl     ax,1                    ; decimal digit of hex number
        shl     ax,1 
        shl     ax,1 
        shl     ax,1                    ; ax = i * 16
        mov     bl,cl
        sub     bl,'0'
        sub     bh,bh
        add     ax,bx                   ; ax = (i * 16) + ch - '0'
        inc     di
        jmp     short hex_loop
check_hex_upper:  
        cmp     cl,'A'
        jb      check_hex_lower
        cmp     cl,'F'
        ja      check_hex_lower
        shl     ax,1                    ; decimal digit of hex number
        shl     ax,1 
        shl     ax,1 
        shl     ax,1                    ; ax = i * 16
        mov     bl,cl
        sub     bl,'A'
        sub     bh,bh
        add     bl,10
        add     ax,bx                   ; ax = (i * 16) + ch - 'A' + 10
        inc     di
        jmp     short hex_loop
check_hex_lower:  
        cmp     cl,'a'
        jb      finish
        cmp     cl,'f'
        ja      finish
        shl     ax,1                    ; decimal digit of hex number
        shl     ax,1 
        shl     ax,1 
        shl     ax,1                    ; ax = i * 16
        mov     bl,cl
        sub     bl,'a'
        sub     bh,bh
        add     bl,10
        add     ax,bx                   ; ax = (i * 16) + ch - 'A' + 10
        inc     di
        jmp     short hex_loop

;-------------------------------------------------------------------------;
;  Restore registers and return, ax already set up with return value      ;
;-------------------------------------------------------------------------;

finish:

cEnd

sEnd	Code

        end


