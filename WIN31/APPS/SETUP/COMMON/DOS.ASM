;****************************************************************************
;*                                                                          *
;*  WFDOSDIR.ASM -                                                          *
;*                                                                          *
;*      Directory searching primitives                                      *
;*                                                                          *
;****************************************************************************

?PLM=1      ; PASCAL Calling convention is DEFAULT
?WIN=1      ; Windows calling convention
?386=0      ; Use 386 code?

include cmacros.inc
include curdir.inc

; The following structure should be used to access high and low
; words of a DWORD.  This means that "word ptr foo[2]" -> "foo.hi".

LONG    struc
lo      dw      ?
hi      dw      ?
LONG    ends

FARPOINTER      struc
off     dw      ?
sel     dw      ?
FARPOINTER      ends

ifndef SEGNAME
    SEGNAME equ <TEXT>
endif

if ?386
    createSeg _%SEGNAME, CodeSeg, word, use16, CODE
else
    createSeg _%SEGNAME, CodeSeg, word, public, CODE
endif

NOT_SUPPORTED     =  2h      ; Return code from IsDeviceRemote function.
REMOTE            =  3h      ; Return code for remote drive found.
TRUE              =  1h      ; TRUE Definition
FALSE             =  0h      ; False Definition.

EXCLUSIVE      equ   10010010b   ;    Exclusive access.
ACCESS_DENIED  equ   -2          ;    Access denied error code.
OPEN_FAILED    equ   -1          ;    Open failure error code.

;=============================================================================

sBegin DATA

include ioctl.inc

szRootName      db  "A:\",0

VolExtendedFCB  db  0FFh
                db  0, 0, 0, 0, 0
                db  1000b
                db  0
                db  11 dup('?')
                db  5 dup(0)
                db  11 dup('?')
                db  9 dup(0)

DTA             db  64 dup(0)

sEnd   DATA

;=============================================================================

sBegin CodeSeg

assumes CS,CodeSeg
assumes DS,DATA

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  BlockCopy                                                               *
;*                                                                          *
;*--------------------------------------------------------------------------*
cProc BlockCopy <FAR, PUBLIC>, <DS,ES,SI,DI,CX>
  ParmD    lpszSrc
  ParmD    lpszDst
  ParmW    wCount
cBegin
      cld
      lds  si,lpszSrc
      les  di,lpszDst
      mov  cx,wCount
      rep  movsb
cEnd

;*--------------------------------------------------------------------------*
;*
;*  GetSmartDrvVersion - Detects presence of Bambi software (Disk Cache)
;*                       (Smartdrv.EXE ver 4.00 or greater)
;*
;*  Returns AX non-zero if Bambi present (TRUE)
;*          and inserts the version into puSDVer
;*  Returns AX = zero if Bambi not present (FALSE)
;*
;*--------------------------------------------------------------------------*
cProc GetSmartDrvVersion <FAR, PUBLIC>, <BX>
parmW puSDVer
cBegin                
      mov       ax,4a10h
      mov       bx,0h
      push      bp                  ; save bp - need it to address puSDVer
      mov       bp,0h
      int       2fh
      mov       dx, bp              ; save version in case SD4 is installed
      pop       bp                  ; restore bp
      cmp       ax, 0BABEh          ; Is return value BABE
      je        BambiPresent        ; YES, SD4 is installed - Get version.
      xor       ax,ax               ; NO, return FALSE.
      jmp short IBI_Exit            ; Version is not defined.

BambiPresent:
      mov       bx, puSDVer
      mov       word ptr[bx],dx     ; DX contains SD4 version #
                                    ; AX contains BABEh, which is non-zero.
IBI_Exit:      
cEnd  GetSmartDrvVersion

;**************************************************************************
;
; fnCarefullyOpenNewFile();
;
; Function will open a new file for writing. Function will take care to
; open "share aware" so that sharing violations do not occur.
;
;***************************************************************************

cProc fnCarefullyOpenNewFile <FAR, PUBLIC>, <DS,CX>
  ParmD    szFileSpec
  parmB    bMode
cBegin
        lds  dx,szFileSpec
        mov  cl,bMode
        xor  ch,ch
        mov  ah,5bh
        int  21h
        jc   check_exist
        jmp  short finished

check_exist:
        cmp  ax,50h
        je   file_exists
        mov  ax,OPEN_FAILED
        jmp  short finished

file_exists:
        ;
        ; Now, we must be carefull here, since the file exists we had better
        ; see if we can gain exclusive access to the file before we go
        ; about trashing it.
        ;
        lds  dx,szFileSpec
        mov  al,EXCLUSIVE
        mov  ah,3dh
        int  21h
        jnc  finished
        cmp  ax,05
        je   access_denied_dude
        mov  ax,OPEN_FAILED
        jmp  short finished

access_denied_dude:
        mov  ax,ACCESS_DENIED

finished:

cEnd


;*--------------------------------------------------------------------------*
;*                                                                          *
;*  DosGetCanonicalDir() - get canonical directory for the given drive      *
;*  ( Canonical makes sense for joined or substituted drive and is used     *
;*    for detection of jone-d or subst-d drive letters )                    *
;*                                                                          *
;*  EXIT : lpDstNm - full path to original directory                        *
;*         AX == 1 - drive was or subst ot joined                           *
;*--------------------------------------------------------------------------*

cProc DosDosGetCanonicalDir, <FAR, PUBLIC>,<DI,SI,DX,DS,ES>

ParmD lpSrcNm
ParmD lpDstNm

cBegin
            lds     si,lpSrcNm
            les     di,lpDstNm

            mov     ax,6000h
            int     21h
            xor     ax,ax
            jc      FGCExit
            mov     ax,1

FGCExit:
cEnd


;*--------------------------------------------------------------------------*
;*                                                                          *
;*  DosFindFirst() -                                                        *
;*                                                                          *
;*--------------------------------------------------------------------------*

; Get the first directory entry.

cProc DosFindFirst, <FAR, PUBLIC>

ParmD lpDest
ParmD szFileSpec
ParmW attrib

cBegin
            push    ds
            lds     dx,lpDest
            mov     ah,1Ah          ; Set DTA
            int     21h

            mov     cx,attrib       ; Find First File
            lds     dx,szFileSpec   ; Path = szFileSpec
            mov     ah,4Eh
            int     21h
            jc      fferr
            mov     ax,1
            jmp     short ffdone

fferr:
            xor     ax,ax           ; Return zero on error
ffdone:
            pop     ds
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  DosFindNext() -                                                         *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosFindNext, <FAR, PUBLIC>

ParmD lpDest

cBegin
            push    ds
            lds     dx,lpDest
            mov     ah,1Ah          ; Set DTA
            int     21h
            pop     ds

            les     bx,lpDest       ; ES:BX = lpDest
            mov     ah,4Fh          ; Find Next File
            int     21h
            mov     ax,1
            jnc     FNExit          ; Exit if no error
FNErr:
            xor     ax,ax           ; Return FALSE
FNExit:
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  DosMkDir()                                                              *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosMkDir, <FAR, PUBLIC>
ParmD   szDir
cBegin
        lds     dx,szDir
        mov     ah,39h
        int     21h
        jc      mderror
        xor     ax,ax
        jmp     short mdexit

mderror:
        mov     ah,59h
        xor     bx,bx
        int     21h

mdexit:

cEnd

;*-------------------------------------------------------------------------*
;*                                                                         *
;* DosExtError()                                                        *
;*                                                                         *
;*-------------------------------------------------------------------------*
cProc DosExtError, <FAR, PUBLIC>,<BX>
cBegin
        mov     ah,59h
        xor     bx,bx
        int     21h
cEnd


;***************************************************************************
;
; Hmmmmm, are we in virtual mode ?
;
; Returns Bool value. TRUE == Virtual mode.   FALSE == Real Mode.
;
;***************************************************************************

.386P

cProc   Check_VirtualMode <FAR, PUBLIC>
cBegin  Check_VirtualMode

        smsw  ax            ; Get machine status word.
        and   ax,1          ; bit zero indicates real or virtual mode.

cEnd    Check_VirtualMode

.8086

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  DosRename(lpszFrom, lpszTo);                                            *
;*                                                                          *
;*  Rename file From (far pointer to old filename)                          *
;*                To (far pointer to new filename)                          *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosRename, <FAR, PUBLIC>, <DI,DS>
ParmD   lpszFrom
ParmD   lpszTo
cBegin
        lds     dx,lpszFrom
        les     di,lpszTo
        mov     ah,56h
        int     21h
        jc      rnexit
        xor     ax,ax
rnexit:
cEnd


;*--------------------------------------------------------------------------*
;*                                                                          *
;*  DosDelete(szFile);                                                      *
;*                                                                          *
;*  Delete file                                                             *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosDelete, <FAR, PUBLIC>, <DS>
ParmD   szFile
cBegin
        lds     dx,szFile
        mov     ah,41h
        int     21h
        jc      dexit
        xor     ax,ax
dexit:
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  DosSetFileNormal(szFile);                                               *
;*                                                                          *
;*  Set file attributes to Normal (not read-only)                           *
;*                                                                          *
;*  Will return error code if unsucessful                                   *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosSetFileNormal, <FAR, PUBLIC>, <DS>
ParmD   szFile
cBegin
        lds     dx,szFile
        mov     ax,4301h
        mov     cx,0h
        int     21h
        jc      sfnexit
        xor     ax,ax
sfnexit:
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  AddReadOnlyAttribute(szFile);                                           *
;*                                                                          *
;*  Set file attributes to read-only (preserve old attributes)              *
;*                                                                          *
;*  Will return error code if unsucessful                                   *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc AddReadOnlyAttribute, <FAR, PUBLIC>, <DS>
ParmD   szFile
cBegin
        lds     dx,szFile
        mov     ax,4300h
        int     21h
        jc      aroaexit
        or      cx,01h
        lds     dx,szFile
        mov     ax,4301h
        int     21h
        jc      aroaexit
        xor     ax,ax
aroaexit:
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  RemoveReadOnlyAttribute(szFile);                                        *
;*                                                                          *
;*  Remove RO attribute (if set)                                            *
;*                                                                          *
;*  Will return error code if unsucessful                                   *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc RemoveReadOnlyAttribute, <FAR, PUBLIC>, <DS>
ParmD   szFile
cBegin
        lds     dx,szFile
        mov     ax,4300h
        int     21h
        jc      rroaexit
        and     cx,0FEh
        lds     dx,szFile
        mov     ax,4301h
        int     21h
        jc      rroaexit
        xor     ax,ax
rroaexit:
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  IsFileWritable(szFile)                                                  *                                    
;*                                                                          *
;*  This function should only be called if szFile EXISTS.                   *
;*                                                                          *
;*  This function will return FALSE if any attribute other than the archive *
;*  bit is set, denoting that the file should not be written to.            *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc IsFileWritable, <FAR, PUBLIC>, <DS>
ParmD   szFile
cBegin
        lds     dx,szFile
        mov     ax,4300h            ; Get file attributes
        mov     cx,00h
        int     21h
        mov     ax,0h               ; Prepare for FAILURE
        jc      ifroexit            ; Did int 21 fail?
        and     cx,0FFDFh           ; Are other bits than Archive bit set ?
        jnz     ifroexit            ; Yes, then file is !writable, ret FALSE
        mov     ax,1                ; File is writable, return success!
ifroexit:
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  DosExit(ec);                                                            *
;*                                                                          *
;*  Terminate program                                                       *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosExit, <FAR, PUBLIC>
ParmW   ec
cBegin
        mov     al,byte ptr ec
        mov     ah,4Ch
        int     21h
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  GetCurrentDrive() -                                                     *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc GetCurrentDrive, <FAR, PUBLIC>

cBegin
        mov     ah,19h              ; Get Current Drive
        int     21h
        sub     ah,ah               ; Zero out AH
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  int GetCodePage(void)                                                   *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc GetCodePage, <FAR, PUBLIC>

cBegin
        mov     ax,6601h          ; Get Code page call (Dos Ver >= 3.30)
        int     21h               ; Call DOS.
        mov     ax,bx             ; Stick axtive code page in AX.
        jnc     short GCPdone     ; default CP is already in DX so were done.
        mov     ax,-1             ; return error condition if carry set.
                                  ; other wise, return ax,dx pair.
GCPdone:                          

cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  SetCurrentDrive() -                                                     *
;*                                                                          *
;*--------------------------------------------------------------------------*

; Returns the number of drives in AX.

cProc SetCurrentDrive, <FAR, PUBLIC>

ParmW Drive

cBegin
            mov     dx,Drive
            mov     ah,0Eh              ; Set Current Drive
            int     21h
            sub     ah,ah               ; Zero out AH
cEnd

;*--------------------------------------------------------------------------
;*
;*  LONG DosDiskFreeSpace(Drive)
;*
;*  note:
;*      Drive == 0      default
;*      Drive == 1      A
;*      Drive == 2      B
;*--------------------------------------------------------------------------

; Returns the number of bytes free in DX:AX

cProc DosDiskFreeSpace, <FAR, PUBLIC>
ParmW Drive
cBegin
            mov     dx,Drive
            mov     ah,36h              ; Set Current Drive
            int     21h
            cmp     ax, 0ffffh          ; bogus drive?
            je      error
            mul     cx                  ;
            mul     bx
            jmp     short done          ; DX:AX contains free space
error:
            mov     dx, ax              ; return dx:ax = -1L
done:
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  GetCurrentDirectory() -                                                 *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosCwd, <FAR, PUBLIC>, <SI, DI>

ParmD lpDest

cBegin
            push    ds                  ; Preserve DS

            call    GetCurrentDrive
            mov     si,ax               ; SI = Current drive

            les     di,lpDest           ; ES:DI = lpDest
            push    es
            pop     ds                  ; DS:DI = lpDest
            cld
            mov     ax,si               ; AX = Current drive
            inc     al                  ; Convert to logical drive number
            mov     dl,al               ; DL = Logical Drive Number
            add     al,'@'              ; Convert to ASCII drive letter
            stosb
            mov     al,':'
            stosb
            mov     al,'\'              ; Start string with a backslash
            stosb
            mov     byte ptr es:[di],0  ; Null terminate in case of error
            mov     si,di               ; DS:SI = lpDest[1]
            mov     ah,47h              ; Get Current Directory
            int     21h
            jc      CDExit              ; Skip if error
            xor     ax,ax               ; Return FALSE if no error
CDExit:
            pop     ds                  ; Restore DS
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;* BOOL DosIsRemote(int);                                                   *
;*                                                                          *
;* ENTRY:  Word, iPDrive: must be of the form ( logical volume A = 0 )      *
;*               Physical Drive Spec.                          B = 1        *
;*                                                             C = 2        *
;*                                                             ect.         *
;* EXIT: BOOL  returned in AX Remote = Remote                               *
;*                            False  = Local                                *
;*                            not_supported                                 *
;*                                                                          *
;* DESTROYS: AX. (preserves all registers except AX for return value)       *
;*                                                                          *
;* AUTHOR: MC                                                               *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc   DosIsRemote, <FAR, PUBLIC>, <BX,CX,DX,SI,DI,ES,DS>

ParmW   iPDrive                   ; Int Physical drive spec 0 - 25
localV  local_name,     16d       ; Buffer to hold redirected local name.
localV  net_name,      128d       ; Buffer to hold remote device name.
localV  remote_list,    42d       ; Buffer, will be filled with list of
                                  ; redirected local device names.
cBegin

        ; First, we need to make a list of remote devices (logical Volumes)
        ; I have to use DOS call int 21h/5f02h because DOS call int 21h/4409h
        ; is not reliable under DOS versions 4.00 and 4.01. (IBM fuck-up).

        xor     cx,cx
        xor     dx,dx

next_entry:
        mov     bx,cx                 ; CX = redirection list index.
        mov     ax,ss                 ; Load segs for stack vars.
        mov     es,ax
        mov     ds,ax
        mov     ax,5f02h              ; func 5f/02 Get redirection list.
        lea     si,local_name         ; ds:si = local_name
        lea     di,net_name           ; es:di = net_name
        push    cx                    ; save CX
        push    dx                    ; save DX
        int     21h
        pop     dx                    ; restore DX
        pop     cx                    ; restore CX
        jc      check_support         ; error, not supported or end of list.
        cmp     bl,04h                ; Is redirected device a drive ?
        jne     not_a_drive           ; If not, we don't care !

        mov     al,byte ptr ds:[si]   ; Grab volume name.
        sub     al,41h                ; Convert to volume number A=0 ect.
        lea     di,remote_list        ; get a pointer to our remote list.
        add     di,dx                 ; DX is index into list of devices.
        mov     byte ptr es:[di],al   ; save remote device into out list.
        inc     dx                    ; Increment list index pointer.

not_a_drive:
        inc     cx                    ; CX = redirection list index.
        jmp     short next_entry

check_support:
        cmp     ax,12h                ; AX = 12h means end of redir list !
        jne     Game_Over_Man         ; If not then soooo long.
        lea     di,remote_list
        add     di,dx                 ; DX is index into list of devices.
        mov     byte ptr es:[di],0ffh ; Terminate list.

        ;
        ; Is the drive remote ?
        ; See if it matches any entries in list of redirected devices.
        ;

        lea     di,remote_list        ; pointer to list of redirected drives.
        mov     bx,iPDrive            ; Grab the parameter.

next_in_list:
        cmp     byte ptr es:[di],0ffh ; Are we at the end of the redir list ?
        jne     keep_checking
        mov     ax,FALSE              ; Indicate Volume not remote !
        jmp     short IsRemoteDone

keep_checking:
        xor     cx,cx
        mov     cl,byte ptr es:[di]
        cmp     bx,cx
        je      Found_Remote
        inc     di
        jmp     short next_in_list

Game_Over_Man:
        mov     ax,NOT_SUPPORTED      ; Indicate no support in return value.
        jmp     short IsRemoteDone

Found_Remote:
        mov     ax,REMOTE             ; Indicate Volume is remote !

IsRemoteDone:

cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;* unsigned GetBootDrive(void);                                             *
;*                                                                          *
;* Returns Boot drive on success, returns zero (FALSE) on failure.          *
;*                                                                          *
;* ENTRY: None.                                                             *
;* EXIT:  FALSE on failure, Boot drive on success (1=A, 2=B, 3=C ect.)      *
;*                                                                          *
;* DESTROYS: AX, DX                                                         *
;*                                                                          *
;* AUTHOR: MC                                                               *
;*                                                                          *
;*--------------------------------------------------------------------------*
cProc GetBootDrive, <FAR, PUBLIC>
cBegin
        mov  ax,3305h        ; ax = 3305h --> Get boot drive A=1,B=2, ect.
        int  21h             ; Call DOS.
        mov  al,dl           ; Return result in AX.
        xor  ah,ah
cEnd


;*--------------------------------------------------------------------------*
;*                                                                          *
;*  GetRomDrive                                                             *
;*                                                                          *
;*  Assumes that D: is the PS/1 ROM boot drive                              *
;*                                                                          *
;*  RETURNS     if ZF clear, AX = ROM boot drive, else AX = 0               *
;*									    *
;---------------------------------------------------------------------------*
iModelPS1ROM EQU 0f830h                ; PS/1 with ROM drive

GetRomDrive proc near

       mov       ah,0c0h               ; Get model bytes
       stc                             ; Set carry to be safe.
       int       15h
       mov       ax,0
       jc        GRD_Exit              ; Carry set, return no PS/1
       inc       bx
       inc       bx
       mov       ah,es:[bx]
       inc       bx
       mov       al,es:[bx]
       cmp       ax,iModelPS1ROM       ; Q: PS/1 with ROM drive?
       mov       ax,0
       jnz       short GRD_Exit        ;  N: return false
       mov       ax,4                  ;  Y: return D: (drive 4)
GRD_Exit:
       or        ax,ax
       ret
GetRomDrive endp



;*--------------------------------------------------------------------------*
;*                                                                          *
;*  BOOL FAR PASCAL GetROMSysDrv(int iFileType, int *pBootDRV);             *
;*                                                                          *
;*  BootDrv is 1 based(1=A, 2=B, 3=c, 4=d, ...)                             *
;*                                                                          *
;*  iFileType indicates CONFIG.SYS(=1) drive or AUTOEXEC.BAT(=2) drive      *
;*             or system(=0) drive                                          *
;*									    *
;*  RETURNS                                                                 *
;*      FALSE if file not on ROM drive, else TRUE                           *
;*      If file requested is not on boot drive, this returns correct drive  *
;*									    *
;*--------------------------------------------------------------------------*

cProc GetROMSysDrv,<FAR,PUBLIC>,<bx,cx>
ParmW iFileType
ParmW pBootDrv
cBegin
      call    GetRomDrive             ; Q: This PS/1 ROM boot machine?
      jz      SHORT GPD_False         ;   N: return false
      mov     bx,pBootDRV             ;   Y: [BX]= Boot drive
      cmp     ax,[bx]                 ; Q: Boot from ROM?
      jnz     SHORT GPD_False         ;   N: return false
      mov     ax,2300h
      int     15h                     ; CX = PS/1 boot information
      mov     al,ch
      and     al,07Ch                 ; Q: Is A: system drive?
      jz      SHORT GPD_ASYS          ;   Y:
      mov     al,2                    ;   N: C: is system drive
GPD_ASYS:   ; AL = system drive
      xor     ah,ah
      inc     ax                      ; AX = system drive
      mov     bx,pBootDrv             ; [BX]= Boot drive
      cmp     iFileType,1             ; Q: Want CONFIG.SYS locn?
      jz      SHORT GPD_Config        ;   Y:
                                      ; Q: Check if boot is ROM drive?
      jb      SHORT GPD_True          ;   Y: yes, booted from ROM
      test    cl,1                    ;   N: AUTOEXEC Q: On ROM drive?
      jz      SHORT GPD_True          ;       Y: AUTOEXEC is not writable
GPD_SysDrive:
      mov     WORD PTR [bx],ax        ; File is found on SYS drive
GPD_False:
      xor     ax,ax                   ;   not ROM drive
      jmp     SHORT GPD_Exit
GPD_Config:
      test    cl,2                    ; Q: CONFIG.SYS on ROM drive?
      jnz     SHORT GPD_SysDrive      ;   N: CONFIG is on writable SYS drive
GPD_True:
      mov     ax,-1                   ;   Y: File is on ROM drive
GPD_Exit:
cEnd    GetROMSysDrv



;*--------------------------------------------------------------------------*
;*                                                                          *
;* int GetFixedDisks(int foo[26]);                                          *
;*                                                                          *
;* Returns the number of active LOCAL FIXED disk drives in the system AND   *
;* puts their indexes into rgiDrive[].                                      *
;*                                                                          *
;* ENTRY: Pointer to array of 26 integers.                                  *
;*                                                                          *
;* EXIT:  Returns the number of active LOCAL FIXED disk drives in the       *
;*        system puts their indexes into rgiDrive[].                        * 
;*                                                                          *
;* DESTROYS: AX. (preserves all registers except AX for return value)       *
;*                                                                          *
;* AUTHOR: MC                                                               *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc GetFixedDisks, <FAR, PUBLIC>, <BX,SI,DI>

ParmW   rgiDrive
localW  cRealDrives

cBegin
        ; Preserve the current drive setting.
        call    GetCurrentDrive
        mov     di,ax                ; Save original drive.

        xor     si,si                ; SI = iLogDrives = zero
        mov     cRealDrives,si       ; cRealDrives = zero

GDCLoop:
        ; Attempt to set the current drive to SI.
        
        push    si
        call    SetCurrentDrive

        ; Did it actually work?
        ;
        call    GetCurrentDrive
        cmp     ax,si
        jnz     GDC300                ; Nope, skip

        ;
        ; Is the drive remote ?
        ;

        push    si
        call    DosIsRemote
        cmp     ax,REMOTE             ; Is the drive remote ?
        je      GDC300

        ; Here we have found the drive is not Remote or we cannot tell if
        ; the drive is remote so lets find out if
        ; its removable before we add it to the cRealDrives list.
        
        mov     ax,4408h             ; IOCTL is removeable            
        mov     bx,si            
        inc     bx                   ; map from 0=A to 1=A            
        int     21h            
        jnc     ioctl_ok
        
; We have a problem if IOCTL int 21h/4408h is not supported because then
; we have know way of knowing whether or not the machine in question really
; does have a fixed disk connected. Therefore, in this case, we'll give the
; user the benifit of the doubt and say that the drive is local fixed.

        cmp     ax,1                 ; Is this call supported ?
        jnz     GDC300               ; If yes, continue checking drives.
        jmp     short save_drive     ; If now save drive as local-fixed.
        
ioctl_ok:
        
        or      al,al            
        jz      GDC300               ; removeable, skip            

save_drive:                          ; Store the drive number in rgiDrive[]
        mov     ax,rgiDrive
        mov     bx,cRealDrives
        inc     cRealDrives
        shl     bx,1
        add     bx,ax
        mov     word ptr [bx],si

GDC300:
        inc     si
        cmp     si,26                ; Loop through all 26 drives
        jne     GDCLoop

no_chance:
        ; Restore the original current drive.

        push    di                   ; Put pram on stack for call.
        call    SetCurrentDrive      ; Restore original drive.
        mov     ax,cRealDrives       ; Return num local drives in AX.
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;* BOOL DosRemoveable(char);                                                *
;*                                                                          *
;* ENTRY: Word iLDrive - Logical drive spec. A - Z. (case does not matter)  *
;*                                                                          *
;* EXIT:  BOOL Returns TRUE if media is removable. False if Remote or fixed *
;*                                                                          *
;* DESTROYS: AX. (preserves all registers except AX for return value)       *
;*                                                                          *
;* AUTHOR: MC                                                               *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosRemoveable, <FAR, PUBLIC>, <BX>

ParmW   iLDrive                     ; Logical Drive spec A - Z.

cBegin

        mov     bx,iLDrive          ; Grab the parameter.
        or      bx,20h              ; case insensitive.
        sub     bx,'a'              ; map to A=0
        push    bx                  ; Put param on stack for call.
        call    DosIsRemote         ; Find out if logical volume is remote
        cmp     ax,NOT_SUPPORTED    ; Not supported usually means no net, so
        je      ok_for_4408         ; drive should be local.
        or      ax,ax               ; check IsRemote return ?
        jnz     Remote_Or_Fixed     ; False ( 0 ) means local.

        ; Now we have found the volume is local, we can check to
        ; see if it's removable or not.

ok_for_4408:
        mov     ax,4408h            ; IOCTL is removeable
        inc     bx                  ; Map from A=0 to A=1 ...
        int     21h
        jc      Remote_Or_Fixed     ; error, skip
        or      al,al
        jnz     Remote_Or_Fixed     ; NOT removeable
        inc     ax
        jnz     ir_exit

Remote_Or_Fixed:
        xor     ax,ax               ; Return FALSE for remote or removable.

ir_exit:                            ; Finished.

cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  MyReadWriteSector() -                                                   *
;*                                                                          *
;*--------------------------------------------------------------------------*

; Uses INT 13h to read/write an absolute sector.

cProc MyReadWriteSector, <PUBLIC, FAR>, <SI,DI>

ParmD   lpBuffer
ParmW   Function                       ; 02 for Read and 03 for Write
ParmW   Drive
ParmW   Cylinder
ParmW   Head
ParmW   Count

LocalW  wRetryCount 

cBegin
        ; Retry this operation three times.
        mov     wRetryCount,4

MRWS_TryAgain:
        mov     ax,Count                ; AL = Number of sectors
        mov     ah,byte ptr Function    ; AH = Function #
        mov     ch,byte ptr Cylinder    ; CH = Starting Cylinder
        mov     cl,1                    ; CL = Starting Sector

        mov     dx,Drive        ; DL = INT 13h drive designation

        mov     dh,byte ptr Head        ; DH = Head #
        les     bx,lpBuffer             ; ES:BX = Buffer
        int     13h
        
        mov     ax, 1                   ; success

        jnc     MRWS_End_success        ; Problems?
        dec     wRetryCount             ; Yup, retry
        jz      MRWS_End_fail           ; Are we out of retries?

        xor     ah,ah                   ; Nope, reset the disk
        mov     dx,Drive
        int     13h
        jmp     short MRWS_TryAgain
MRWS_End_fail:
        xor     al,al           ; AH contains the error code, if any.
MRWS_End_success:

cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  GetCurrentVolume() -                                                    *
;*                                                                          *
;*--------------------------------------------------------------------------*

; Returns ZERO if successful.

cProc GetCurrentVolume, <FAR, PUBLIC>, <SI, DI>

ParmD lpszVol

cBegin
            push    ds

            ; Set the DTA
            mov     dx,offset DGROUP:DTA
            mov     ah,1Ah              ; Set DTA
            int     21h

            ; Get the current volume name.
            mov     dx,offset DGROUP:VolExtendedFCB
            mov     ah,11h              ; Search for First Entry
            int     21h
            test    al,al
            jnz     GVNoVol

            ; Copy volume name into buffer.
            les     di,lpszVol
            mov     al,'['
            stosb
            cld
            mov     si,offset DGROUP:DTA + 8
            mov     cl,11
GVLoop:
            lodsb
            cmp     al,' '
            jz      GVCont
            stosb
            loop    GVLoop
GVCont:
            mov     al,']'
            stosb

            ; NULL terminate.
            xor     ax,ax
            stosb
GVNoVol:
            pop     ds
cEnd


;*--------------------------------------------------------------------------*
;*                                                                          *
;*  SetCurrentDirectory() -                                                 *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosChDir, <FAR, PUBLIC>

ParmD lpDirName

cBegin
            push    ds                  ; Preserve DS
            lds     dx,lpDirName        ; DS:DX = lpDirName

            mov     bx,dx
            mov     ax,ds:[bx]
            cmp     ah,':'
            jnz     cdnodrive

            ;
            ;       Convert drive letter to drive index
            ;
            or      al,20h
            sub     al,'a'
            xor     ah,ah

            push    dx
            cCall   SetCurrentDrive,<ax>
            pop     dx
cdnodrive:
            mov     ah,3Bh              ; Change Current Directory
            int     21h
            jc      SCDExit             ; Skip on error
            xor     ax,ax               ; Return FALSE if successful
SCDExit:
            pop     ds                  ; Restore DS
cEnd


if 0

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  GetFileAttributes() -                                                   *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc GetFileAttributes, <FAR, PUBLIC>, <DS>

ParmD lpszPath
ParmW wAttributes

cBegin
            lds     dx,lpszPath         ; DS:DI = lpszPath
            mov     ax,4300h            ; Get File Attributes
            int     21h
            jc      GFAError
            mov     wAttributes,cx      ; CX = attribute
            mov     ax,1
            jmps    GFAExit             ; Return attribute

GFAError:   xor     ax,ax               ; Return 0 on error.
            mov     wAttributes,0

GFAExit:
cEnd

endif


;*--------------------------------------------------------------------------*
;*                                                                          *
;*  DosValidDir()                                                           *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosValidDir, <FAR, PUBLIC>, <SI, DI>
ParmD       szDir
LocalV      szCwd, 128
cBegin
    lea     si,szCwd
    cCall   DosCwd,<ss,si>
    push    szDir.sel
    push    szDir.off
    call    DosChDir
    or      ax,ax
    pushf
    cCall   DosChDir,<ss,si>
    ;
    ;   return TRUE if DosChdir returns 0, FALSE otherwise
    ;
    xor     ax,ax                ; don't care about this return val.
    popf
    jnz     vdexit
    inc     ax
vdexit:

cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  DosMemory()                                                             *
;*                                                                          *
;*  RETURNS     ax = Max DOS memory dx = Max XMS                            *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosMemory, <FAR, PUBLIC>, <si>
cBegin
        mov     dx,-1       ; just incase it fails
        mov     ah,08h      ; Get XMS Memory Free
        call    XmsCall     ; call XMS driver, Total memory in DX
        int     12h         ; Total base memory in AX
cEnd


;*--------------------------------------------------------------------------*
;*                                                                          *
;*  ExtendedMemory()                                                        *
;*                                                                          *
;*  find out how much mem is free above 1M                                  *
;*                                                                          *
;*  RETURNS     ax = Extended memory free                                   *
;*                                                                          *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc ExtendedMemory, <FAR, PUBLIC>, <si>
cBegin
        mov     ah, 88h         ; now ask int 15 how much he knows about
        int     15h
cEnd



;*--------------------------------------------------------------------------*
;*                                                                          *
;*  DosVersion()                                                            *
;*                                                                          *
;*  RETURNS     ax = DOS version                                            *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc DosVersion, <FAR, PUBLIC, NODATA>, <si>
cBegin
        mov     ax,3000h
        int     21h
cEnd

if 0

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  Reboot()                                                                *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc Reboot, <FAR, PUBLIC, NODATA>, <>
cBegin
        ;
        ;   disable memory test
        ;
        mov     ax,40h
        mov     ds,ax
        mov     word ptr ds:[72h],1234h
        ;
        ;   jmp FFFF:0000
        ;
        mov     ax,0FFFFh
        push    ax
        xor     ax,ax
        push    ax
        retf
cEnd nogen

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  Reboot2()                                                               *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc Reboot2, <FAR, PUBLIC, NODATA>, <>
cBegin

        int  19h

cEnd nogen

endif
;
;   DosGetEnv
;
;   returns a FAR pointer to the current environment block
;
cProc DosGetEnv,<FAR,PUBLIC>,<si,di>
cBegin
        mov ah,62H
        int 21h                 ; get PSP seg in BX
        mov es,bx
        mov dx,es:[002CH]       ; get environment seg
        mov ax,0                ; DS:AX --> env block
cEnd

;*--------------------------------------------------------------------------*
;*                                                                          *
;*  XmsVersion()                                                            *
;*                                                                          *
;*  RETURNS     AX = (LOWORD) XMS spec version				    *
;*              DX = (HIWORD) driver internal version			    *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc XmsVersion, <FAR, PUBLIC>
        LocalD  xms
cBegin
        mov     ah,0
        call    XmsCall
        mov     dx,bx
cEnd


; BOOL XmsInstalled(void);

cProc XmsInstalled, <FAR, PUBLIC>
cBegin
      mov       ax,4300h
	int	2Fh
	cmp	al,80h
	jne	no_xms
	mov	ax,1
	jmp	short xms_done
no_xms:
      xor	ax,ax
xms_done:
cEnd


;*--------------------------------------------------------------------------*
;*                                                                          *
;*  XmsCall()                                                               *
;*                                                                          *
;*--------------------------------------------------------------------------*

cProc XmsCall, <NEAR, PUBLIC>
        LocalD  xms
cBegin
        mov     cx,ax
        mov     ax,4300h    ; Hello XMS?
        int     2fh
        cmp     al,80h
        mov	  ax,0	    ; don't set the flags
        stc
        jnz     xc_exit
        mov     ax,4310h    ; Get XMS function pointer
        int     2fh
        mov     ax,cx       ; Get XMS function number back
        mov     xms.sel,es
        mov     xms.off,bx
        call    [xms]
        clc

xc_exit:

cEnd

;--------------------------------------------------------------------------
;
;  IsRamDrive() -
;
; Purpose:  Return non-zero if a RAM drive
;
;  wDrive   drive index (0=A, 1=B, ...)
;
;  History: Changed from Absolute Sector Read (INT 25H) to Get Drive
;           Parameter Block (INT 21H, Func. 32H) because it's faster and
;           we don't have to worry about the sector size being larger
;           than the buffer we've allocated.  Clark R. Cyr  20 August 1991
;
;  return   TRUE/FALSE
;
;-------------------------------------------------------------------------
cProc IsRamDrive, <FAR, PUBLIC>, <DX>
    ParmW wDrive
cBegin

    push   ds
    push   bp
    mov    dx, wDrive    ; Zero Based drive
    inc    dx            ; Int 21h, Func 32h expects One Based drive
    mov    ah, 32h       ; Get Drive Parameter Block
    int    21h

    mov    al, ds:[bx+8]
    pop    bp
    pop    ds
    cmp    al, 01h       ; Only 1 FAT table, assume it's a RAM drive
    je     IRDdone       ; Return, AL will equal 1 which is TRUE
    xor    ax, ax        ; Return FALSE.
IRDdone:          

cEnd

;*-------------------------------------------------------------------------
;* unsigned GetDrvInfo(unsigned DrvList[26]);
;*
;* Function returns a word bit field for each CDS in the table. The bit
;* field contains information about the volume identifier.
;*
;* ENTRY: DrvList - Array of 26 int's in which the info will be returned.
;*
;* EXIT: Returns number of CDS's in table (normaly 26).
;*
;*------------------------------------------------------------------------

cProc GetDrvInfo, <FAR,PUBLIC>, <ds,es,di,si,bx,dx>
parmD   DrvList                                   ; Ptr to array of words.
LocalW  CurDirStructLen
LocalW  CDS_Number

cBegin  GetDrvInfo

        mov  CDS_Number,0                          ; Initilize Local.
        mov  ah,30h                                ; Get DOS version.
        int  21h
        cmp  al,5                                  ; Dos 3.X, 4.X and 5.X Only
        ja   No_Can_Do
        mov  CurDirStructLen,curdirlen_3X          ; Initilize Struct Length.
        cmp  al,4                                  ; if DOS 4 update length.
        jb   Ok_To_Begin
        mov  CurDirStructLen,curdirlen_4X

Ok_To_Begin:
        mov  ah,52h                                ; Get ptr to sysinit Vars.
        int  21h
        mov  di,bx
        dec  di
        dec  di

        mov  cl,es:[di.Number_CDS_In_Disk_Table]   ; Save in CX for loop.
        xor  ch,ch
        mov  CDS_Number,cx                         ; Save number of CDS's
        ;
        ; Now, in real mode bx = seg to CDS table. If however were in
        ; pmode, we better trade this seg in for a selector. First let's
        ; see if DPMI services are available.
        ;
        mov  ax,1686h
        int  2fh
        or   ax,ax
        mov  ax,word ptr es:[di.CDS_Table_Ptr.sel] ; AX = CDS Seg.
        jnz  success
        ;
        ; Now, we know we can make int 31h calls.
        ;
        mov  bx,ax                                 ; seg goes in bx for call.
        mov  ax,2h
        int  31h                                   ; DPMI seg to selector.
        jnc  success                               ; Selector returned in AX.
        mov  ax,word ptr es:[di.CDS_Table_Ptr.sel] ; otherwise, use segment.

success:
        mov  es,ax
        mov  di,word ptr es:[di.CDS_Table_Ptr.off]
        mov  cx,CDS_Number                         ; Initilize count for loop.
        lds  si,DrvList

Next_Dir:
        mov  ax,es:[di.CURDIR_FLAGS]
        mov  word ptr ds:[si],ax                   ; Grab Dir flags.
        add  di,CurDirStructLen
        add  si,2
        loop Next_Dir

No_Can_Do:
        mov  ax,CDS_Number

cEnd


sEnd CodeSeg

end
