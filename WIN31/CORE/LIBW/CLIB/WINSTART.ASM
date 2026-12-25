;-------------------------------------------------------
;
;  Windows start up module
;
if1
    ?WINLIBC = 0
    ?PASCAL = 0
    ifndef ?PASLIBW
        ifndef ?LLIBW
            ifndef ?CLIBW
                ifndef ?MLIBW
                    ifndef ?SLIBW
                        ?WINLIBC = 1
                        ifndef ?MLIB
                            memS = 1
                            %out ! Compiling for SWINLIBC.LIB/CWINLIBC.LIB
                        else
                            memM = 1
                            %out ! Compiling for MWINLIBC.LIB/LWINLIBC.LIB
                        endif
                    else
                        memS = 1
                        %out ! Compiling for SLIBW.LIB
                    endif
                else
                    memM = 1
                    %out ! Compiling for MLIBW.LIB
                endif
            else
                memC = 1
                %out ! Compiling for CLIBW.LIB
            endif
        else
            memL = 1
            %out ! Compiling for LLIBW.LIB
        endif
    else
        ?PASCAL = 1
        memM = 1
        %out ! Compiling for PASLIBW.LIB
    endif
    ifndef ?OEMLIBC
        ?LIBOEM = 0
    else
        ?LIBOEM = 1
        %out ! Compiling for OEMLIBC.LIB
    endif
endif

        .xlist
        ?DF = 1     ; Dont generate default segment definitions
        ?PLM = 1;
        ?WIN = 1;
        include cmacros.inc
	.list

;
; Define single code segment
;
createSeg   _TEXT,CODE,PARA,PUBLIC,CODE

;
; Define data segment order for data.  Para alignment.
;
createSeg   NULL,NULL,PARA,PUBLIC,BEGDATA,DGROUP
createSeg   _DATA,DATA,PARA,PUBLIC,DATA,DGROUP
createSeg   CDATA,CDATA,WORD,COMMON,DATA,DGROUP
createSeg   CONST,CONST,WORD,PUBLIC,CONST,DGROUP
createSeg   _BSS,_BSS,PARA,PUBLIC,BSS,DGROUP
createSeg   DBDATA, dbdata, word, common, DATA, DGROUP ; qc2, see below

createSeg   XIB,XIBSEG,WORD,PUBLIC,DATA,DGROUP
createSeg   XI, XISEG, WORD,PUBLIC,DATA,DGROUP
createSeg   XIE,XIESEG,WORD,PUBLIC,DATA,DGROUP
createSeg   XPB,XIBSEG,WORD,PUBLIC,DATA,DGROUP
createSeg   XP, XISEG, WORD,PUBLIC,DATA,DGROUP
createSeg   XPE,XIESEG,WORD,PUBLIC,DATA,DGROUP
createSeg   XCB,XCBSEG,WORD,PUBLIC,DATA,DGROUP
createSeg   XC, XCSEG, WORD,PUBLIC,DATA,DGROUP
createSeg   XCE,XCESEG,WORD,PUBLIC,DATA,DGROUP
defGrp      DGROUP,DATA

assumes DS,DATA

sBegin      NULL
            DD  0
labelW      <PUBLIC,rsrvptrs>
maxRsrvPtrs = 5
            DW  maxRsrvPtrs
            DW  maxRsrvPtrs DUP (0)
sEnd        NULL

externW <pLocalHeap,pAtomTable,pStackTop,pStackMin,pStackBot>

sBegin      DATA

public  __acrtused2
        __acrtused2 = 9876h

globalCP    __aaltstkovr,-1	; Used by _aFchkstk

sEnd        DATA

;externFP    <FATALEXIT>
;externP    <_exit>
externP    <__nmalloc>	      ; Make sure LINK finds our CMEM

if ?PASCAL
externFP    <RGB>       ; Pull in PASLIBW.OBJ 
externFP    <ASMGQQ,MISHQQ>
endif                   

; Additions to Windows libraries for QC 2.0
; These ordinarily live in CRT0.OBJ, which we extract during library setup
; Add this module to get them back in.
;



sBegin	dbdata			    ; Debugger Screen swap setup segment
assumes ds,data
globalW  ___aDBswpflg,0 	    ;* Flag == __aDBswpyes if should attempt swapping
globalW  ___aDBswpchk,___aDBretaddr ;* By default points to a model dependent ret
globalW  __aDBrterr,___aDBretaddr   ;*
globalW  ___aDBexit,___aDBretaddr   ;*	(Report we are exiting)
staticD  __aDBcallbk,0		    ;* Call back address to debugger
sEnd
	public	__aDBdoswp
__aDBdoswp	=	0d6d6h


sBegin  CODE
assumes CS,CODE

___aDBretaddr:			    ; label to appropriate "RET"
	ret			    ; Default dbdata address

sEnd	CODE

; end of QC 2.0 additions



sBegin  CODE
assumes CS,CODE


; C 6.0 requires that both near and far versions of chkstk be available

; chkstk stub for compatibility with older modules
        PUBLIC  __chkstk,_chkstk,chkstk
__chkstk:
_chkstk:
chkstk:
if sizeC
	jmp	short __aFchkstk
else
	jmp	short __aNchkstk
endif


; near version of chkstk
labelP	<PUBLIC, __aNchkstk>
	pop	bx			; get return address
	inc	ax
	and	al,0FEh 		; round up to nearest even
	sub	ax,sp
	jae	__astkovr
	neg	ax
	cmp	ss:[pStackTop],ax
	ja	__astkovr
	cmp	ss:[pStackMin],ax
	jbe	nchkstk1
	mov	ss:[pStackMin],ax
nchkstk1:
	mov	sp,ax
	jmp	bx			; jump to return address


; far version of chkstk
labelP	<PUBLIC, __aFchkstk>
        pop     bx
	pop	dx			; get far return address
	inc	ax
	and	al,0FEh 		; round up to nearest even
        sub     ax,sp
        jae     stkerr
        neg     ax
        cmp     ss:[pStackTop],ax
        ja      stkerr
        cmp     ss:[pStackMin],ax
	jbe	fchkstk1
        mov     ss:[pStackMin],ax
fchkstk1:
        mov     sp,ax
        push    dx
        push    bx
ccc     proc    far
        ret
ccc     endp

stkerr:
        mov     dx,word ptr [__aaltstkovr]
        inc     dx
	jz	__astkovr
        jmp     [__aaltstkovr]


labelNP <PUBLIC,__astkovr>
        mov     al,-1
	db	0BBh		;first part of MOV BX, (imd) to prevent al
				;from being changed until we finally exit
labelNP <PUBLIC,__cintDIV>
        mov     al,-2
        db      0BBh

labelNP <PUBLIC,__fptrap>
        mov     al,-3
	db	0BBh

labelNP <PUBLIC,__amsg_exit>
	mov	al,-4

	mov	ah, 4ch 	;exit now
	int	21h

;	 cbw
;	 cCall	 _exit, <ax>

;	 ;*** FIX30: CHANGE THIS!!!!!!!!!!!!!!!!!!!!!!!!!!!!
;	 cCall	 FATALEXIT,<ax>
;
; above doesn't return


labelP  <PUBLIC,__NMSG_WRITE>           ; pascal calling
cProc   __NMSG_TEXT,<PUBLIC>            ; pascal calling
;   parmW   msgt
cBegin  nogen
        xor     ax,ax
        ret     2
cEnd    nogen

sEnd	 CODE


if   ?WINLIBC

sBegin  DATA
assumes DS,DATA

globalW STKHQQ,0			; not clear what this means for dynalink libs
					; but STKHQQ is needed for stackavail
					; and alloca in the C library

sEnd	DATA

endif ;?WINLIBC

ife  ?WINLIBC

sBegin  DATA
externW  __psp              ; psp:0 (paragraph #)

globalW STKHQQ,0	     ; something for pascal stack checking

staticW hPrev,0             ; saved parameters for WINMAIN
staticW hInstance,0
staticD lpszCmdline,0
staticW cmdShow,0
sEnd    DATA

ife ?LIBOEM
externFP   <WAITEVENT>
externFP   <INITAPP>
endif

externFP   <INITTASK>
externP    <WINMAIN>
externP    <_exit>

ife ?PASCAL
externFP   <LOCKSEGMENT>
externFP   <UNLOCKSEGMENT>
externP    <__cinit>
externP    <__setargv>
externP    <__setenvp>
endif

sBegin  CODE
assumes CS,CODE

;
;  Application startup code:
;       1. call INITTASK to process task parameters
;       2. call WAITEVENT(NULL);
;       3. call INITAPP(hInstance);
;       4. call WINMAIN(hInstance, hPrevInstance, lpCommandLine, cmdShow);
;       5. call exit with parameter returned from WINMAIN
;
labelNP <PUBLIC,__astart>
        cCall   INITTASK
        ; Returns:
        ;   Failure:
        ;       AX = zero if it failed
        ;   Success:
        ;       AX = 1
        ;       CX = stack limit
        ;       DX = cmdShow parameter to CreateWindow
        ;       ES:BX = -> DOS format command line (ES = PSP address)
        ;       SI = hPrevInstance
        ;       DI = hInstance
        or      ax,ax
        jz      noinit
        mov     __psp,es                ; Remember PSP for runtimes
	mov	STKHQQ,cx		; Setup for _stackavail
        mov     hPrev,si
        mov     hInstance,di
        mov     word ptr lpszCmdline,bx
        mov     word ptr lpszCmdline+2,es
        mov     cmdShow,dx

ife ?PASCAL
        call    __cinit                 ; initialize runtime

if memS OR memM
		; guard against seg movement during allocs if small data
	mov	ax,0ffffh
	cCall	LOCKSEGMENT, <ax>
endif

        call    __setargv               ; initialize ___argc and ___argv
        call    __setenvp               ; initialize __environ

if memS OR memM
	mov	ax,0ffffh
	cCall	UNLOCKSEGMENT, <ax>
endif
endif

ife ?LIBOEM
        xor     ax,ax
        cCall   WAITEVENT,<ax>          ; Clear initial PostEvent that got this task started.
        cCall   INITAPP,<hInstance>     ; do windows task initialization
        or      ax,ax
        jz      noinit
endif
        cCall   WINMAIN,<hInstance,hPrev,lpszCmdline,cmdShow>
ix:
        cCall   _exit,<ax>              ; exit with okay paramter
noinit:
        mov     al,0FFh
	jmp short ix



sEnd	 CODE

endif       ; ife ?WINLIBC


sBegin	CODE
assumes cs,CODE

cProc   __nullcheck,<PUBLIC>    ; Stub out nullcheck procedure as our DS
cBegin  nogen                   ; format is incompatable.
        ret
cEnd    nogen

sEnd	CODE

if ?WINLIBC
xend	macro
	END
	endm
else
xend	macro
	end __astart
	endm
endif

	xend
