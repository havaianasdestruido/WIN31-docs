;
;	spstart.asm
;
;	Adapted from winstart.asm to make spooler smaller...
;
;
        .xlist
	memS = 1	; small model by default
        ?DF = 1		; Dont generate default segment definitions
        ?PLM = 1	; Pascal calling
        ?WIN = 1	; windows hacks
        include cmacros.inc
	.list

SW_SHOWNORMAL	equ 1

createSeg   _TEXT,CODE,PARA,PUBLIC,CODE
createSeg   _SPINIT,INIT,PARA,PUBLIC,CODE

;
; Define data segment order for data.  Para alignment.
;
createSeg   NULL,NULL,PARA,PUBLIC,BEGDATA,DGROUP
createSeg   _DATA,DATA,PARA,PUBLIC,DATA,DGROUP
createSeg   CDATA,CDATA,WORD,COMMON,DATA,DGROUP
createSeg   CONST,CONST,WORD,PUBLIC,CONST,DGROUP
createSeg   _BSS,_BSS,PARA,PUBLIC,BSS,DGROUP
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

public  __acrtused2, __acrtused
        __acrtused = 0CACh
        __acrtused2 = 9876h

sEnd        DATA

externFP    <FATALEXIT>
externFP    <GetInstanceData>
externFP    <BringWindowToTop>
externFP    <ShowWindow>
externFP    <GetLastActivePopup>
externFP    <SetActiveWindow>

sBegin  CODE
assumes CS,CODE

if 0

        PUBLIC  __chkstk,_chkstk,chkstk
__chkstk:
_chkstk:
chkstk:
        pop     bx
        sub     ax,sp
        jae     stkerr
        neg     ax
        cmp     ss:[pStackTop],ax
        ja      stkerr
        cmp     ss:[pStackMin],ax
        jbe     chkstk1
        mov     ss:[pStackMin],ax
chkstk1:
        mov     sp,ax
        jmp     bx

stkerr:
        errn$   __astkovr

labelNP <PUBLIC,__astkovr>
        mov     al,-1
	cbw

	;*** FIX30: CHANGE THIS!!!!!!!!!!!!!!!!!!!!!!!!!!!!
        cCall   FATALEXIT,<ax>
endif

sEnd    CODE


sBegin  DATA
externW  __psp              ; psp:0 (paragraph #)
externW hInst
externW hWnd
sEnd    DATA

externFP   <WAITEVENT>
externFP   <INITAPP>
externFP   <INITTASK>
externFP   <MainInit>
externFP   <SpoolerError>
externFP   <PrintManMain>

sBegin  INIT
assumes CS,INIT

;
;  Application startup code:
;       1. call INITTASK to process task parameters
;       2. call WAITEVENT(NULL);
;       3. call INITAPP(hInstance);
;       4. call WINMAIN(hPrevInstance, cmdShow);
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
	;		(unused)
        ;       SI = hPrevInstance
        ;       DI = hInstance
        or      ax,ax
        jz      noinit
        mov     __psp,es                ; Remember PSP for runtimes
        mov     hInst,di		; save away hInstance
;
;	push args on stack for WinMain
;
	push	dx			; nCmdShow
	push	si			; hPrevInstance;

        xor     ax,ax
        cCall   WAITEVENT,<ax>          ; Clear initial PostEvent that got this task started.
        cCall   INITAPP,<hInst>         ; do windows task initialization
        or      ax,ax
	jz	noinit

	pop	ax			; get back hPrevInstance
	or	ax,ax			; if zero,
	jz	more			; ok

;	there is a previous instance of spooler
;	activate it and go away
					; ax = hPrevInstance
	lea	bx, hWnd		; bx = &hWnd
	mov	cx, 2			; cx = sizeof(hWnd)
	cCall	GetInstanceData, <ax,bx,cx>

	cCall	GetLastActivePopup, <hWnd>
	push	ax

	mov	ax, SW_SHOWNORMAL
	cCall	ShowWindow, <hWnd, ax>
	cCall	BringWindowToTop, <hWnd>

	pop	ax
	cCall	SetActiveWindow, <ax>

	jmp	short noinit		; exit

more:
	pop	ax			; get cmdShow back
	push	hInst
	push	ax			; call maininit (hinst,cmdshow)
	call	MainInit
	or	ax,ax			; initialization failed?
	jz	noinit
	mov	hWnd,ax 		; return value is main window handle

	call	PrintManMain     	; call main function
ix:
	mov	ah,4ch
	int	21h
noinit:
        mov     al,0FFh
        jmp     ix

sEnd    INIT

	end __astart
