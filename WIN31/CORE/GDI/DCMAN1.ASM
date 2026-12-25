        TITLE   GDI Display Context Manager - Create DC
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: dcman1.asm
;
; GDI display context manager.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;-----------------------------------------------------------------------;

; Adobe ATM HACK NOTES
;
; Adobe Type Manager patches GDI up the wazoo in order to run.	Various
; hackish things have to be done to keep this working.
; Here is the general sequence of events that takes place:
;
; 1. ATM install replaces system.drv with atmsys.drv in system.ini.
;    NOTE: ATM install can't handle fully qualified system.drv name
;    in sys.ini!
; 2. atmsys.drv hooks LoadModule, then loads system.drv.  Hooking is
;    done by doing a getprocaddress, then checking first 5 bytes
;    for standard NODATA windows prolog (inc bp, etc)
; 3. The LoadModule() hook waits for GDI.EXE to be loaded: when it
;    is, the loadmodule hook is unhooked, GDI is loaded, then we
;    proceed to step 4.
; 4. The following routines are hooked, this time by looking for a
;    mov ax,DS followed by 5 bytes of standard windows prolog (inc bp, etc).
;
;	    CreateDC/CreateIC/CreateCompatibleDC (see below)
;	    DeleteDC
;	    PlayMetaFile
;	    Escape
;	    EnumFonts
;	    GetCharWidth
;	    GetTextExtent
;	    SelectObject
;	    ExtTextOut
; 5. ATM patches the CreateDC/IC/CompatibleDC calls by patching
;    InternalCreateDC, which is a common internal entry point used
;    by all three.  They find the address of this by searching from CreateDC
;    for the standard Windows prolog.
;
; 6. In addition to patching CreateDC and DeleteDC, the code of those two
;    routines is scanned for far calls to certain kernel routines, which
;    are then patched to point into ATM:
;
;	CreateDC:
;	    LoadLibrary
;	    GetProcAddress
;	    FreeLibrary
;	DeleteDC
;	    FreeLibrary
;
; To get all this to work, two new API macro keywords have been defined
; (valid only in the gdi.api file):
;
;	ATMFRAME	- Generate 5 bytes of old windows prolog (with inc bp)
;	ATMFRAMEDS	- Same as ATMFRAME, but first generate mov ax,_DATA
;
; In GDI.API, a new macro ATM_LPFN has been defined that generates the
; far calls that the ATM CreateDC/DeleteDC patcher expects to find.  The
; actual code for these two functions calls indirect through the address
; part of these far calls (see dcman1.asm and dcman2.asm) rather than calling
; KERNEL directly.
;
; To deal with the InternalCreateDC hooking madness, ATMInternalCreateDC
; has been defined in GDI.API which has the proper inc bp prolog, and the
; various CreateDC routines call or jump to it.
;
; Note that since ATM doesn't patch some of the new 3.1 text APIs, it won't
; work with APIs that call those new APIs.  Oh well...
;
        .xlist
        include cmacros.inc
        include environ.inc
        include gdimacro.inc
        include gdiobj.inc
        include gdixform.inc
        include gdistock.inc
        include gditype.inc
        include gdiinfo.inc
        include gdidc.inc
	include	gdipal.inc
	include gdimem.inc
	include gdifeng.inc
	.286p
        .list

BIG             equ     32767           ;MAX + integer
Rop2Copy        equ     13              ;Rop2 source copy

Create4DC       equ     00000000b       ;Create the DC for a physical device
Create4Mem      equ     00000001b       ;Create the DC for a memory DC
Create4IC       equ     10000000b       ;Create the DC for an info context

;       The ACIndex structure is used to index into a frame structure
;       that is initialized to zero upon entry into InternalCreateDC.
;       There are two portions to the table, local handles and junk.
;       The local handles are handles allocated for the DC being
;       created.  Depending on how far into the creation the code gets,
;       or whether this is the first DC created for a device, some of
;       the handles may be zero.  The junk may or may not be zero.
;       They may be handles or they might just be magic numbers.
;       The reason they are put into the table is so that they will be
;       initialized to zero and if non-zero at some point in the code
;       a certain operation had taken place (i.e. ModHandle <> 0 indicates
;       that the module was loaded for this DC),

ACIndex         struc                   ;Indexes to allocation chain handles
  ACDC          dw      ?               ;  Display Context
  VRgn          dw      ?               ;  Handle to vis & rao clip region
  AChLDev       dw      ?               ;  Logical Device Block
  ACPBlock      dw      ?               ;  Physical Device Block

;
; NOTE: the preceding fields MUST be defined in the order given!
;	If you add any local blocks to this, modify ACLocalFree below!
;
;       The following are the "junk" handles and such
  ACData        dw      ?               ;  OEM Device Specific Data (Global)

  hMF           dw      ?               ;  Handle to metafile if banding device
  hStuff        dw      ?               ;  Handle to OEM dependant stuff if <>0
  ModHandle     dw      ?               ;  Handle to driver module if <> 0

ifdef   DEBUG
  hTask         dw      ?               ;  The current task handle
endif;  DEBUG
ACIndex         ends

;
; Number of local objects in ACIndex to be freed by retAChain
;
  ACLocalFree	equ ACPBlock/2+1	;  Number of local objects to free

page

;       Imported Kernel Routines

	ExternFP FreeObject		;Free a local handle
        ExternFP LocalAlloc             ;Allocate local space
        ExternFP GlobalFree             ;Free a global handle
        ExternFP DeletePathName         ;Delete a file from the disk
	ExternFP GDIAddAtom		;Add text string
	ExternFP GDIDeleteAtom		;Deleted an atom
        ExternFP GetTempFileName
        ExternFP GetCurrentTask
	ExternFP GetProcAddress

;       Imported Internal String Routines

        ExternFP lstrcpy                ;Copy a string
        ExternFP lstrcat                ;Concat two strings


;       Other GDI Routines

	ExternFP MulDiv			;a*b/c
        ExternFP SansColon              ;Add/Delete atom sans trailing colon
        ExternFP SetBkColor             ;Set background color
        ExternFP SetTextColor           ;Set text color
        ExternNP LockDC                 ;Lock a DC
        ExternNP UnlockDC               ;Unlock a DC
        ExternFP DeleteDC               ;Destroy a DC
        ExternFP CreateRectRgn          ;Create a rectangular region
        ExternFP IntersectVisRect       ;Intersect the vis rgn with a rectangle
        ExternFP CreateMetaFile         ;Just like the sign says
        ExternFP CloseMetaFile          ;Close a metafile
        ExternFP DeleteBandingMetaFile  ;Delete a metafile
        ExternFP SelectObject           ;Select an object
        ExternFP GetPFont               ;Get physical font and transform
        ExternFP GetPPen                ;Get the physical pen
        ExternFP GlobalAlloc            ;Allocate global object/set owner field
        ExternNP GDILocalAlloc          ;Allocate local  object
        ExternFP GetSpoolTempDrive      ;Get a temp drive from spooler
        ExternFP SaveDC
	ExternFP InitDevicePalette	; initialize palette for hdevice

	ExternFP SearchEnv		;Search Environment table
	ExternNP HowLongIsIt		;Get string length

;       Things to let other GDI modules know about

        Public  FreeHandles
        Public  MyAlloc
        Public  MyDeleteAtom

        Public  hLDevHead
        Public  hScreenDC
        Public  metaPrefix

page
sBegin  data

	ExternW hStaticBitmap		;Handle to the static bitmap
	ExternW DisplayAtom		;Atom of the display driver
	ExternW MGXWMFAtom		;Atom for Micrografx's MGXWMF device
	ExternB StockObj		;Stock object table
	ExternD ObjectCount		;System wide object count
	ExternW NullPortAtom		;Atom of the "None" Port
	ExternW	LDefaultPalette		; handle to default palette

GlobalW	DeviceFontVersion,0		;Initially zero, will be set to
					;the version supported by the 
					;display driver.

ifdef DEBUG
GlobalW hFirstDC,0                      ;handle of first DC in chain
endif
 
hScreenDC       dw      0
hLDevHead       dw      0               ;Handle to first logical device
dpScreenRaster	dw	0
extension       db      '.drv',0        ;Driver default extension
metaPrefix      db      'MF',0          ;Banding metafile extension

sEnd    data
page
sBegin  code
assumes cs,code
assumes ds,data

;
; ATM patching hackery:
;
; ATM scans starting at CreateDC and DeleteDC looking for the first
; occurence of far calls to LoadLibrary, GetProcAddress, and FreeLibrary, then
; patches the calls to point into itself.
;
; In the validation layer, we've placed far calls to those routines in the
; appropriate place.  So in the "real" code, we jump indirect through
; these stub calls rather than calling kernel directly.
;
	ExternD     CreateDC_lpfnLoadLibrary
	ExternD     CreateDC_lpfnFreeLibrary
	ExternD     CreateDC_lpfnGetProcAddress

; Hooked call to allow ATM to see CreateCompatibleDC calls in a 3.0 compatible way
; (defined in GDI.API)
;
	ExternFP    ATMInternalCreateDC

;--------------------------Public-Routine-------------------------------;
; HDC FAR PASCAL CreateCompatibleDC(HDC)
; HDC hDC;
;
; A memory Display Context which is compatible with the given
; Display Context is created.
;
; Returns: AX = new handle if OK.
;	   AX = 0 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 16-Jan-1987 10:14:29	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreateCompatibleDC,<FAR,PUBLIC,LOADDS>,<si>
        parmw   hDC                     ;--> to a real DC
cBegin

        GDIRequestSem
        mov     si,HDC                  ;--> DC
        or      si,si                   ;Is hDC null?
        jnz     CreateCompat10          ;  No, assume valid DC
        mov     si,[hScreenDC]          ;  Yes, default to the screen

CreateCompat10:
        LMHtoP  si
        xor     ax,ax
        mov     dx,hPDeviceBlock[si]    ;Set hPdeviceBlock and hLDevice
        mov     cx,hLDevice[si]         ;  for InternalCreateDC

        mov     bx,[si].ilObjType       ; get object type
        and     bx,NOT OBJ_FLAGS
        cmp     bx,OBJ_DC               ;Is this really a DC?
        jl      CreateCompatExit        ;  No
        cmp     bx,OBJ_METADC           ;Is this really a DC or a metadc
        jg      CreateCompatExit        ;  No

        mov     bx,dx                   ;Make sure this is a raster device
        LMHtoP  bx                      ;--> GDIInfo

;       mov     bx,PhysGDIInfo.dptechnology[bx]                         ;091285
;       dec     bx                                                      ;091285
;       cmp     bx,DT_RASCAMERA-1                                       ;091285
;       jg      CreateCompatExit        ;Don't allow it                 ;091285
;	.errnz	DT_PLOTTER						;091285
;	.errnz	DT_RASDISPLAY-1 					;091285
;	.errnz	DT_RASPRINTER-2 					;091285
;	.errnz	DT_RASCAMERA-3						;091285

        test    PhysGDIInfo.dpRaster[bx],RC_BITBLT                      ;091285
        jz      CreateCompatExit        ;Don't allow it                 ;091285

        mov     bl,Create4Mem           ;Show this will be a memory DC

        farptr  lpNull,ax,ax
;
; Call the hooked version of InternalCreateDC that may have been hooked by ATM
; This eventually calls InternalCreateDC, with bl, cx, and dx set up.
;
	cCall	<far ptr ATMInternalCreateDC>,<lpNull,lpNull,lpNull,lpNull>

CreateCompatExit:
        GDIClearSem

cEnd

page

;--------------------------Public-Routine-------------------------------;
; HDC FAR PASCAL CreateDC(LPSTR,LPSTR,LPSTR,LPSTR)
; LPSTR lpDriverName;
; LPSTR lpDeviceName;
; LPSTR lpDOSFileName;
; LPSTR lpStuff;
;
; A Display Context is created for the given logical/physical device
; combination.	If an error occurs at any time in creating the DC, any
; space allocated will be returned to the free pool and an error
; returned to the caller as zero in AX.  If OK, the handle to the new
; Display Context is returned in AX.
;
; Returns: AX = handle to new DC if OK.
;	   AX = 0 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 16-Jan-1987 10:14:29	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreateDC,<FAR,PUBLIC,LOADDS>

;	parmd	lpDriverName		;Module to load (i.e HPPLOTS.MOD)
;	parmd	lpDeviceName		;Driver to use	(i.e HP7470)
;	parmd	lpDOSFileName		;DOS File name for output (or null)
;	parmd	lpStuff 		;Device specific stuff (gdi ignores it)

cBegin nogen
	xor	cx,cx
	xor	dx,dx
        xor     bl,bl                   ;Show normal DC
	.errnz	Create4DC
	jmp	ATMInternalCreateDC	; Call routine possibly hooked by ATM
cEnd nogen
page

;--------------------------Public-Routine-------------------------------;
; HDC FAR PASCAL CreateIC(LPSTR,LPSTR,LPSTR,LPSTR)
; LPSTR lpDriverName;
; LPSTR lpDeviceName;
; LPSTR lpDOSFileName;
; LPSTR lpStuff;
;
; A DC is created for the given logical/physical device combination.
; If an error occurs at any time in creating the DC , any space
; allocated will be returned to the free pool and an error returned
; to the caller.  The vis region for the DC will be set to null so
; that no output can occur for the device.  Also, if the device is
; a banding type device, no metafile will be created for it.
; If OK, the handle to the new Display Context is returned in AX,
; else AX returns zero.
;
; Returns: AX = handle to new DC if OK.
;	   AX = 0 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 16-Jan-1987 10:14:29	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreateIC,<FAR,PUBLIC,LOADDS>

;	parmd	lpDriverName		;Module to load (i.e HPPLOTS.MOD)
;	parmd	lpDeviceName		;Driver to use	(i.e HP7470)
;	parmd	lpDOSFileName		;DOS File name for output (or null)
;	parmd	lpStuff 		;Device specific stuff (gdi ignores it)

cBegin nogen
	xor	cx,cx
	xor	dx,dx
        mov     bl,Create4IC            ;Show Information Context
	jmp	ATMInternalCreateDC	; Call routine possibly hooked by ATM

cEnd nogen
page

;--------------------------Public-Routine-------------------------------;
; HDC FAR PASCAL InternalCreateIC(LPSTR,LPSTR,LPSTR,LPSTR)
; LPSTR lpDriverName;
; LPSTR lpDeviceName;
; LPSTR lpDOSFileName;
; LPSTR lpStuff;
;
; A DC is created for the given logical/physical device combination.
; If an error occurs at any time in creating the DC, any space
; allocated will be returned to the free pool and an error returned
; to the caller.
;
; The DC may be to either a memory bitmap or a physical device or
; may be an information context.
; if OK the handle to the new Display Context is returned in AX,
; else AX returns zero.
;
; Entry: Parameters as defined below
;	(BL) = DC Type	(memory, physical, or info)
;	(CX) = hLDevice if for a memory DC
;	(DX) = hPDeviceBlock if for a memory DC
;
; Returns: AX = handle to new DC if OK.
;	   AX = 0 if error.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue Jan 20 10:13:24 1987  	-by-	Hock Lee	[hockl]
; Changed LockDC stack parameter to register.
;  Fri 16-Jan-1987 10:14:29	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	InternalCreateDC,<FAR,PUBLIC,LOADDS>,<si,di>

        parmd   lpDriverName            ;Module to load (i.e HPPLOTS.MOD)
        parmd   lpDeviceName            ;Driver to use  (i.e HP7470)
        parmd   lpDOSFileName           ;DOS File name for output (or null)
        parmd   lpStuff                 ;Device specific stuff (gdi ignores it)
	localb	DCType			;Type of DC (device or memory)
	localw	MemPBlock		;hPDeviceBlock for memory DC
	localw	MemLBlock		;hLDevice for memory DC

        localw  DriverAtom              ;Driver name atom
        localw  DeviceAtom              ;Physical device name handle
        localw  FileNameAtom            ;Filename Atom
        localw  BitsPixel               ;Bits/Pixel and #Planes
        localw  TempDriverAtom          ;Used for selection the font
        localw  EnvironAtom             ;Atom to use for environment search
        localv  AChain,%(SIZE ACIndex)  ;Allocated handle chain
        localv  TempRect,%(SIZE RECT)   ;Temp rectangle for stuff
        localv  TempFile,129            ;Room for temp file name


cBegin  CreateDC

	mov	DCType,bl		;parmr
	mov	MemPBlock,dx		;parmr
	mov	MemLBlock,cx		;parmr

        GDIRequestSem
        cCall   MyAddAtom,<lpDriverName>;Convert logical name into an atom
        mov     DriverAtom,ax
        cCall   MyAddAtom,<lpDeviceName>;Convert physical name into an atom
        mov     DeviceAtom,ax
        mov     ax,1                    ;Convert DOS filename into an atom
        cCall   SansColon,<lpDOSFilename,ax>
        mov     FileNameAtom,ax
        or      ax,ax                   ;Null filename given?
        jz      CreateDC4               ;  Yes, use device name atom


;       If the FileNameAtom matches the NullPortAtom, then return an
;       error if creating a real DC (IC's are allowed since they don't
;       do any output).  If the

        cmp     ax,[NullPortAtom]       ;Is it attached to the Null Port?
        jne     CreateDC5               ;  No, OK to create
        cmp     DCType,Create4DC        ;This a real DC?
        je      CreateDC7               ;  Yes, don't allow it

CreateDC4:
        mov     ax,DeviceAtom           ;Use device atom to search environment

CreateDC5:
        mov     EnvironAtom,ax          ;Save environment search atom
        lea     di,AChain               ;Zero allocation chain
        mov     ax,ss
        mov     es,ax
        mov     cx,(SIZE ACIndex)/2
        xor     ax,ax
        rep     stosw
	.errnz	(SIZE ACIndex) AND 1

ifdef   DEBUG
        call    GetCurrentTask          ;Get the current task handle
        or      ax,ax
        jz      CreateDC7
        mov     AChain.hTask,ax
endif;  DEBUG

        mov     ax,SIZE DisplayContext  ;Allocate space for the DC
        call    myAlloc
        mov     AChain.ACDC,ax          ;(save handle here)
        jnz     CreateDC10              ;There was room

CreateDC7:
        jmp     RetAtoms                ;There was no room, abort

CreateDC10:
        test    DCType,Create4Mem       ;Creating a memory DC?
        jz      CreateDC15              ;  No
        call    GetPhys300              ;  Yes, create clipping regions
        jz      CreateDC20              ;  Error, return 0
        mov     si,MemLBlock
        mov     di,MemPBlock
        jmp     CreateDC30              ;Go set up the DC


CreateDC15:
        call    GetLog                  ;Get the logical device
        jcxz    CreateDC20              ;Unsuccessful, return allocated space
        mov     MemLBlock,cx            ;Save handle to logical device
        call    GetPhys                 ;Get Physical Device
        jnz     CreateDC30              ;Was found.  Set up DC

CreateDC20:
        jmp     retAChain               ;Unsuccessful, return allocated space



;       Set up the DC to point to everything that was allocated or was
;       previously allocated, then return the DC's handle to the user.
;
;       Currently:      si = Logical Device handle
;                       di = Physical device block handle

CreateDC30:
        mov     dx,di                   ;Save handle to physical block
        LMHtoP  si                      ;--> Start of logical device
        inc     DevDCRefCnt[si]         ;Increment Dev DC reference count
        mov     ax,LDevAtom[si]         ;Save atom so font can be determined
        mov     TempDriverAtom,ax
        LMHtoP  si,di                   ;--> Start of physical block

        mov     ax,ds
        mov     es,ax
        cld
        mov     di,AChain.ACDC          ;Get DC's handle
        mov     cx,di                   ;  (save a copy)
        LMHtoP  di                      ;--> Start of the DC

        mov     ax,hPDevData[si]        ;Set physical instance handle
        mov     hPDevice[di],ax         ;(handle must come from phys dev block)

        mov     ax,AChain.VRgn          ;Set visible region
        mov     hVisRgn[di],ax
	mov	globalDCFlags[di],LVBEnable	;enable lvb bounds accumulation

ifdef DEBUG
        mov     ax,hFirstDC             ; put head of chain in next pointer
        mov     [di].hNextDC,ax
endif;DEBUG

        add     di,ilObjType            ;--> object type


;       The setting of the DC type will be delayed until right before
;       exiting because the banding metafile stuff needs the selects
;       to be transparent.

	mov	ax,OBJ_IC		;Set object type
	test	DCType,Create4IC
	jnz	@F
	mov	al,low(OBJ_DC)
	.errnz	high(OBJ_DC)-high(OBJ_IC)
@@:
        stosw
	.errnz	ilObjType-2

	mov	bl,DCType		;Set DC type flags (device or memory)
	and	bx,DCisMem		; bx = 0 or 1 (used later as index)
	.errnz	Create4Mem-00000001b
	.errnz	DCisMem-00000001b

        mov     ax,word ptr PDevCount[si]
        add     ax,bx
        stosw
        mov     ax,word ptr PDevCount+2[si]
        adc     ax,0
        stosw
	.errnz	ilObjCount-ilObjType-2

	xor	ax,ax
	stosw				; no MetaList
	.errnz	ilObjMetaList-ilObjCount-4

ifdef   DEBUG

        stosw                           ; 0 selection count
        .errnz  ilObjSelCount-ilObjMetaList-2

        mov     ax,AChain.hTask         ;Current task handle
        stosw
	.errnz	ilObjTask-ilObjSelCount-2

endif;  DEBUG

	mov	ax,bx
        or      al,PartialDC            ;Show DC as almost complete
        stosw
	.errnz	DCFlags-MrDCHead-(SIZE ilObjHead)
	.errnz	DCFlags2-DCFlags-1

        add     bx,bx                   ;Increment reference count in the
        inc     PDevRefCnt[si][bx]      ;  physical device block
	.errnz	DCisMem-1
	.errnz	PDevMemRefCnt-PDevRefCnt-2

        mov     ax,AChain.hMF           ;Set handle to metafile
        stosw
	.errnz	hMetaFile-DCFlags-2

        add     di,hBitmap-hClipRgn
	.errnz	hClipRgn-hMetaFile-2	;Skip hClipRgn
	.errnz	hPDevice-hClipRgn-2	;Skip hPDevice
	.errnz	hLPen-hPDevice-2	;Skip hLPen
	.errnz	hLBrush-hLPen-2 	;Skip hLBrush
	.errnz	hLFont-hLBrush-2	;Skip hLFont

        mov     ax,[hStaticBitmap]      ;Select static bitmap incase memory DC
        stosw
	.errnz	hBitmap-hLFont-2

	mov	ax,[LDefaultPalette]	; select default palette
	stosw
	.errnz	dchPal-hBitmap-2

        mov     ax,MemLBlock            ;Save handle to logical block
        stosw
	.errnz	hLDevice-dchPal-2

        mov     ax,AChain.VRgn          ;Set Rao region
        stosw
	.errnz	hRaoClip-hLDevice-2

        mov     ax,dx                   ;Set handle to physical device block
        stosw
	.errnz	hPDeviceBlock-hRaoClip-2

        mov     bx,dx                   ;roll the pointer to the GDIInfo
        LLock   bx                      ;and keep this structure locked
        LMHtoP  bx
        mov     pPDeviceBlock-hPPen[di],bx

        add     di,phDrwMode.Rop2-hPPen ;Skip some stuff
	.errnz	hPPen-hPDeviceBlock-2	;Must follow hRaoCLip

        mov     ax,Rop2Copy             ;Set binary raster op
        stosw

        mov     al,OPAQUE               ;Set background mode
	.errnz	(HIGH Rop2Copy)-(HIGH OPAQUE)
        stosw
	.errnz	bkMode-Rop2-2

        add     di,WindowExtX-phDrwMode.BkColor
	.errnz	BkColor-BkMode-2

;       mov     ax,1                    ;Initial text extent ration 1:1
        dec     ax
	.errnz	OPAQUE-2

        stosw                           ;Set window extents
        stosw
	.errnz	WindowExtY-WindowExtX-2

        add     di,4                    ;Skip viewport origin
	.errnz	ViewportOrgX-WindowExtY-2
	.errnz	ViewportExtX-ViewportOrgX-4

        stosw                           ;Set viewport extents
        stosw
	.errnz	ViewportExtY-ViewportExtX-2

        add     di,MapMode-UserVptOrgX  ;skip to map mode
	.errnz	UserVptOrgX-ViewportExtY-2

        stosw                           ;Set mapping mode
	.errnz	MM_text-1

        stosw                           ;Set transform accellerator
	.errnz	XFormIs1-1
	.errnz	XformFlags-MapMode-2

        stosw                           ;Set relative/absolute mode
	.errnz	ABSOLUTE-1
	.errnz	RelAbsMode-XformFlags-2

        stosw                           ;Set Polygon Filling Mode
	.errnz	BLACKONWHITE-1
	.errnz	PolyFillMode-RelAbsMode-2

        stosw                           ;Set StretchBlt Mode
	.errnz	ALTERNATE-1
	.errnz	StretchBltMode-PolyFillMode-2

        mov     (DCSaveLevel-dcPlanes)[di],al   ;Set save level = 1
	.errnz	dcPlanes-StretchBltMode-2

        mov     ax,BitsPixel            ;Set Bits/Pixel and Planes
        stosw
	.errnz	dcPlanes-StretchBltMode-2
	.errnz	dcBitsPixel-dcPlanes-1

        add     di,DCLogAtom-PenWidthX  ;Set the atoms into the DC
	.errnz	PenWidthX-dcBitsPixel-1

        mov     ax,DriverAtom
        stosw

        mov     ax,DeviceAtom
        stosw
	.errnz	DCPhysAtom-DCLogAtom-2

        mov     ax,FileNameAtom
        stosw
	.errnz	DCFileAtom-DCPhysAtom-2

        mov     cx,AChain.hStuff        ;Get handle to environment stuff
        jcxz    CreateDC40              ;No environment stuff to unlock
        GDIGLOBALUNLOCK cx              ;Unlock the environment stuff

CreateDC40:
        mov     si,AChain.ACDC          ;Save DC handle
        mov     di,si			;di as parameter, destroyed after call
        cCall   LockDC		        ;Lock DC for following calls
        or      ax,ax                   ;Success?
        jz      CreateDC50              ;  No, error

        mov     ax,0FFFFH               ;Set background color to white
        mov     dx,000FFH               ;  (pass in all ones)
        farPtr  ptr1,dx,ax
        cCall   SetBkColor,<si,ptr1>
        or      dx,dx                   ;Success?
        js      CreateDC50              ;  No, errror

;       xor     ax,ax                   ;Set text color to black
        farPtr  ptr1,ax,ax
        cCall   SetTextColor,<si,ptr1>
        or      dx,dx                   ;Success?
        js      CreateDC50              ;  No, error

stuff   equ     [StockObj.hLWhiteBrush]
        cCall   SelectObject,<si,stuff>
        or      ax,ax
        jz      CreateDC50

        LMHtoP  di,si                   ; di --> DC
        mov     ax,[StockObj.hLBlackPen]
        mov     hLPen[di],ax
        cCall   GetPPen,<si>
        or      ax,ax
        jz      CreateDC50


;       The font should be the last thing to be selected to make
;       cleaning up from an error easier (who knows what stuff
;       is created).  If this is the display, select in the
;       system font, else select in the Device Default Font.


        mov     ax,[DisplayAtom]        ;Set 'Z' if the display
        cmp     ax,TempDriverAtom
        mov     ax,[StockObj.hSystemFont]
        je      CreateDC45
        mov     ax,[StockObj.hDevDefaultFont]

CreateDC45:
        mov     hLFont[di],ax
	xor	ax,ax
        cCall   GetPFont,<si,ax>
        or      ax,ax
        jnz     CreateDC60

;       Something has failed.  Destroy the DC that was just created
;       and return an error.  The DeleteDC code will handle any
;       unlocking that must be done.

CreateDC50:
        call    DeleteMetaStuff         ;Delete any metafile stuff
        cCall   DeleteDC,<si>           ;Delete the DC
        xor     ax,ax                   ;Show error
        jmp     short CreateDCExit

CreateDC60:
        and     DCFlags[di],NOT PartialDC


; if the DC is for the driver named "MGXWMF" we will set the TT_NO_DX_MOD
; bit in DCFlags2. Micrografx applications use this "driver" to create 
; metafiles. Later, at ExtTextOut time, if the above bit is set, GDI will
; not to 'A' and 'C' width adjustments on the DX array. This is to prevent
; the adjustments from being done twice when a metafile is created by this
; device and played into another device.
;
; -amitc- 01/04/92.

	mov	cx,DriverAtom		;get the atom for the driver
	cmp	cx,MGXWMFAtom		;is this the MGXWMF driver ?
	jnz	CreateDCNotMGXWMF	;no.
	or	DCFlags2[di],TT_NO_DX_MOD

CreateDCNotMGXWMF:

;       If the DC just created was a banding DC, then a save must
;       be performed on it prior to it's being handed out.

        mov     cx,AChain.hMF           ;Is this a banding device?
        jcxz    CreateDC70              ;  No

        cCall   SaveDC,<si>             ;Do a save for the banding code
        or      ax,ax                   ;Did the save succeed?
        jz      CreateDC50              ;  No, and we got this far

        LMHtoP  bx,si
	mov	ilObjType[bx],OBJ_METADC
CreateDC70:
        mov     ax,si                   ;Return DC handle or error to caller

CreateDCExit:
	or	ax, ax			; Has CreateDC succeeded?
	jnz	CreateDCend	
        GdiLogError DBF_WARNING,ERR_CREATEDC,"CreateDC failed" ; No!. Log the error.
	xor	ax, ax
CreateDCend:
ifdef DEBUG
        jz      @F                      ; If DC failed don't put it in chain!
        mov     hFirstDC,ax             ; put new DC at head of chain
@@:
endif;DEBUG

        GDIClearSem

cEnd    CreateDC
page

;--------------------------Public-Routine-------------------------------;
; GetLog
;
; The logical device block for the given atom is returned to the caller.
; If the device is not found, an attempt will be made to load it.  If the
; load fails, then an error will be returned to the caller in CX.
;
; Entry: None.
;
; Returns: CX = handle to logical device block.
;
; Error Returns: CX = 0.
;
; Registers Destroyed: AX, BX, DX, DI, SI, ES, flags.
;
; Registers Preserved:
;
; Calls: myAlloc
;	 LoadLibrary
;	 HowLongIsIt
;	 lstrcpy
;	 lstrcat
;	 GetProcAddress
;
; History:
;  Fri 16-Jan-1987 10:14:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

GetLog	proc	near
        mov     ax,DriverAtom           ;Get logical driver name atom
        mov     di,[hLDevHead]          ;Get head of logical device list

GetLog10:
        mov     cx,di                   ;Save logical device handle
        jcxz    GetLog20                ;Device was not found, try loading it

        LMHtoP  di                      ;--> Logical Device Block address
        cmp     ax,LDevAtom[di]         ;Is this the device we want?
        mov     di,hNextLogDev[di]      ;  (get handle to next logical device)
        jnz     GetLog10                ;  No, try the next logical device
        ret                             ;Return handle to caller (in cx)



;       Try to load the specified device.
;
;       If an error occurs, then an error return will be performed.  Allocated
;       space will be freed by the higher level routines when they free the
;       space that they allocated.

GetLog20:
        mov     ax,SIZE LDeviceBlock    ;Allocate space for the thunks
        call    myAlloc                 ;  and all that other stuff
        mov     AChain.AChLDev,ax
        jz      GetLog30                ;Allocation failed, return with error

;       The driver wasn't found by the name passed.  Tag the name with
;       the .drv extension and try to load it.  The string will be pushed
;       onto the stack.  Word alignment will be maintained since its
;       an absolute nessecity of the windows environment.

        les     di,lpDriverName         ;es:di --> Driver Name
        call    HowLongIsIt
        add     cx,5                    ;Add length of .drv, and null
        and     cl,0FEh                 ;Round to a word (there are two nulls
                                        ;  so we can truncate the count)
        mov     di,sp                   ;Save old stack pointer
        sub     sp,cx                   ;Get the room for the string
        mov     si,sp                   ;Set pointer to the string

        farPtr  Ptr1,ss,si
        farPtr  Ptr2,es,<OFF_lpDriverName>
        cCall   lstrcpy,<Ptr1,Ptr2>

        mov     cx,dataOFFSET extension
        farPtr  Ptr2,ds,cx
        cCall   lstrcat,<Ptr1,Ptr2>

	cCall	CreateDC_lpfnLoadLibrary,<Ptr1>
        mov     sp,di                   ;Remove file name from stack
        cmp     ax,32                   ;Was module loaded?
        jnc     GetLog40                ;  Yes

GetLog30:
        xor     cx,cx                   ;Show error
        ret



;       The load of the device was successful.  Now the entry
;       points must be imported for the driver just loaded.

; when getting the proc vectors, we used to get newer vectors only if
; they were needed.  to save space, we now get them ALL here.
; if the function is not available, the we store the NULL we get
; back and nothing bad happens (it USED to RIP long ago).
;  Thursday 27-October-1988 13:27   -by-   Ron Gery [rong]

GetLog40:
        mov     AChain.ModHandle,ax     ;Save the module handle returned

        mov     di,AChain.AChLDev       ;Get handle to Logical Device Block
	LMHtoP	di			; DI --> logical device block
        mov     si,1			;first fuction vector
	.errnz	OEMBitBlt
	
	mov	cx,(RealOEMRealizeO - OEMBitBlt)/4  ; number of vectors

get_function_vectors:

	farPtr	ptr1,0,si	       ;dx:si = index of procedure

	push	cx			;Save loop count over the call
	ehh	equ AChain.modHandle
	cCall	CreateDC_lpfnGetProcAddress,<ehh,ptr1>
	pop	cx

	smov	es,ds

        stosw                           ;Save address of thunks
        xchg    ax,dx
        stosw

	inc	si			; move to next function
        loop	get_function_vectors	; there are more to do.

	ehh	equ AChain.modHandle
	cCall	GetProcAddress,<ehh,0,10>
	smov	es,ds
	stosw
	xchg	ax,dx
	stosw
	.errnz	RealOEMRealizeO - OEMBitmapBits - 4
	.errnz	DevDCRefCnt - RealOEMRealizeO	- 4

;       Now set up the other parameters in the logical device block
; ES:DI ---> DevDCRefCnt


        add     di,LDevAtom-DevDCRefCnt ;--> where logical name atom goes
	.errnz	hPDevBlock-DevDCRefCnt-2;This is zero
	.errnz	LDevAtom-hPDevBlock-2	;This is what we're after
        mov     ax,DriverAtom           ;Save the logical name Atom
        stosw

        mov     ax,AChain.Modhandle     ;Save real module handle
        stosw
	.errnz	hModule-LDevAtom-2

        mov     cx,AChain.AChLDev       ;Get handle to this device block
        mov     ax,cx
        xchg    ax,[hLDevHead]          ;Set new start
        stosw                           ;Set link to next block
	.errnz	hNextLogDev-hModule-2

	xor	ax,ax
	stosw				; start out with no physical palette
	.errnz	hPhysPalette-hNextLogDev-2

	stosw				; init realization ID count to 0
	.errnz	RealTime-hPhysPalette-2

	mov	ax,SYSPAL_STATIC
	stosw				; start palette with static colors
	.errnz	fPaletteUse-RealTime-2
        ret                             ;Return hLDevice in cx
GetLog	endp

page

;--------------------------Public-Routine-------------------------------;
; GetPhys
;
; The handle to the Physical Device Block for the Physical Atom
; is returned to the caller, based on the dpDCManage flags.
;
; If there is no match found for the Physical Atom, then a new
; PDevice will be created and initialized.
;
; If a match is found for the Physical Atom, the action taken will
; depend upon the the dpDCManage field in the GDIInfo for the device.
; Remembering that a driver isn't called to disable until all
; physical and memory DCs have been deleted, the actions taken
; will be as follows:
;
; dpDCManage	  Action
;
;    000	  For each Device/Filename pair (DFNP), multiple
;		  DCs will share the same PDevice.  A PDevice can be
;		  reused (i.e. if the phyical DC count is zero, a DC
;		  can still be created using it).
;
;    001	  Each attempt to create a DC will cause a new PDevice
;		  to be allocated.  A PDevice cannot be reused.
;
;    010	  Only one DC per DFPN can exist.  A PDevice cannot
;		  be reused.
;
;    100	  All DCs will share the same PDevice.	A PDevice
;		  can be reused.
;
;    110	  Only one DC can exist.  A PDevice cannot be reused.
;
; Entry: CX = handle to logical device block.
;
; Returns:  DI = hPDeviceBlock
;	    SI = hLDevice
;	    ZF = 0
;
; Error Returns: ZF = 1
;
; Registers Destroyed: AX, BX, CX, DX, ES, flags.
;
; Registers Preserved:
;
; Calls: GetPhys300
;	 SearchEnv
;	 GetPhys200
;	 GlobalAlloc
;	 FreeLibrary
;	 GetSpoolTempDrive
;	 GetTempFileName
;	 CreateMetaFile
;	 DeleteMetaStuff
;
; History:
;  Fri 16-Jan-1987 10:14:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

GetPhys proc	near

        mov     si,cx                   ;Save handle to logical device block
        mov     ax,DeviceAtom           ;Set physical device name to match
        mov     cx,FileNameAtom         ;Set DOS filename to match

        LMHtoP  di,si                   ;--> Logical Device Block
        mov     di,hPDevBlock[di]       ;Get handle of first physical device
        or      di,di                   ;Any physical devices?
        jz      GetPhys30               ;  No, must set one up


;       At least one physical device exists.  Check the DC Management
;       flags in the GDIInfo to see if the device/filenames are to be
;       ignored when matching.  Also check to see if seperate PDevices
;       are required.

        LMHtoP  bx,di                   ;--> first physical device block
        mov     dl,byte ptr PhysGDIInfo.dpDCManage[bx]
        test    dl,DC_SPDevice          ;Seperate PDevices required?
        jnz     GetPhys30               ;  Yes, create one
        test    dl,DC_IgnoreDFNP        ;Ignore DFNPs?
        jz      GetPhys20               ;  No, they are significant
        test    dl,DC_1PDevice          ;Multiple DCs allowed?
        jnz     GetPhys15               ;  No, error



;       A PDevice was found which can be used.  Set up the clip
;       regions for the DC and return to the caller.  Note that
;       since there was a PDevice, we don't need to worry about
;       unloading the module.
;
;       Currently:      (di) = hPDeviceBlock
;                       (si) = hLDevice
;                       bx --> PDeviceBlock

GetPhys10:
        call    GetPhys300              ;Set up the clip regions and
        ret                             ;'Z' set or cleared




;       This looks like an error exit to me!  Since we can only get here
;       if the device was previously loaded for another DC, we don't have
;       to worry about unloading it!

GetPhys15:
        xor     cx,cx                   ;Return error
        ret



;       Walk the chain of physical device blocks looking for a match.

GetPhys20:
        LMHtoP  bx,di                   ;Get Physical Device Block address
        cmp     ax,PDevAtom[bx]         ;Is this the device we want?
        jnz     GetPhys25               ;  No, try the next physical device
        cmp     cx,PDOSAtom[bx]         ;Is the file name the same?
        jne     GetPhys25               ;  No, try the next physical device


;       Have a match.  Check to see if it can be used.

        test    byte ptr PhysGDIInfo.dpDCManage[bx],DC_1PDevice
        jz      GetPhys10               ;Multiple DCs allowed
        jmp     GetPhys15               ;Multiple DCs not allowed, error

GetPhys25:
        mov     di,hNextPhysDev[bx]     ;Get handle to next physical device
        or      di,di                   ;Any more physical devices?
        jnz     GetPhys20               ;  Yes, check them out
                                        ;  No.  Device was not found





;       No match found.  Allocate space for the Physical Device Block
;       and initialize it.
;
;       Currently:      (si) = hLDevice


GetPhys30:
        mov     ax,SIZE PDeviceBlock    ;Get space for a physical block
        call    myAlloc
        mov     AChain.ACPBlock,ax      ;Save handle here
        jnz     GetPhys35               ;Allocation succeeded
        jmp     GetPhys70               ;Allocation failed

GetPhys35:
        mov     bx,ax                   ;Set a unique number for this PDevice
        LMHtoP  bx
        mov     ax,word ptr [ObjectCount]
        mov     word ptr PDevCount[bx],ax
        mov     ax,word ptr [ObjectCount+2]
        mov     word ptr PDevCount+2[bx],ax
        add     word ptr [ObjectCount],2  ;Incr the system wide unique number
        adc     word ptr [ObjectCount+2],0


ifdef SEARCHENVTABLE
;
;   Don't do this... it breaks the driver if the user changes the printer
;   driver attached to the port in Control Panel.  It is acceptable to
;   skip this step because the driver will call GetEnvironment() if lpStuff
;   is NULL.  But if the information is wrong, the driver will wish to
;   replace it via SetEnvironment().
;
;   craigc 8-29-89

;       If the caller is passing in his own data to the driver, then
;       pass it on.  If he isn't passing data, then pass any data found
;       in the environment table.  If there isn't and data in the table,
;       then just pass a null pointer.


GetPhys40:
        mov     bx,OFF_lpStuff          ;If user is passing in his own stuff
        or      bx,SEG_lpStuff          ;  then don't search environment table
        jnz     GetPhys60               ;Don't search table

        mov     ax,EnvironAtom          ;Get atom to match
        or      ax,ax                   ;Skip search if atom is null
        jz      GetPhys60

GetPhys50:
        call    SearchEnv               ;Search for an entry
        jnz     GetPhys60               ;No entry found.
        mov     di,hEnvStuff[bx]        ;Get handle to device specific stuff
        GDIGLOBALLOCK   di              ;Lock down the environemnt data

;       lpStuff will be written over regardless of the success or failure
;       of the lock since if the lock failed, it will return zero which is
;       what lpStuff was to begin with.

        mov     SEG_lpStuff,dx          ;Save segment of device specific stuff
        mov     OFF_lpStuff,ax          ;Save offset  of device specific stuff
        jcxz    GetPhys60               ;Unsuccessful lock.
        mov     AChain.hStuff,di        ;Save handle to stuff

endif ; SEARCHENVTABLE

;       Currently:      (si) = hLDevice

GetPhys60:
        LockDataSegment                 ;Lock the GDI data segment into place
        mov     di,AChain.ACPBlock      ;Set hPDeviceBlock
        LLock   di                      ;Lock down the GDIInfo
        LMHtoP  ax,di                   ;set dx:ax --> GDIInfo
        mov     dx,ds
	.errnz	PhysGDIInfo
	mov	cx,1			;Inquire the GDIInfo from device
	call	GetPhys200
	push	ax			;save return value from OEMEnable
	LMHtoP	ax, di
	push	ds			;pass far ptr to GDIINFO structure to
	push	ax			;CheckSpotSize()
;	cCall	PatchMapModeParams, <ds,ax> ;patch up mapping mode specific values
	cCall	CheckSpotSize
	pop	ax 
        LUnlock di
        UnlockDataSegment

	or	ax,ax
	jz	GetPhys70

; depending on the version number, GDIInfo can have different sizes

	LMHtoP	bx,di
	cmp	[bx].PhysGDIInfo.dpVersion,0300h
	jl	version1_info

	cmp	ax,SIZE GDIINFO
	jb	GetPhys70		; don't allow anything smaller
	jmps	legit_info_block	; but bigger is expandable to future

version1_info:
        cmp	ax,dpNumPalReg		;Correct #bytes returned?
        jnz     GetPhys70               ;  No, error

;;        			END OF DELETIONS
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

;       Allocate space for the OEM's PDevice from the Global heap.
;       Also store a copy of the handle in the Physical Device Block
;       so that the enable code can reach in there for an enable
;       regardless of whether the first create was for a memory DC
;       or not.
;
;       If this is the PDevice for the display driver, then allocate
;       it as a fixed global object instead of a movable global object.

legit_info_block:
	xor	ax,ax
        LMHtoP  bx,di                   ;Get PDevice size
        farptr  ptr1,ax,PhysGDIInfo.dpDEVICEsize[bx]

ifndef PMODE
	mov	cx,GMEM_SHARE+GMEM_MOVEABLE+GMEM_NOT_BANKED
        test    byte ptr PhysGDIInfo.dpDCManage[bx],DC_SPDevice
        jz      BelowLine
endif
	mov	cx,GMEM_SHARE+GMEM_MOVEABLE	  ; allocate above the line

BelowLine:
        mov     dx,[DisplayAtom]
        cmp     dx,DriverAtom           ;Is this the display driver?
        jne     GetPhys65               ;  No, movable object
	mov	cx,GMEM_SHARE+GMEM_FIXED ; Yes, fixed object
        mov     dx,AChain.ACDC          ;Save for passing out with
        mov     [hScreenDC],dx          ;  CreateCompatibleDC((HDC)0)

GetPhys65:
        cCall   GlobalAlloc,<cx,ptr1>
        mov     AChain.ACData,ax        ;Save allocated handle
        LMHtoP  bx,di
        mov     hPDevData[bx],ax        ;Save handle to OEM data
        or      ax,ax
        jnz     GetPhys100              ;Successful allocation



;       The logical device might have to be unloaded before the error
;       return can be made.  All space allocated for the physical device
;       block will be freed by the higher level routines when they
;       free the space that they allocated.
;
;       If module was loaded via the current create call, then unload it.
;       and unlink it from the cahin of loaded devices.


GetPhys70:
        mov     cx,AChain.ModHandle     ;Get module handle
        jcxz    GetPhys80               ;Wasn't loaded this time
        mov     bx,[hLDevHead]          ;Unlink the driver from the chain
        LMHtoP  bx
        mov     ax,hNextLogDev[bx]
        mov     [hLDevHead],ax
	cCall	CreateDC_lpfnFreeLibrary,<cx>	      ;Free the module

GetPhys80:
        xor     ax,ax                   ;Set 'Z' to show error
        ret





;       Set up the initial clipping regions for the DC being created.


GetPhys100:
        call    GetPhys300
        jz      GetPhys70



;       Check to see if the device requires banding support, and if
;       it does, create a metafile for it.
;
;       Currently:      (di) = hPDeviceBlock
;                       (si) = hLDevice

GetPhys130:
        LMHtoP  bx,di                   ;--> PDeviceBlock
        test    PhysGDIInfo.dpRaster[bx],RC_BANDING
        jz      GetPhys140              ;Not a banding device
        cmp     DCType,Create4IC        ;Creating an info context?
        je      GetPhys140              ;  Yes, don't create metafile stuff

        push    di                      ;Save hPDeviceBlock
        push    si                      ;Save hLDevice

        regptr  lpPrefix,ds,si
        regptr  lpMetaFile,ss,di

        cCall   GetSpoolTempDrive
        xor     cx,cx
        lea     si,metaPrefix
        lea     di,tempFile

        cCall   GetTempFileName,<ax,lpPrefix,cx,lpMetaFile>
        cCall   CreateMetaFile,<lpMetaFile>

        mov     AChain.hMF,ax           ;Save metafile handle
        pop     si                      ;Restore hLDevice
        pop     di                      ;Restore hPDeviceBlock
        or      ax,ax                   ;Success?
        jz      GetPhys70               ;  No, error, abort, help!



;       Now enable the device with the allocated PDevice and parameters,
;
;       Currently:      (di) = hPDeviceBlock
;                       (si) = hLDevice

GetPhys140:
        LMHtoP  bx,di                   ;--> physical device block

stuff   equ     hPDevData[bx]           ;Handle to OEM data
        GDIGLOBALLOCK   stuff           ;Lock handle to OEM data
        jcxz    GetPhys150              ;Lock failed, error
        xor     cx,cx                   ;Set function as enable
;       LockDataSegment
        call    GetPhys200              ;Call the OEM
;       UnlockDataSegment
        push    ax                      ;Save return code

; once the hardware is actually enabled, we can initialize the
; palette we are maintaining for that device

	cCall	InitDevicePalette	; init palette for device

        LMHtoP  bx,di                   ;Unlock the OEM data

	cmp	DeviceFontVersion,0	;Has this been set before?
	jnz	short no_big_font	;Yes, don't ever set it again.
	mov	DeviceFontVersion,0200h	;assume BigFonts not to be supported
	test	[bx].dpRaster,RC_BIGFONT;Can the display driver support BigFonts?
	jz	no_big_font		;no.
	mov	DeviceFontVersion,0300h	;Yes, BigFonts are to be supported
no_big_font:

        GDIGLOBALUNLOCK stuff
        pop     ax                      ;Get back error code
        or      ax,ax                   ;Success?
        jnz     GetPhys160              ;  Yes, go set up the PDeviceBlock



;       The enable failed, clean up whatever mess was created, which
;       by now is real big!
;
;       If a metafile was created, it must be disposed of.  After that,
;       just follow the other error chain of events.


GetPhys150:
        call    DeleteMetaStuff         ;Delete any metafile stuff
        jmp     GetPhys70               ;Do whatever else is needed





;       The physical device block is now ready to be set up.  No more
;       memory allocations should take place after this, thus making
;       the enable the last operation that happens.
;
;       Since the memory was zeroed when allocated, only those fileds
;       which aren't zero will be set up (of course!).
;
;       Currently:      (di) = hPDeviceBlock
;                       (si) = hLDevice

GetPhys160:
        mov     dx,di                   ;Save hPDeviceBlock for returning
        mov     ax,ds
        mov     es,ax
        cld

        LMHtoP  bx,si                   ;bx --> logical device block
        mov     ax,di                   ;Save hPDeviceBlock
        LMHtoP  di                      ;di --> physical device block

        xchg    hPDevBlock[bx],ax       ;Make this first physical device
        mov     hNextPhysDev[di],ax     ;Store the handle

        add     di,PDevAtom             ;--> device name atom
        mov     ax,DeviceAtom           ;Set device name atom
        stosw

        mov     ax,FileNameAtom         ;Set DOS file name atom
        stosw
	.errnz	PDOSAtom-PDevAtom-2

;       mov     ax,AChain.ACData        ;Store handle to PDevice area
;       stosw                           ;  (was done when allocated)
;	.errnz	hPDevData-PDOSAtom-2

        mov     di,dx                   ;Get back hPDeviceBlock

GetPhys170:
        or      si,si                   ;Clear 'Z' to show success
        ret
GetPhys endp

page

;--------------------------Public-Routine-------------------------------;
; GetPhys200
;
; The physical device's enable routine is called with the given
; parameters.  The data segment will be locked before the call
; is made.
;
; Entry: CX = function request
;         SI = hLDevice
;         DX:AX = ptr1
;
; Returns:  SI = hLDevice
;
; Error Returns:
;
; Registers Destroyed:	AX, BX, DX, ES.
;
; Registers Preserved:
;
; Calls: OEMEnable
;
; History:
;  Fri 16-Jan-1987 10:14:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

GetPhys200  proc    near
        mov     ch,DCType               ;Flag as an IC inquire/enable if so
        and     ch,Create4IC
	LMHtoP	bx,si			;BX => logical device.

	farPtr	ptr1,dx,ax
	cCall	OEMEnable[bx],<ptr1,cx,lpDeviceName,lpDOSFileName,lpStuff>,no
        ret
GetPhys200  endp
page

;--------------------------Public-Routine-------------------------------;
; GetPhys300
;
; Create the initial clipping regions for the device.  Also set up the
; BitsPixel and Planes values to be stored in the Display Context.
;
; Entry: DI = hPDeviceBlock
;         SI = hLDevice
;         BX => Physical Device Block
;
; Returns:  DI = hPDeviceBlock
;            SI = hLDevice
;            AChain.VRgn = visible region handle or 0.
;            ZF = 0
;
; Error Returns: ZF = 1
;
; Registers Destroyed: AX, BX, CX, DX, ES, flags.
;
; Registers Preserved:
;
; Calls: CreateRectRgn
;
; History:
;  Fri 16-Jan-1987 10:14:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

GetPhys300  proc    near
        mov     ax,0101h                ;Set for a monochrome bitmap (1,1)
        xor     cx,cx
        xor     dx,dx
        test    DCType,Create4Mem       ;Memory Bitmap?
	.errnz	Create4Mem-00000001b
        jnz     GetPhys310              ;  Yes, null clip region

        mov     al,byte ptr PhysGDIInfo.dpPlanes[bx]
        mov     ah,byte ptr PhysGDIInfo.dpBitsPixel[bx]
	.errnz	dcBitsPixel-dcPlanes-1

        cmp     DCType,Create4IC        ;Create for an IC?
        je      GetPhys310              ;  Yes, null clip region
        mov     cx,PhysGDIInfo.dpHorzRes[bx]
        mov     dx,PhysGDIInfo.dpVertRes[bx]

GetPhys310:
        mov     BitsPixel,ax            ;Save BitsPixel and Planes
        xor     bx,bx                   ;Set origin to (0,0)
        cCall   CreateRectRgn,<bx,bx,cx,dx>

        mov     bx,ax                   ; mark object private
        LMHtoP  bx
        or      [bx].ilObjType,ObjPrivate

        ifdef   DEBUG
        mov     [bx].ilObjTask,0        ; RAO regions are owned with the DC
        endif;  DEBUG

        mov     AChain.VRgn,ax          ;Save handle in allocated chain
	or	ax,ax			; set ZF=1 if failed
        ret
GetPhys300  endp
page

;--------------------------Public-Routine-------------------------------;
; DeleteMetaStuff
;
; If any metafile stuff was allocated for this device, then it is
; deleted.
;
; Entry: AChain.hMF <> 0 if metafile allocated.
;
; Returns:  None
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, CX, DX, ES
;
; Registers Preserved:
;
; Calls: CloseMetaFile
;         DeleteBandingMetaFile
;
; History:
;  Fri 16-Jan-1987 10:14:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

DeleteMetaStuff proc	near
        mov     cx,AChain.hMF           ;If no metafile stuff
        jcxz    DeleteMetaStuff1        ;  skip the deleted

stuff   equ     AChain.hMF
        defw    stuff
        cCall   CloseMetaFile,<stuff>   ;Delete internal stuff

        cCall   DeleteBandingMetaFile,<ax>     ;Delete internal stuff

DeleteMetaStuff1:
        ret
DeleteMetaStuff endp
page

;--------------------------Public-Routine-------------------------------;
; MyAddAtom
;
; My AddAtom Routine.
;
; Entry: None.
;
; Returns: None.
;
; Error Returns: None.
;
; Registers Destroyed: AX
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Fri 16-Jan-1987 10:14:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

MyAddAtom   proc    near
        pop     ax                      ;Get return segment
        push    cs                      ;Set segment of return
        push    ax                      ;Set offset of return
	jmp	GDIAddAtom		   ;Go add atom
MyAddAtom   endp

;--------------------------Public-Routine-------------------------------;
; MyDeleteAtom
;
; My DeleteAtom Routine.
;
; Entry: None.
;
; Returns: None.
;
; Error Returns: None.
;
; Registers Destroyed: AX
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Fri 16-Jan-1987 10:14:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

MyDeleteAtom	proc	near
        pop     ax                      ;Get return segment
        push    cs                      ;Set segment of return
        push    ax                      ;Set offset of return
	jmp	GDIDeleteAtom		   ;Go delete atom
MyDeleteAtom	endp
page

;--------------------------Public-Routine-------------------------------;
; RetAChain
;
; Return Allocated Chain.
; The handles that have been allocated are returned to the free
; space pool.  It is assumed that lower level routines unlocked
; any handle that they locked, prior to returning.
;
; The Logical and Physical atoms are also returned.
;
; This is a continuation of the CreateDC routine
;
; Entry: AChain set up.
;
; Returns: SI = 0
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, CX, DX, DI, ES, flags.
;
; Registers Preserved: None.
;
; Calls: GlobalFree
;
; History:
;  Fri 16-Jan-1987 10:14:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

RetAChain   proc    near
        lea     si,AChain               ;--> start of the allocation chain
	mov	di,ACLocalFree		;Set max number of handles
        call    FreeHandles             ;Free up the local handles
        mov     cx,AChain.ACData        ;Get handle to the OEM PDevice data
        jcxz    RetAChain1              ;Wasn't allocated
        cCall   GlobalFree,<cx>         ;Was allocated, free it

RetAChain1:
;       jmp     RetAtoms
        errn$   RetAtoms
RetAChain   endp

page

;--------------------------Public-Routine-------------------------------;
; RetAtoms
;
; Return All Atoms.
; The atoms we allocated for the Display Context are deleted.
;
; Entry: None.
;
; Returns: AX = 0
;           SI = 0
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, CX, DX, DI, ES, flags.
;
; Registers Preserved: None.
;
; Calls: MyDeleteAtom
;
; History:
;  Fri 16-Jan-1987 10:14:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

RetAtoms    proc    near
	cCall	MyDeleteAtom,<DriverAtom>   ; delete allocated atoms.
        cCall   MyDeleteAtom,<DeviceAtom>
        cCall   MyDeleteAtom,<FileNameAtom>
	xor	ax,ax			    ; return zero.
        jmp     CreateDCExit
RetAtoms    endp

page

;--------------------------Public-Routine-------------------------------;
; FreeHandles
;
; Free the given local handles.
;
; Entry: SI = offset of first handle on stack.
;         DI = maximun number of handles.
;
; Returns:  DI = 0
;            DF = 0
;
; Error Returns: None.
;
; Registers Destroyed: AX, BX, CX, DX, SI, ES, flags.
;
; Registers Preserved: None.
;
; Calls: FreeObject
;
; History:
;  Fri 16-Jan-1987 10:14:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

FreeHandles     proc    near

        cld

FreeHandles1:
        lods    word ptr ss:[si]        ;Get next handle
        or      ax,ax                   ;Is this a handle?
        jz      FreeHandles2            ;  No
	cCall	FreeObject,<ax> 	 ;  Yes, free the handle

FreeHandles2:
        dec     di                      ;Any more entries to check?
        jnz     FreeHandles1            ;  Yes
        ret

FreeHandles     endp
page

;--------------------------Public-Routine-------------------------------;
; myAlloc
;
; Allocates AX bytes of locak, movable, non-swapable, zero initialized
; storage.  The storage is not locked when allocated.
;
; Entry: AX = bytes of local storage to allocate.
;
; Returns: AX = handle to storage
;           ZF = 0
;
; Error Returns: AX = 0
;        	 ZF = 1
;
; Registers Destroyed: BX, CX, DX, DI, SI, ES, flags.
;
; Registers Preserved: None.
;
; Calls: LocalAlloc
;
; History:
;  Fri 16-Jan-1987 10:14:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

myAlloc proc    near
	cCall	LocalAlloc,<LMEM_MOVEABLE+LMEM_ZEROINIT,ax>
        or      ax,ax                   ;Set 'Z' if error
        ret

MyAlloc endp
page

cProc	CheckSpotSize, <NEAR, PUBLIC>
	parmD	lpGDIINFO
cBegin
	assumes ds, Data
	mov	bx, lpGDIINFO.off	;DS:BX-->PDeviceBlock
	lea	bx, [bx].PhysGDIINFO.dpSpotSizeX
	mov	ax, [bx]		;check if a spot size was already
	or	ax, [bx][2]		;provided by the device.
	or	ax, [bx][4]
	or	ax, [bx][6]
	jnz	CSSExit 		;have spot size
	mov	[bx], SQRT2DIV2 	;need to supply default spot size
	mov	[bx][4], SQRT2DIV2
CSSExit:
cEnd

if 0
; this routine is being taken out. we tried to make things consistent by 
; patching the DEVCAPS returned by the driver. However, this causes some
; apps (like WingZ, MidiSoft's Studio3 and possibly others) to break. We
; are taking this out.
;
; -amitc- 11/01/91.

cProc	PatchMapModeParams, <NEAR, PUBLIC>, <di>
	parmD	lpGDIINFO
cBegin
	les	bx, lpGDIINFO		;ES:BX-->GDIINFO block from device driver

; Most of the drivers do not return correct value for the various window and
; viewport extents and also the size in mms. GDI patches up these values assuming
; that the lpLogPixelsX,Y and the dpHorzRes/dpVertRez are correct.

; dpHorzSize = dpHorzRes * (254/10) / dpLogPixelsX

	Arg	es:[bx].PhysGDIInfo.dpHorzRes 
	Arg	254
	Arg	es:[bx].PhysGDIInfo.dpLogPixelsX
	cCall	MulDiv			;AX=dpHorzRes * 254 / dpLogPixelsX
	xor	dx,dx			;zero out for division
	mov	cx,10
	div	cx			;AX=dpHorzSize in mm
	mov	es:[bx].PhysGDIInfo.dpHorzSize,ax

; dpVertSize = dpVertRes * (254/10) / dpLogPixelsY

	Arg	es:[bx].PhysGDIInfo.dpVertRes 
	Arg	254
	Arg	es:[bx].PhysGDIInfo.dpLogPixelsY
	cCall	MulDiv			;AX=dpHorzRes * 254 / dpLogPixelsX
	xor	dx,dx			;zero out for division
	mov	cx,10
	div	cx			;AX=dpHorzSize in mm
	mov	es:[bx].PhysGDIInfo.dpVertSize,ax

; patch up the Window and Viewport extents in the various metric mapping 
; modes.

	lea	di, [bx].PhysGDIInfo.dpMLoWin ;ES:DI-->Window Ext Low Metric in X
	mov	cx, es:[bx].PhysGDIInfo.dpLogPixelsY
	mov	bx, es:[bx].PhysGDIInfo.dpLogPixelsX
	mov	ax, 254 		;low metric window extent X
	stosw
	neg	ax			;low metric window extent Y
	stosw
	.errnz	dpMLoVpt-dpMLoWin-4
	mov	ax, bx
	stosw				;low metric viewport extent X
	mov	ax, cx
	stosw				;low metric viewport extent Y
	.errnz	dpMHiWin-dpMLoVpt-4
	mov	ax, 2540		;high metric window extent X
	stosw
	neg	ax			;high metric window extent Y
	stosw
	.errnz	dpMHiVpt-dpMHiWin-4
	mov	ax, bx
	stosw				;high metric viewport extent X
	mov	ax, cx
	stosw				;high metric viewport extent Y
	.errnz	dpELoWin-dpMHiVpt-4
	mov	ax, 100 		;low english window extent X
	stosw
	neg	ax			;low english window extent Y
	stosw
	.errnz	dpELoVpt-dpELoWin-4
	mov	ax, bx
	stosw				;low english viewport extent X
	mov	ax, cx
	stosw				;low english viewport extent Y
	.errnz	dpEHiWin-dpELoVpt-4
	mov	ax, 1000		;high english window extent X
	stosw
	neg	ax			;high english window extent Y
	stosw
	.errnz	dpEHiVpt-dpEHiWin-4
	mov	ax, bx
	stosw				;high english viewport extent X
	mov	ax, cx
	stosw				;high english viewport extent Y
	.errnz	dpTwpWin-dpEHiVpt-4
	mov	ax, 1440		;TWIPS window extent X
	stosw
	neg	ax			;TWIPS window extent Y
	stosw
	.errnz	dpTwpVpt-dpTwpWin-4
	mov	ax, bx
	stosw				;TWIPS viewport extent X
	mov	ax, cx
	stosw				;TWIPS viewport extent Y
cEnd

endif	; if 0

        if      1

        public  CreateCompatExit
        public  CreateDC10
        public  CreateDC15
        public  CreateDC20
        public  CreateDC30
        public  CreateDC40
        public  CreateDC45
        public  CreateDC50
        public  CreateDC60
        public  CreateDC70
        public  CreateDCExit
        public  GetLog
        public  GetLog10
        public  GetLog20
        public  GetLog30
        public  GetLog40
        public  GetPhys
        public  GetPhys10
        public  GetPhys15
        public  GetPhys20
        public  GetPhys25
        public  GetPhys30
	public	GetPhys35

ifdef SEARCHENVTABLE
        public  GetPhys40
	public	GetPhys50
endif

        public  GetPhys60
        public  GetPhys65
        public  GetPhys70
        public  GetPhys80
        public  GetPhys100
        public  GetPhys130
        public  GetPhys140
        public  GetPhys150
        public  GetPhys160
        public  GetPhys170
        public  GetPhys200
        public  GetPhys300
        public  GetPhys310
        public  DeleteMetaStuff
        public  DeleteMetaStuff1
        public  MyAddAtom
        public  MyDeleteAtom
        public  RetAChain
        public  RetAChain1
        public  RetAtoms
        public  FreeHandles1
        public  FreeHandles2

        endif

sEnd    code
end
