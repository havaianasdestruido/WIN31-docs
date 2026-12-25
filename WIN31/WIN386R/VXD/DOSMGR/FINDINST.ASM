page	58,132
;******************************************************************************
	title	FINDINST.ASM - VM find instance data
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990, All Rights Reserved
;
;   Title:	FINDINST.ASM - Find DOS Instance Data
;
;   Version:	3.00
;
;   Date:	7/7/88
;
;   Author:	ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REV		   DESCRIPTION
;   --------  ---  -------------------------------------------------------
;   09/30/86  ARR  Original
;   07/07/88  ARR  Rewrite for 3.0
;
;******************************************************************************
.lfcond 				; list false conditionals
.386

;
; For DOS, the instance data falls into several catagories:
;
;   o Instance data IDed by DOS via INT 21 API. This is the instance data
;	support in DOS for the IBM PCLAN Server (DOS "swap" areas).
;
;   o Instance data that didn't need to be instanced for IBM PCLAN Server
;	but which WIN386 does need to instance.
;
;	Primarily this stuff results from the following:
;
;	    Under IBM PCLAN server only the Foreground Task on the
;	    server is allowed to do certain types of operations.
;
;	In other words, "this would need to be instanced, but since we
;	know that only one task on the PCLAN Server is allowed to touch it,
;	we don't have to manage it." This assumption is invalid for
;	WIN386, all of our tasks can do anything.
;
;   o The DOS STACKS= area. (stacks are "per VM" since interrupts are "per VM")
;
;   o Instance data in the DOS RAM BIOS at 70:xxxx
;	This is generally stuff associated with the CON device.
;
;   o Instance data in installable devices and related to the device list
;
;   o Instance data in the SFT list because we know of some programs which
;	do things which require us to do this.
;
BeginDoc
;******************************************************************************
;
; (C) Copyright MICROSOFT Corp. 1986-1990, All rights reserved
;
; THIS INFORMATION IS MICROSOFT CONFIDENTIAL AND MAY NOT BE DISTRIBUTED OR
; COMMUNICATED TO PARTIES WHICH HAVE NOT SIGNED A NON-DISCLOSURE AGREEMENT.
;
; POSESSION OF THIS INFORMATION BY OTHER PARTIES IS A VIOLATION OF THE
; COPYRIGHT AND WILL BE PUNISHED TO THE FULL EXTENT OF THE LAW. THE RIGHTS
; TO THIS INFORMATION ARE NON-TRANSFERABLE.
;
;
;  API TO IDENTIFY DOS INSTANCE DATA
;
;    The DOSMGR device of WIN386 allows the DOS and or OEM BIOS to identify
;	those extra pieces of the DOS and OEM BIOS which need to be instanced.
;	These pieces are identified via the normal WIN386 instance data
;	identification mechanism on INT 2Fh AX=1605.
;
;	    o ANY instance data in the OEM BIOS such as variables associated
;	      with character devices (CON AUX PRN COM? LPT?).
;
;	    o Variables in the DOS DATA AREA at 50h:????
;
;	    o The stacks area set up by the CONFIG.SYS "STACKS =" line.
;
;	    o Data in the DOS which needs to be instanced, but which is not
;	      in one of the DOS "swap" regions identified via DOS INT 21h
;	      call 5D06h
;
;	    o Other pieces of DOS data which need to be instanced (see
;		additional call out information below)
;
;    Typically the API handler is put in the OEM BIOS and it identifies
;	both the BIOS and DOS instance data.
;
;	NOTES:
;
;	    The piece of real mode code MUST IDENTIFY EVERYTHING. It cannot
;	      do some of it and expect the DOSMGR device internal search
;	      to find the rest of it. Use of this API COMPLETELY replaces
;	      the DOSMGR device internal table look up.
;
;	OPERATION:
;
;	    The DOSMGR device contains internal tables for certain versions
;	      of DOS which identify the "extra" DOS/OEM BIOS instance data.
;	      This API allows this internal look up to be overridden.
;
;	    A piece of real mode code must hook INT 2Fh function AX = 1605h
;	      and identify the extra instance data. EXAMPLE OF EXTRA
;	      INSTANCE DATA FOR MICROSOFT MS-DOS VERSION 3.21:
;
;		    ADDR	LEN	COMMENT
;
;		  XXXX:ZZZZ	YYYY	This is the location of the STACKS=
;					stack area. Its location varies as
;					does its size. The identifyer has
;					to understand how to compute the
;					address and size of this area.
;					NOTE THAT THIS AREA MUST INCLUDE
;					BOTH THE HEAP OFF WHICH STACKS ARE
;					ALLOCATED AND THE ALLOCATION VARIABLES
;					ASSOCIATED WITH THE HEAP!
;
;
;		    50h:0000h	   2h	DOS DATA AREA Print screen status
;		    50h:000Eh	  14h	DOS DATA AREA Basic stuff
;		 BIOSEG:0BC8h	   1h	OEM BIOS ALTAH offset
;		 BIOSEG:01A3h	   2h	OEM BIOS Next Entry offset
;		 DOSSEG:0022h	   2h	DOS CONTPOS
;		 DOSSEG:0032h	   4h	DOS BCON
;		 DOSSEG:01A7h	 106h	DOS CARPOS STARTPOS INBUF CONBUF PFLAG
;		 DOSSEG:02AEh	   1h	DOS CHARCO
;
;	      EXAMPLE OF EXTRA INSTANCE DATA FOR MICROSOFT MS-DOS
;	      VERSION 4.00:
;
;		    50h:0000h	   2h	DOS DATA AREA Print screen status
;		    50h:000Eh	  14h	DOS DATA AREA Basic stuff
;		 BIOSEG:00B8h	   8h	OEM BIOS PTRSAV + AUXBUF
;		 BIOSEG:00BCh	   4h	OEM BIOS AUXBUF (AUX device buffer)
;		 BIOSEG:016Ch	   2h	OEM BIOS AUXNUM
;		 BIOSEG:061Bh	   1h	OEM BIOS ALTAH
;		 BIOSEG:061Eh	   1h	OEM BIOS PRINTDEV (PRN device #)
;		 DOSSEG:0022h	   2h	DOS CONTPOS
;		 DOSSEG:0032h	   4h	DOS BCON
;		 DOSSEG:01F9h	 106h	DOS CARPOS STARTPOS INBUF CONBUF PFLAG
;		 DOSSEG:0300h	   1h	DOS CHARCO
;		 DOSSEG:0FF8h	   3h	DOS InterChar, InterCon,
;		 DOSSEG:10C0h	   1h	DOS SCAN_FLAG
;
;		NOTE: DOSSEG = the segment address of DOS. The real mode
;			code must understand how to compute this.
;
;		      BIOSEG = the segment address of the OEM BIOS. On IBM
;			compatible MS-DOS implementations this value = 70h.
;
;
;	    To signal the DOSMGR device that it has performed the associated
;	      instancing the rel mode code must intercept the INT 2FH AX
;	      = 1607h as follows:
;
;
;	      RealMode_INT_2F:
;		      cmp     ax,1607h		  ; Device broadcast?
;		      jne     PassItOn		  ; No
;		      cmp     bx,0015h		  ; DOSMGR call out?
;		      jne     PassItOn		  ; No
;		  ;
;		  ; CX is the DOSMGR call out SUBFUNCTION number. Function
;		  ;   0 is the "Did you instance the OEM DOS/BIOS data"
;		  ;   subfunction. NOTE that CX is the SUBFUNCTION on input,
;		  ;   and the RETURN value on output. A non-zero return
;		  ;   in CX for subfunction 0 indicates that the OEM DOS/BIOS
;		  ;   data has been instanced.
;		  ;
;		      or      cx,cx		  ; Did you instance call?
;		      jne     PassItOn		  ; No
;		      inc     cx		  ; Indicate that we instanced
;						  ;   DOS info.
;		      mov     dx,cs:[Seg_Bios_Devs]; Tell DOSMGR what the CS
;						  ; of devices in the BIOS is.
;		      xor     bx,bx
;		      mov     es,bx		  ; No patch table needed
;		      iret
;
;
;	      IMPORTANT NOTE: This is EXTRA INT 2F AH = 16h handling which
;		must be done IN ADDITION to the instance data identification
;		on 1605h. The 1605h INT 2F just identifies instance data of
;		any and all types. There is no information via 1605 that the
;		instance data being identified is the OEM DOS/BIOS instance
;		data that the DOSMGR cares about. THIS INT 2F tells the
;		DOSMGR device that one of the instance data identifiers has
;		identified the OEM DOS/BIOS instance data which the DOSMGR
;		device is concerned with.
;
;	      The cx return of non-zero indicates that the DOS/OEM BIOS data
;	      has been identified.
;
;	      The dx return is a SEGMENT value which is the SEGMENT of all
;	      of the device headers for devices in the DOS RAM BIOS which are
;	      in the DOS device list. The DOSMGR needs to know this value to
;	      instance installable DOS device drivers properly. Normally this
;	      value is 70H, and returning DX = 0 will cause the DOSMGR device
;	      to use the standard value of 70h (replace the
;	      "mov     dx,cs:[Seg_Bios_Devs]" instruction with an
;	      "xor dx,dx"). This return allows for BIOSs whose segment for
;	      device headers is something other than the standard 70H.
;
;	      Optionally ES:BX -> Patch Table. Setting
;	      ES=BX=0 indicates that there is no Patch Table.
;
;	      The Patch Table identifies the locations of DOS data associated
;	      with the operation of the DOS patches which the DOSMGR applies
;	      to the DOS. The DOSMGR has standard tables for DOS 3.X and
;	      DOS 4.00/01. This table allows the standard tables to be
;	      overridden for a DOS in which the location of these variables
;	      is non-standard. It is a structure of this form:
;
;	      DOS VERSIONS < 5.00
;
;	      DOS_PATCH       struc
;	      DOSVER_Maj      db      ?       ; DOS Major version
;	      DOSVER_Min      db      ?       ; DOS Minor version
;	      DOS_SAVEDS      dw      ?       ; DOS Offset of SAVEDS
;	      DOS_SAVEBX      dw      ?       ; DOS Offset of SAVEBX
;	      DOS_INDOS       dw      ?       ; DOS Offset of INDOS
;	      DOS_USER_ID     dw      ?       ; DOS Offset of USER_ID
;	      DOS_CRITPATCH   dw      ?       ; DOS Offset of CRITPATCH
;	      DOS_PATCH       ends
;
;	      This is the table for DOS versions < 5.00. For DOS versions
;	      >= 5.00, an additional field has been added to the table:
;
;	      DOS VERSIONS >= 5.00
;
;	      DOS_PATCH       struc
;	      DOSVER_Maj      db      ?       ; DOS Major version
;	      DOSVER_Min      db      ?       ; DOS Minor version
;	      DOS_SAVEDS      dw      ?       ; DOS Offset of SAVEDS
;	      DOS_SAVEBX      dw      ?       ; DOS Offset of SAVEBX
;	      DOS_INDOS       dw      ?       ; DOS Offset of INDOS
;	      DOS_USER_ID     dw      ?       ; DOS Offset of USER_ID
;	      DOS_CRITPATCH   dw      ?       ; DOS Offset of CRITPATCH
;	      DOS_UMB_HEAD    dw      ?       ; DOS Offset of UMB_HEAD
;	      DOS_PATCH       ends
;
;	      MAKE SURE the DOSVER_Maj and DOSVER_Min values are set to
;	      the current DOS version the table applies to.
;
;	      IMPORTANT NOTE: EVEN IF DOS PERFORMS ALL OF THE PATCHES ITSELF,
;	      via the AX = 1607h BX = 0015h CX = 0001h int 2Fh, IT
;	      >>> MUST <<< RETURN A PROPER SETTING OF THIS TABLE FOR THE
;	      DOS VERSION. The reason is the DOS_USER_ID (for all DOS versions)
;	      and DOS_UMB_HEAD (if DOS >= 5.00) variables in this structure
;	      are used to set variables inside the DOSMGR which are CRITICAL
;	      for the correct operation of VMs.
;
;	      The standard patch tables are:
;
;		DOS_PATCH3 <3,??,057EH,057CH,02CFH,02EAH,02C3H>
;		DOS_PATCH4 <4,00,05ECH,05EAH,0321H,033EH,0315H>
;
;	      EXAMPLE WITH PATCH TABLE
;
;	      PatchT  DOS_PATCH <04,00,05ECH,05EAH,0321H,033EH,0315H>
;
;	      RealMode_INT_2F:
;		      cmp     ax,1607h		  ; Device broadcast?
;		      jne     PassItOn		  ; No
;		      cmp     bx,0015h		  ; DOSMGR call out?
;		      jne     PassItOn		  ; No
;		  ;
;		  ; CX is the DOSMGR call out SUBFUNCTION number. Function
;		  ;   0 is the "Did you instance the OEM DOS/BIOS data"
;		  ;   subfunction. NOTE that CX is the SUBFUNCTION on input,
;		  ;   and the RETURN value on output. A non-zero return
;		  ;   in CX for subfunction 0 indicates that the OEM DOS/BIOS
;		  ;   data has been instanced.
;		  ;
;		      or      cx,cx		  ; Did you instance call?
;		      jne     PassItOn		  ; No
;		      inc     cx		  ; Indicate that we instanced
;						  ;   DOS info.
;		      mov     dx,cs:[Seg_Bios_Devs]; Tell DOSMGR what the CS
;						  ; of devices in the BIOS is.
;		      push    cs
;		      pop     es
;		      mov     bx,offset PatchT
;		      iret
;
;*****************************************************************************
;
;	      There are several additional call out subfunctions provided
;	      to assist the DOS in overriding several other DOSMGR behaviors.
;
;
;	      **     Set Patches in DOS
;
;		     DOSMGR issues this to "patch" (or at least modify the
;		     behavior of) code inside DOS.
;
;		     ENTRY   mov     AX,1607h
;			     mov     BX,0015h
;			     mov     cx,0001h
;			     mov     dx,BitField
;			     int     2fh
;		       BITFIELD BITS for this and next call
;				WPN_CRITSEC	EQU	0000000000000001B
;					critical section enable.  If accepted,
;					patch address is never returned,
;					critical sections are just enabled.
;				WPN_USERID	EQU	0000000000000010B
;					 Nop setting and checking of user ID
;					 in DISP.ASM, SVRCALL.ASM, HANDLE.ASM
;				WPN_RAWIO	EQU	0000000000000100B
;					 Turn int 3F (raw read) calls on
;					 STDIN to poll loops, in DISK.ASM
;				WPN_TRPSTK	EQU	0000000000001000B
;					 Trap stack fault (in SYSINIT) to
;					 WIN386
;				WPN_INSDSK	EQU	0000000000010000B
;					 BIOS patch to trap "Insert disk N:"
;					 to WIN386
;
;		     EXIT    If operation performed
;			       (ax) = 0B97Ch
;			       (dx) = 0A2ABh
;			       (bx) = Bit field of patches applied
;			     If the AX and DX values are not returned then
;			     DOSMGR has to do his usual version number check
;			     and patch for all of the patches. If the returned
;			     BX has a bit clear which was set int he entry DX,
;			     then that specific patch was not performed and
;			     DOSMGR has to do his usual version number check
;			     and patch for that patch
;
;
;	      **     Remove Patches in DOS
;
;		     DOSMGR issues this call to back out "patches" when it
;		     exits.
;
;		     ENTRY   mov     AX,1607h
;			     mov     BX,0015h
;			     mov     cx,0002h
;			     mov     dx,BitField
;			     int     2fh
;
;		     EXIT    None
;
;
;	      **     Get Size of DOS data structures
;
;		     DOSMGR issues this to find out the sizes of various
;		     DOS structures which it is interested in.
;
;		     ENTRY   mov     AX,1607h
;			     mov     BX,0015h
;			     mov     cx,0003h
;			     mov     dx,BitField
;			     int     2fh
;
;		     BITFIELD BITS: NOTE that only ONE bit should be set.
;				    Setting multiple bits will result in
;				    erroneous returns.
;
;			CDS_Size     EQU     0000000000000001B
;			CDS_SizeBit  EQU     0
;				Return the size of ONE CDS structure
;
;		     EXIT    If operation performed
;			       (ax) = 0B97Ch
;			       (dx) = 0A2ABh
;				 If these values are not returned then DOSMGR
;				 has to use its own internal version bound
;				 values for structure size.
;			       (cx) = size of indicated structure, in bytes
;
;
;	      **     Are Structures already instanced
;
;		     DOSMGR issues this to find out if the AX=1605h INT 2Fh
;		     instance data ID has already identified various
;		     structures which otherwise would have to be specially
;		     instanced.
;
;		     ENTRY   mov     AX,1607h
;			     mov     BX,0015h
;			     mov     cx,0004h
;			     int     2fh
;
;		     EXIT    If operation performed
;			       (ax) = 0B97Ch
;			       (dx) = 0A2ABh
;			       (bx) = bit mask of items instanced
;			     If these values are not returned then DOSMGR
;			     has to ID this instance data via its own
;			     mechanisms.
;
;			     BIT MASK BITS:
;			       I_IDed_CDS_Instance	  equ 0000000000000001B
;						; CDS instance data IDed
;			       I_IDed_SFT_Instance	  equ 0000000000000010B
;						; SFT instance data IDed
;			       I_IDed_DevList_Instance	  equ 0000000000000100B
;						; Dev list instance data IDed
;			       I_IDed_DOSSwap_Instance	  equ 0000000000001000B
;						; DOS Swap instance data IDed
;
;
;	      **     Get Size of a Device Driver
;
;		     DOSMGR issues this to find out the size of a device
;		     driver
;
;		     ENTRY   mov     AX,1607h
;			     mov     BX,0015h
;			     mov     cx,0005h
;			     les     di,Driveraddr  ; (es:di) = driver address
;			     int     2fh
;
;			     NOTE: The Driveraddr is the address in the DOS
;				   device list of the device's device header.
;
;		     EXIT    If operation performed
;				   (ax) = 0B97Ch
;				   (dx) = 0A2ABh
;			       (bx:cx) = size of the driver, in bytes
;				 If these AX and DX values are not returned
;				 then DOSMGR has to ID this instance data via
;				 its own mechanisms.
;
;				 NOTE: If the returned bx:cx value = 0:0 then
;				       this device cannot be sized.
;
;
;==============================================================================
EndDoc

;
; Offset in 50:4 of DOS BIOS single drive byte
;
BIOSSNGDRVBYTE EQU 0500h+0004h

    ;
    ; WIN386 includes
    ;
	INCLUDE VMM.Inc
	INCLUDE opttest.inc
	INCLUDE Mult.Asm
	INCLUDE DMLocal.Inc
	INCLUDE DOSMGR.Inc
	INCLUDE v86mmgr.inc
	INCLUDE Debug.Inc
	INCLUDE finst.Inc
	INCLUDE int2fapi.inc
    ;
    ; DOS includes
    ;
	include 	arena.asm
	include 	sysvar.asm
	include 	devsym.asm
	include 	sf.asm
	include 	curdir.asm
	include 	pdb.asm

;
;   This is an undocumented Int 2Fh API for compatibility with old versions
;   of DOS/WIN386. This is support that was in WIN386 2.X but has been
;   replaced by the AX=1605h INT 2Fh for 3.X.
;
MW3_ReqInstTbl	    EQU     003h	    ; Request for Instance Table ptr

VxD_CODE_SEG

VxD_CODE_ENDS

VxD_ICODE_SEG

Extrn	INIPerVMFiles:byte

VxD_ICODE_ENDS


VxD_DATA_SEG

IFDEF DEBUG
Extrn	DM_D_QFlag:byte
ENDIF
Extrn	DOSMGR_ROMDOSStartPage:dword
Extrn	DOSMGR_ROMDOSnPages:dword
Extrn	DOSMGR_DDB:byte
Extrn	Arena_HeadLin:dword

DOSMGR_RefData equ DOSMGR_DDB.DDB_Reference_Data

ALIGN 4

PerVMFilesTableLinkLin	dd	0
	public PerVMFilesNum
PerVMFilesNum		dd	0
PerVMFilesTableLin	dd	0
PerVMFilesTableSegOff	dd	0


InstHeapHArray	    dd	    MAXHEAPINSTH dup (0)

;
; These three vars are used during New VM creation and as part of various
;   DOSMGR services so they cannot be in the IDATA segment
;
	public	CDS_AddrLin,CDS_Size,OneCDS_Size,Num_CDS,ErrmodeIndosLAddr
	public	SysInitVarsAddr,SFTsize

CDS_AddrLin	    dd	    0	; Linear address inside DOS of the CDS structs
				;  NOTE that this linear address MUST be <
				;	100000h. In other words, this must
				;	be the LOW 1Meg CDS linear address.
OneCDS_Size	    dd	    0	; Size in bytes of ONE CDS
Num_CDS 	    dd	    0	; LASTDRIVE setting
CDS_Size	    dd	    0	; Size, in bytes, of the CDS instance area
				;   starting at CDS_AddrLin
ErrmodeIndosLAddr   dd	    0	; Linear address inside DOS of INDOS and
				;   ErrorMode flag. Points to a WORD.
				;   Low byte is ErrorMode
				;   High byte is Indos
LastBaseDeviceLAddr dd	    0	; Last base device header linear address
LastDeviceLink	    dd	    0	; Last base device original link val
SysInitVarsAddr     dd	    0	; Linear address of SYSI vars
SFTsize 	    dd	    0	; Size in bytes of DOS SFT entries
;
; THESE VARS ARE USED IN PATCH.ASM at run time so cannot be in IDATA
;
	public	Major_DOS_Version
	public	Minor_DOS_Version
	public	DOS_BIOS_OEM
	public	DOS_OEM_Number
	public	DOS_Start_Lin
	public	DOS_Start_Segment
	public	StkTblAdrs
	public	StkTblSeg
	public	SHAREisIN
	public	SFT_AddrLin

SFT_AddrLin		dd	0	; Linear address of first SFT table

DOS_Start_Lin		dd	0
DOS_Start_Segment	dd	0

StkTblAdrs		dd	0	; Stack Table Address
StkTblSeg		dd	0	; Stack Table Address Segment

	public	  INT2fDOSPatchList,INT2fDidDOSPatch
INT2fDOSPatchList	dd	0

INT2fDidDOSPatch	db	0
SHAREisIN		db	0
Major_DOS_Version	db	0
Minor_DOS_Version	db	0
DOS_OEM_Number		db	0
DOS_BIOS_OEM		db	0

VxD_DATA_ENDS


VxD_IDATA_SEG

Extrn	Unsupported_DOS_Err:byte
Extrn	Insuff_Mem_DOS_Err:byte
Extrn	Unsupported_DOS_SFT:byte
Extrn	Bad_Configuration_Err:byte
Extrn	LocalStrng:byte
Extrn	GlobalStrng:byte
Extrn	UseInstStrng:byte
Extrn	INT2FSetPatch:byte
Extrn	DMDPAskList:word

;******************************************************************************
;   Table of DOS BIOS tests
;******************************************************************************


DosBiosTypeTable    label byte

		db  DBO_CompaqDosBios
		dd  offset32 CompaqDosBiosTest

		db  DBO_ATTDosBios
		dd  offset32 ATTDosBiosTest

		db  DBO_HPDosBios
		dd  offset32 HPRomBiosTest

		db  DBO_OthersBios	; NOTE: This is 0 which terminates table

;******************************************************************************
;   Test for Compaq DOS BIOS
;******************************************************************************

CompaqDosBiosTest db	StringCompare
		dd  0706h	    ; String at 0070:0006
		dd  6		    ; String is 6 characters long
		db  'COMPAQ'

		db  EndTest

;******************************************************************************
;   Test for AT&T DOS BIOS
;******************************************************************************

ATTDosBiosTest	db  StringCompare
		dd  0705h	    ; String at 0070:0005
		dd  24		    ; String is 24 characters long
		db  'AT&T Information Systems'

		db  EndTest


;******************************************************************************
;   Test for HP DOS BIOS
;******************************************************************************

HPRomBiosTest	db  StringCompare
		dd  0F00F8h
		dd  2		    ; String is 2 characters long
		db  'HP'

		db  EndTest


ALIGN 4

CSFTSzBseg	    dd	    0
Swap_StartLin	    dd	    0
Swap_Always_Len     dd	    0
Swap_INDOS_Len	    dd	    0
Stack_AddrLin	    dd	    0
Stack_Size	    dd	    0
Device_HeadLin	    dd	    0
SFT_Addr_EndLin     dd	    0
SFT_End_InstanceLin dd	    0
OEM_Inst_Tbl_ptr    dd	    offset32 OEM_3x_Inst
InstHpCurrLoc	    dd	    0
InstHpLimit	    dd	    0
CurrentPDBLin	    dd	    0
Second_ArenaLin     dd	    0

DevOrderList	    dd	    MAXDEVICES dup (0)
handles 	    dd	    10 dup(-1)
Second5_Restart     dd	    0

DOS_Ver_Data_Ptr    dd	    0
	public INT2fDOSInstList
INT2fDOSInstList    dd	    0

SngDrv_Inst	InstDataStruc <,,BIOSSNGDRVBYTE,1,ALWAYS_Field>

TriedInstDef	    db	    FALSE   ; Boolean to acknowledge trying defaults
TriedInstFile	    db	    FALSE   ; Boolean to acknowledge reading file once
UseInstFile	    db	    FALSE
InstDevOK	    db	    0	    ; != zero when Instance_Device service OK

DevNameBuf	    db	    8 DUP(' ')

GlobalDevNames	    db	    (MAXGLOBALDEVS * 8) dup(' ')
EndGlobalDevNames   label   byte

find_string	    db	    'CON '
name_string	    db	    'CON',0
name_stringSz	    equ     $-name_string

OLDINT2fAPIUsed     db	    0
Inst386Used	    db	    0
DOSBIOSDevSeg	    dw	    0

Device_HeadV86Addr  label dword
Device_HeadOffset   dw	    0
Device_HeadSeg	    dw	    0

CON_SFT_Count	    db	    0

	public INT2fAPIUsed
INT2fAPIUsed	    dw	    0

IFDEF DEBUG
	public IFileFnameBuf,IFileName,IFileHandle,IFileSize,IFilePtr
	public IFileBufseg
ENDIF

MAXIFILESZ	    EQU     8192

IFileFnameBuf	    db	    128 dup (0)

;
; Name of instance.386	file
;
IFileName	    db	    "INSTANCE.386",0

Second5_Flg	    db	    0

ALIGN 4

NextGlobalDevName   dd	    offset32 GlobalDevNames

IFileBufseg	    dd	    0
IFileHandle	    dd	    0
IFileSize	    dd	    0
IFilePtr	    dd	    0


;   Note, the order of the items in the following table is based on the value
;   in DOS_BIOS_OEM

Start_DOS_Data	    label   byte
    dd	    offset32 IBM_Inst_Data	; IBM DOS (00)
    dd	    offset32 Compaq_Inst_Data	; Compaq DOS (01)
    dd	    offset32 MS_Inst_Data	; MS Packaged Product (02)
    dd	    offset32 MS_Inst_Data	; (03)
    dd	    offset32 ATT_Inst_Data	; AT&T DOS (04)
    dd	    offset32 Zenith_Inst_Data	; Zenith DOS (05)
    dd	    offset32 HP_Inst_Data	; HP DOS (06)
    dd	    offset32 MS_Inst_Data	; (07)
    dd	    offset32 MS_Inst_Data	; (08)
    dd	    offset32 MS_Inst_Data	; (09)
    dd	    offset32 MS_Inst_Data	; (0A)
    dd	    offset32 MS_Inst_Data	; (0B)
    dd	    offset32 MS_Inst_Data	; (0C)
    dd	    offset32 MS_Inst_Data	; (0D)
    dd	    offset32 MS_Inst_Data	; (0E)
    dd	    offset32 MS_Inst_Data	; (0F)
    dd	    offset32 MS_Inst_Data	; (10)
    dd	    offset32 MS_Inst_Data	; (11)
    dd	    offset32 MS_Inst_Data	; (12)
    dd	    offset32 MS_Inst_Data	; (13)
    dd	    offset32 MS_Inst_Data	; (14)
    dd	    offset32 MS_Inst_Data	; (15)
    dd	    offset32 MS_Inst_Data	; (16)
    dd	    offset32 MS_Inst_Data	; (17)
    dd	    offset32 MS_Inst_Data	; (18)
    dd	    offset32 MS_Inst_Data	; (19)
    dd	    offset32 MS_Inst_Data	; (1A)
    dd	    offset32 MS_Inst_Data	; (1B)
    dd	    offset32 MS_Inst_Data	; (1C)
    dd	    offset32 MS_Inst_Data	; (1D)
    dd	    offset32 MS_Inst_Data	; (1E)
    dd	    offset32 MS_Inst_Data	; (1F)
    dd	    offset32 MS_Inst_Data	; (20)
    dd	    offset32 MS_Inst_Data	; (21)
    dd	    offset32 MS_Inst_Data	; (22)
    dd	    offset32 Olivetti_Inst_Data ; (23)
End_DOS_Data	  label   byte		; End of table

;**************************** DOS Instance Data *******************************

;   The 'Last_Inst_Field' identifies the end of the DOS segment based items.

DOS3_Inst_Data label byte
DV_DOS_Inst_field     22h,     2,     ALWAYS_Field	; CONTPOS
DV_DOS_Inst_field     32h,     4,     ALWAYS_Field	; BCON
DV_DOS_Inst_field     1A7h,    106h,  ALWAYS_Field	; CARPOS STARTPOS INBUF,
							; CONBUF, PFLAG
DV_DOS_Inst_field     2AEh,    1,     ALWAYS_Field	; CHARCO
DV_DOS_Inst_field     0,       0,     Last_Inst_Field

IBM_33_AuxInst label byte
DV_DOS_Inst_field     0F83h,   2,     ALWAYS_Field	; SCAN_FLAG + DISK_FULL
DV_DOS_Inst_field     0,       0,     Last_Inst_Field

;MS_321_ROM_AuxInst label byte
;DV_DOS_Inst_field     0C7Ah,  24,     ALWAYS_Field	 ; EXEC_???? + IsWIN386 + Redir_Patch
;DV_DOS_Inst_field     0,	0,     Last_Inst_Field

Null_AuxInst label byte
DV_DOS_Inst_field     0,       0,     Last_Inst_Field

DOS4_Inst_Data label byte
DV_DOS_Inst_field     22h,     2,     ALWAYS_Field	; CONTPOS
DV_DOS_Inst_field     32h,     4,     ALWAYS_Field	; BCON
DV_DOS_Inst_field     1F9h,    106h,  ALWAYS_Field	; CARPOS STARTPOS INBUF,
							; CONBUF, PFLAG
DV_DOS_Inst_field     300h,    1,     ALWAYS_Field	; CHARCO
DV_DOS_Inst_field     0FF8h,   3,     ALWAYS_Field	; InterChar, InterCon,
							; SaveCurFlg
DV_DOS_Inst_field     10C0h,   1,     ALWAYS_Field	; SCAN_FLAG
DV_DOS_Inst_field     0,       0,     Last_Inst_Field


;************************** Zenith Instance Data ******************************

;   Note the following DOS Version specific data must be listed in order of
;   increasing version number
;
;	NOTE: The information for the Zenith BIOS is mostly dummy data.
;	      The specific information is patched in by the routine
;	      GetZenithInstanceData, at initialization time.
;

Zenith_Inst_Data label byte
DOS_Version_Data    3, 21, BIOS32_SegBase, 0h, <offset32 Zenith_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 30, BIOS33_SegBase, 0h, <offset32 Zenith_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 31, BIOS33_SegBase, 0h, <offset32 Zenith_Inst>, <offset32 Null_AuxInst>
End_Zenith_Data   dw  0FFFFh	  ; End flag of DOS Version Data

;   The 'Last_Inst_Field' identifies the end of the BIOS segment based items.

Zenith_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff

ZenithVariableInstanceData	label	byte
DV_BIOS_Inst_field      0,     0,    0,  Last_Inst_Field ; Dummy entry filled by Init_Zenith
DV_BIOS_Inst_field      0,     0,    0,  Last_Inst_Field ; Dummy entry filled by Init_Zenith
DV_BIOS_Inst_field      0,     0,    0,  Last_Inst_Field ; Dummy entry filled by Init_Zenith
DV_BIOS_Inst_field      0,     0,    0,  Last_Inst_Field ; Dummy entry filled by Init_Zenith
DV_BIOS_Inst_field      0,     0,    0,  Last_Inst_Field ; Dummy entry filled by Init_Zenith
DV_BIOS_Inst_field      0,     0,    0,  Last_Inst_Field ; Dummy entry filled by Init_Zenith
ZenithVariableInstanceMax EQU ($-ZenithVariableInstanceData)/(SIZE DV_BIOS_Inst_Record)

;**************************** HP Instance Data ********************************

HP_Inst_Data label byte
;;DOS_Version_Data    3, 10, BIOS31_SegBase, Find_Stack, <offset32 IBM_31_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 20, BIOS32_SegBase, 1A1h,       <offset32 HP_32_Inst>, <offset32 Null_AuxInst>
End_HP_Data	    dw	0FFFFh	    ; End flag of DOS Version Data

;   The 'Last_Inst_Field' identifies the end of the BIOS segment based items.

HP_32_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff
DV_BIOS_Inst_field    70h, 0BD4h,    1,  ALWAYS_Field ;ALTAH offset
DV_BIOS_Inst_field    70h,  1A3h,    2,  ALWAYS_Field ;Next Entry offset
DV_BIOS_Inst_field    0,       0,    0,  Last_Inst_Field

;*************************** AT&T Instance Data *******************************

;   Note the following DOS Version specific data must be listed in order of
;   increasing version number

ATT_Inst_Data label byte
;;DOS_Version_Data    3, 10, BIOS31_SegBase, Find_Stack, <offset32 IBM_31_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 20, BIOS32_SegBase, 218h,       <offset32 ATT_32_Inst>, <offset32 Null_AuxInst>
End_ATT_Data	    dw	0FFFFh	    ; End flag of DOS Version Data

;   The 'Last_Inst_Field' identifies the end of the BIOS segment based items.

ATT_32_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff
DV_BIOS_Inst_field    70h, 0C47h,    1,  ALWAYS_Field ;ALTAH offset
DV_BIOS_Inst_field    70h,  1A3h,    2,  ALWAYS_Field ;Next Entry offset
;DV_BIOS_Inst_field    70h,  0C0h,    6,  ALWAYS_Field ;PTRSAV + AUXNUM
;DV_BIOS_Inst_field    70h, 0C94h,    2,  ALWAYS_Field ;AUXBUF (AUX device buffer)
;DV_BIOS_Inst_field    70h, 0D73h,    1,  ALWAYS_Field ;PRINTDEV (PRN device #)
DV_BIOS_Inst_field    0,       0,    0,  Last_Inst_Field

;************************* OLIVETTI Instance Data *****************************

;   Note the following DOS Version specific data must be listed in order of
;   increasing version number

Olivetti_Inst_Data label byte
DOS_Version_Data    3, 10, BIOS31_SegBase, Find_Stack, <offset32 IBM_31_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 20, BIOS32_SegBase, 191h,       <offset32 MS_32_Inst>, <offset32 Null_AuxInst>
End_Oli_Data	    dw	0FFFFh	    ; End flag of DOS Version Data

;************************** COMPAQ Instance Data ******************************

;   Note the following DOS Version specific data must be listed in order of
;   increasing version number

COMPAQ_Inst_Data label byte
DOS_Version_Data    3, 10, BIOS31_SegBase, Find_Stack, <offset32 CPQ_31_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 20, BIOS32_SegBase, 194h,     <offset32 CPQ_32_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 31, BIOS33_SegBase, Find_Stack, <offset32 CPQ_331_Inst>, <offset32 IBM_33_AuxInst>
End_CPQ_Data	  dw  0FFFFh	  ; End flag of DOS Version Data

;   The 'Last_Inst_Field' identifies the end of the BIOS segment based items.

CPQ_31_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff
DV_BIOS_Inst_field    70h,  227h,    1,  ALWAYS_Field ;NEXTKEY (like ALTAH)
;DV_BIOS_Inst_field   70h,  18Dh,    4,  ALWAYS_Field ;PTRSAV (Packet Pointer)
;DV_BIOS_Inst_field   70h,  331h,    4,  ALWAYS_Field ;AUX_CHAR (like AUXBUF)
DV_BIOS_Inst_field	0,     0,    0,  Last_Inst_Field

CPQ_32_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff
DV_BIOS_Inst_field    70h, 0B5Ch,    1,  ALWAYS_Field ;ALTAH offset
DV_BIOS_Inst_field    70h,  1A2h,    2,  ALWAYS_Field ;NEXTENTRY (stack pointer)
;DV_BIOS_Inst_field    70h,  0C0h,    6,  ALWAYS_Field ;PTRSAV + AUXNUM
;DV_BIOS_Inst_field    70h, 0C2Ch,    4,  ALWAYS_Field ;AUXBUF (PRN device #)
;DV_BIOS_Inst_field    70h, 0D12h,    1,  ALWAYS_Field ;PRINTDEV (PRN device #)
DV_BIOS_Inst_field     0,      0,    0,  Last_Inst_Field

CPQ_331_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff

DV_BIOS_Inst_field    70h,  0B8h,    8,  ALWAYS_Field ;PTRSAV + AUXBUF
;DV_BIOS_Inst_field    70h,  0BCh,    4,  ALWAYS_Field ;AUXBUF (AUX device buffer)
DV_BIOS_Inst_field    70h, 016Ch,    2,  ALWAYS_Field ;AUXNUM
DV_BIOS_Inst_field    70h,  600h,    2,  ALWAYS_Field ;ALTAH + PRINTDEV
;DV_BIOS_Inst_field    70h, 0601h,    1,  ALWAYS_Field ;PRINTDEV (PRN device #)
DV_BIOS_Inst_field	0,     0,    0,  Last_Inst_Field

;****************** OEM Instance Data (Set from OEM file) *********************

OEM_Inst_Data	 label	 byte
DOS_Version_Data    3, 20, BIOS32_SegBase, 191h,       <offset32 OEM_3x_Inst>, <offset32 Null_AuxInst>
End_OEM_Data	    dw	0FFFFh	    ; End flag of DOS Version Data

OEM_3x_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 0
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 1
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 2
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 3
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 4
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 5
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 6
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 7
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 8
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 9
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field A
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field B
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field C
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field D
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field E
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field F
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 10
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 11
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 12
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 13
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 14
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 15
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 16
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 17
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 18
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 19
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 1A
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 1B
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 1C
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 1D
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 1E
DV_BIOS_Inst_field    0,       0,    0,  ALWAYS_Field ; field 1F
DV_BIOS_Inst_field    0,       0,    0,  Last_Inst_Field
Max_OEM_Inst_Tbl_Sz   label byte
MaxInstItems	    equ (($-OEM_3x_Inst)/size DV_BIOS_Inst_Record)-1

;************************** IBM Instance Data *********************************

;   Note the following DOS Version specific data must be listed in order of
;   increasing version number

IBM_Inst_Data label byte
DOS_Version_Data    3, 10, BIOS31_SegBase, Find_Stack, <offset32 IBM_31_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 20, BIOS32_SegBase, 192h,       <offset32 IBM_32_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 21, BIOS32_SegBase, 195h,       <offset32 IBM_321_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 30, BIOS33_SegBase, Find_Stack, <offset32 IBM_33_Inst>, <offset32 IBM_33_AuxInst>
DOS_Version_Data    4, 00, BIOS40_SegBase, Find_Stack, <offset32 IBM_40_Inst>, <offset32 Null_AuxInst>
End_IBM_Data	    dw	0FFFFh	    ; End flag of DOS Version Data

;   The 'Last_Inst_Field' identifies the end of the BIOS segment based items.

MS_Inst_Data	label	byte
DOS_Version_Data    3, 10, BIOS31_SegBase, Find_Stack, <offset32 IBM_31_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 20, BIOS32_SegBase, 191h,       <offset32 MS_32_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 21, BIOS32_SegBase, 195h,       <offset32 IBM_321_Inst>, <offset32 Null_AuxInst>
DOS_Version_Data    3, 30, BIOS33_SegBase, Find_Stack, <offset32 IBM_33_Inst>, <offset32 IBM_33_AuxInst>
DOS_Version_Data    3, 31, BIOS33_SegBase, Find_Stack, <offset32 CPQ_331_Inst>, <offset32 IBM_33_AuxInst>
DOS_Version_Data    4, 00, BIOS40_SegBase, Find_Stack, <offset32 IBM_40_Inst>, <offset32 Null_AuxInst>
End_MS_Data	    dw	0FFFFh	    ; End flag of DOS Version Data

;MS_ROM_Inst_Data    label   byte
;DOS_Version_Data    3, 21, BIOS32_SegBase, 128h, <offset32 MSROM_321_Inst>, <offset32 MS_321_ROM_AuxInst>
;End_MS_ROM_Data     dw  0FFFFh      ; End flag of DOS Version Data

IBM_31_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff
DV_BIOS_Inst_field    70h, 0172h,    1,  ALWAYS_Field ;ALTAH offset
;DV_BIOS_Inst_field    70h,  0A1h,    6,  ALWAYS_Field ;PTRSAV + AUXNUM
;DV_BIOS_Inst_field    70h,  215h,    2,  ALWAYS_Field ;AUXBUF
DV_BIOS_Inst_field    0,       0,    0,  Last_Inst_Field

MS_32_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff
DV_BIOS_Inst_field    70h, 0BC4h,    1,  ALWAYS_Field ;ALTAH offset
DV_BIOS_Inst_field    70h,  1A3h,    2,  ALWAYS_Field ;Next Entry offset
;DV_BIOS_Inst_field    70h,  0C0h,    6,  ALWAYS_Field ;PTRSAV + AUXNUM
;DV_BIOS_Inst_field    70h, 0C94h,    2,  ALWAYS_Field ;AUXBUF (AUX device buffer)
;DV_BIOS_Inst_field    70h, 0D73h,    1,  ALWAYS_Field ;PRINTDEV (PRN device #)
DV_BIOS_Inst_field    0,       0,    0,  Last_Inst_Field

IBM_32_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff
DV_BIOS_Inst_field    70h, 0BC5h,    1,  ALWAYS_Field ;ALTAH offset
DV_BIOS_Inst_field    70h,  1A0h,    2,  ALWAYS_Field ;Next Entry offset
;DV_BIOS_Inst_field    70h,  0C0h,    6,  ALWAYS_Field ;PTRSAV + AUXNUM
;DV_BIOS_Inst_field    70h, 0C8Ch,    2,  ALWAYS_Field ;AUXBUF (AUX device buffer)
;DV_BIOS_Inst_field    70h, 0D43h,    1,  ALWAYS_Field ;PRINTDEV (PRN device #)
DV_BIOS_Inst_field    0,       0,    0,  Last_Inst_Field

IBM_321_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff
DV_BIOS_Inst_field    70h, 0BC8h,    1,  ALWAYS_Field ;ALTAH offset
DV_BIOS_Inst_field    70h,  1A3h,    2,  ALWAYS_Field ;Next Entry offset
;DV_BIOS_Inst_field    70h,  0C0h,    6,  ALWAYS_Field ;PTRSAV + AUXNUM
;DV_BIOS_Inst_field    70h, 0C98h,    2,  ALWAYS_Field ;AUXBUF (AUX device buffer)
;DV_BIOS_Inst_field    70h, 0D77h,    1,  ALWAYS_Field ;PRINTDEV (PRN device #)
DV_BIOS_Inst_field    0,       0,    0,  Last_Inst_Field

;MSROM_321_Inst label byte
;		      SEG    OFF   LEN	 STATUS
;DV_BIOS_Inst_field    50h,	0,    2,  ALWAYS_Field ;Print screen status +
;DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff
;DV_BIOS_Inst_field    70h,  14Ah,    1,  ALWAYS_Field ;ALTAH offset
;DV_BIOS_Inst_field    70h,  136h,    2,  ALWAYS_Field ;Next Entry offset
;DV_BIOS_Inst_field    70h,  0B3h,    6,  ALWAYS_Field ;PTRSAV + AUXNUM
;DV_BIOS_Inst_field    70h, 0181h,    2,  ALWAYS_Field ;AUXBUF (AUX device buffer)
;DV_BIOS_Inst_field    70h, 0183h,    1,  ALWAYS_Field ;PRINTDEV (PRN device #)
;DV_BIOS_Inst_field    0,	0,    0,  Last_Inst_Field

IBM_33_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff

DV_BIOS_Inst_field    70h, 0B8h,    8,	ALWAYS_Field ;PTRSAV + AUXBUF
;DV_BIOS_Inst_field    70h, 0BCh,    4,  ALWAYS_Field ;AUXBUF (AUX device buffer)
DV_BIOS_Inst_field    70h, 016Ch,    2,  ALWAYS_Field ;AUXNUM
DV_BIOS_Inst_field    70h,  5D0h,    2,  ALWAYS_Field ;ALTAH + PRINTDEV
;DV_BIOS_Inst_field    70h, 05D1h,    1,  ALWAYS_Field ;PRINTDEV (PRN device #)
DV_BIOS_Inst_field    0,       0,    0,  Last_Inst_Field

IBM_40_Inst label byte
;		      SEG    OFF   LEN	 STATUS
DV_BIOS_Inst_field    50h,     0,    2,  ALWAYS_Field ;Print screen status +
DV_BIOS_Inst_field    50h,   0Eh,  14h,  ALWAYS_Field ;Basic stuff

DV_BIOS_Inst_field    70h,  0B8h,    8,  ALWAYS_Field ;PTRSAV + AUXBUF
;DV_BIOS_Inst_field    70h,  0BCh,    4,  ALWAYS_Field ;AUXBUF (AUX device buffer)
DV_BIOS_Inst_field    70h, 016Ch,    2,  ALWAYS_Field ;AUXNUM
DV_BIOS_Inst_field    70h, 061Bh,    1,  ALWAYS_Field ;ALTAH
DV_BIOS_Inst_field    70h, 061Eh,    1,  ALWAYS_Field ;PRINTDEV (PRN device #)
DV_BIOS_Inst_field    0,       0,    0,  Last_Inst_Field

VxD_IDATA_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   SysInitDone - Free the instance structure Heap objects
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry Clear
;
;   USES:
;	'C' Standard, EAX,ECX,EDX,FLAGS
;
;------------------------------------------------------------------------------
BeginProc SysInitDone,PUBLIC

	push	esi
	push	edi
	push	ebx

	mov	esi,offset32 InstHeapHArray
	mov	ebx,MAXHEAPINSTH ; Use register preserved across C calls
SIDHLp:
	cld
	lodsd
	or	eax,eax
	jz	short SIDNoHand

	VMMCALL _HeapFree,<eax,0>
IFDEF DEBUG
	or	eax,eax
	jnz	short SID10
	debug_out "SysInitDone heap free failed dword at #esi"
SID10:
ENDIF
SIDNoHand:
	dec	ebx
	jnz	short SIDHLp
	clc			; NOTE: DEC does not effect carry!!!!!
	pop	ebx
	pop	edi
	pop	esi
	ret

EndProc SysInitDone


;******************************************************************************
;
;   Reset_Device_Tail
;
;   DESCRIPTION:
;	Sys_Critical_Exit handler
;
;	Restors proper -1 device list terminator to prevent code running
;	under WIN386 from messing up the device list. We need this because
;	DOSMGR_Add_Device can be called BEFORE the instance data snapshot
;	is taken which means the value restored from the instance data
;	snapshot will be incorrect.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None.
;
;   USES:
;	Flags
;
;------------------------------------------------------------------------------

BeginProc Reset_Device_Tail,PUBLIC

	push	eax
	push	ecx
	mov	eax,[LastBaseDeviceLAddr]
	mov	ecx,[LastDeviceLink]
IFDEF DEBUG
	or	eax,eax
	jnz	short RDP10
	debug_out "LastBaseDeviceLAddr == 0 DOSMGR Reset_Device_Tail"
RDP10:
ENDIF
	Begin_Touch_1st_Meg
	mov	[eax.SDEVNEXT],ecx
	End_Touch_1st_Meg
	pop	ecx
	pop	eax
	clc
	ret

EndProc Reset_Device_Tail


BeginDoc
;******************************************************************************
;
;   DOSMGR_Add_Device
;
;   DESCRIPTION:
;	Add a device to the device list.
;
;   ENTRY:
;	EBX = VM Handle to add device in
;	    == 0 for a "global" add
;	EAX = Address of device header MUST BE A LOW MEMORY LINEAR ADDRESS
;		  ( < 100000h).
;	      CALLERS responsibility to make sure the device header exists
;	      in EBX address space when call is made.
;
;   EXIT:
;	Carry set if device could not be added to device list
;	else carry clear
;
;   USES:
;	FLAGS
;
;   NOTES:
;	The "address" of this device for the device chain will be computed as:
;	    (eax >> 4) & 0FFFFh : (eax & 000Fh)
;
;	The device is simply linked into the list THE DEVICE IS NOT CALLED...
;	    If the device needs to be "initialized", the caller must do it.
;	    NOTE THAT DEVICES ARE ADDED TO THE END OF THE DEVICE CHAIN.
;	    You cannot "replace" an existing device with the same name using
;	    this call.
;
;	CHARACTER DEVICES ONLY!!!!!! Block devices cannot be added with
;	    this call.
;
;	ALL Devices put on the list this way will VANISH when WIN386 exits
;	    (including any devices added by virtual mode code).
;
;	The only supported method for GLOBAL Add_Device is to
;	    Allocate_Global_V86_Data_Area the memory to contain the device
;	    header, initialize it, then call this routine to add it to the
;	    list. GLOBAL devices MUST be added during device init, they cannot
;	    be added later. Local devices MUST be added at VM_Init,
;	    VM_Critical_Init or Sys_VM_Init time or they will be GLOBAL
;	    because they will be part of the initial VM state.
;
;	If this device wants to hook at interrupt and it is a local device
;	    You must set the vector in the appropriate VM during VM_Init,
;	    VM_Critical_Init or Sys_VM_Init device calls.
;
;	    A global device can also work this way, hooking the vector in
;	    every VM. This is the way to go if the global device is ever
;	    removed before WIN386 Exits. The other method for a global device
;	    is to hook the vector during Device Init which makes the hook
;	    part of the initial VM state. NOTE that such a hook MUST be
;	    de-installed at Sys_Critical_Exit device call time or the
;	    vector will point to a non-existant device after WIN386 exits.
;
;==============================================================================
EndDoc
BeginProc  DOSMGR_Add_Device, SERVICE

;
; WARNING DANGER DANGER!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
;   Some devices may call this at Sys_Critical_Init. THIS PROC CANNOT
;	DO NESTED EXECs OR SIMULATE INTS!!!!!!!!!
;
	pushad
    ;
    ; Compute the V86 address
    ;
	mov	esi,eax
	shr	esi,4
	shl	esi,16
	mov	si,ax
	and	si,000Fh		; ESI is SEG:OFF of device (V86 address)
	or	ebx,ebx
	jnz	short LocalAdd1

	VMMCall Get_SYS_VM_Handle

LocalAdd1:

	Assert_VM_Handle ebx

	add	eax,[ebx.CB_High_Linear]
	mov	edi,eax 		; EDI is high linear address of device
					; ESI is V86 SEG:OFF address of device
    ;
    ; Make sure device is a CHAR device
    ;
	testmem [edi.SDEVATT],DevTyp
	jz	short BlockDevErr
    ;
    ; See if the device order list needs to be set
    ;
	mov	edx,[LastBaseDeviceLAddr]
	or	edx,edx
	jnz	short GotDevList
	mov	eax,[SysInitVarsAddr]
	or	eax,eax
	jnz	short GotSYSI
	mov	eax, [DOSMGR_RefData]
	shr	eax,16
	mov	[SysInitVarsAddr],eax
GotSYSI:
	add	eax, [ebx.CB_High_Linear]
	mov	eax, [eax.SYSI_DEV]
DevSetLp:
	movzx	ecx,ax			; Offset in ecx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	mov	edx,eax 		; Save current device addr
	add	eax, [ebx.CB_High_Linear]
	mov	eax, [eax.SDEVNEXT]
	cmp	ax, 0FFFFh		; End of Device list?
	jne	short DevSetLp		; No keep scanning
DevExitX:
	mov	[LastBaseDeviceLAddr],edx
	mov	[LastDeviceLink],eax
GotDevList:
	add	edx,[ebx.CB_High_Linear]
	mov	eax,[edx.SDEVNEXT]
	cmp	ax, 0FFFFh		; End of Device list?
	je	short InsertHere	; Yes, insert at end
	movzx	ecx,ax			; Offset in ecx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	mov	edx,eax
	jmp	short GotDevList

InsertHere:
	mov	[edi.SDEVNEXT],0FFFFFFFFh ; New terminator of list
	mov	[edx.SDEVNEXT],esi	; Link to new device

	clc
DADDone:
	popad
	ret

BlockDevErr:
	debug_out "DOSMGR_Add_Device trying block device at #edi"
DevErr:
	stc
	jmp	short DADDone

EndProc DOSMGR_Add_Device


BeginDoc
;******************************************************************************
;
;   DOSMGR_Remove_Device
;
;   DESCRIPTION:
;	Remove a device added with DOSMGR_Add_Device from the device list.
;
;   ENTRY:
;	EBX = VM Handle to remove device in
;	    == 0 for a "global" remove
;	EAX = Address of device header MUST BE A LOW MEMORY LINEAR ADDRESS
;		  ( < 100000h).
;	      CALLERS responsibility to make sure the device header exists
;	      in EBX address space when call is made.
;
;   EXIT:
;	Carry set if device could not be removed from device list
;	else carry clear
;
;   USES:
;	FLAGS
;
;   NOTES:
;	You should not mix GLOBAL Add_Device and NON-GLOBAL Remove_Device
;	    calls on the same device and vice versa. This can result in
;	    very odd behavior....
;
;	Note that All DOSMGR_Add_Device devices will be automatically
;	    removed when WIN386 Exits.
;
;	All this call does is Link the device out of the device list, it
;	    does not "free" anything or "undo" anything associated with
;	    the device (like interrupt vectors).
;
;==============================================================================
EndDoc
BeginProc  DOSMGR_Remove_Device, SERVICE

	pushad

	or	ebx,ebx
	jz	short GlobalRem1

	Assert_VM_Handle ebx

	add	eax,[ebx.CB_High_Linear]
GlobalRem1:
	mov	edi,eax 		; EDI is linear address of device
	testmem [edi.SDEVATT],DevTyp
	jz	DEBFAR BlockDevRemErr

	mov	edx,[LastBaseDeviceLAddr]
	or	edx,edx
	jz	DEBFAR RemBadX
FindDev:
	or	ebx,ebx
	jz	short GlobalRem2

	Assert_VM_Handle ebx

	add	edx,[ebx.CB_High_Linear]
GlobalRem2:
	mov	eax,[edx.SDEVNEXT]
	cmp	ax, 0FFFFh		; End of Device list?
	je	short BadRemNotFnd	; Yes, didn't find device!!!!!
	movzx	ecx,ax			; Offset in ecx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	or	ebx,ebx
	jz	short GlobalRem3

	Assert_VM_Handle ebx

	add	eax,[ebx.CB_High_Linear]
GlobalRem3:
	cmp	eax,edi
	je	short RemoveThis
	mov	edx,eax
	jmp	short GlobalRem2

RemoveThis:
	mov	eax,[edi.SDEVNEXT]
	mov	[edx.SDEVNEXT],eax
	or	ebx,ebx 		; Local remove?
	jnz	short DRDDoneOK 	; Yes, done
    ;
    ; What the following code does is make sure the global remove is
    ;	done. If the device header which points to the removed device
    ;	is NOT instanced, this code will do the same thing multiple
    ;	times with no harm done. If the header is INSTANCED however,
    ;	this makes sure the device gets removed in all VMs. NOTE THAT
    ;	WE ASSUME THAT THE ORDER OF THE DEVICE LIST IS THE SAME FOR
    ;	THE DEVICE WHICH POINTS TO THE DEVICE BEING REMOVED. This is a
    ;	reasonable assumption since we are removing a GLOBAL device.
    ;
	VMMcall Get_Cur_VM_Handle	; Code above fixed Cur_VM_Handle
	jmp	short FixNext		;     at low linear address

FixNextVM:
	mov	ecx,edi
	mov	esi,edx
	add	ecx,[ebx.CB_High_Linear]
	add	esi,[ebx.CB_High_Linear]
	mov	eax,[ecx.SDEVNEXT]
	mov	[esi.SDEVNEXT],eax
FixNext:
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	jne	SHORT FixNextVM

DRDDoneOK:
	clc
DRDDone:
	popad
	ret

BadRemNotFnd:
	debug_out "DOSMGR_Remove_Device no device #edi"
IFDEF DEBUG
	jmp	short DRDErr
ENDIF
RemBadX:
	debug_out "DOSMGR_Remove_Device LastBaseDeviceLAddr == 0"
IFDEF DEBUG
	jmp	short DRDErr
ENDIF
BlockDevRemErr:
	debug_out "DOSMGR_Remove_Device trying block device at #edi"
DRDErr:
	stc
	jmp	short DRDDone

EndProc DOSMGR_Remove_Device

;******************************************************************************
;
;   SFT_VM_Crit_Init
;
;   DESCRIPTION:
;	If we are doing per VM FILES= then link the PER VM SFT table
;	into the SFT chain.
;
;   ENTRY:
;	EBX = VM Handle of VM which is Cur_VM_Handle
;
;   EXIT:
;	carry set if error
;
;   USES:
;	FLAGS
;
;------------------------------------------------------------------------------

BeginProc SFT_VM_Crit_Init, PUBLIC

	Assert_CUR_VM_Handle ebx

	pushad

	cmp	[PerVMFilesNum],0
	je	short SFTVMIDn
	mov	esi,[PerVMFilesTableLinkLin]
	add	esi,[ebx.CB_High_Linear]
	cmp	word ptr [esi.SFLink], -1
IFDEF DEBUG
	je	short SFTVMID10
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short SFTVMID10a
	debug_out "#ESI PerVMFilesTableLinkLin is not end of SFT tables SFT_VM_Crit_Init"
SFTVMID10a:
	popfd
SFTVMID10:
ENDIF
	jne	short SFTVMIDn
	mov	eax,[PerVMFilesTableSegOff]
	mov	[esi.SFLink],eax
IFDEF DEBUG
	mov	eax,[PerVMFilesTableLin]
	add	eax,[ebx.CB_High_Linear]
	cmp	[eax.SFLink],0FFFFFFFFh
	je	short SFTVMID20
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short SFTVMID20
	debug_out "#EAX PerVMFilesTableLin is not end of SFT tables SFT_VM_Crit_Init"
SFTVMID20:
ENDIF
SFTVMIDn:
	popad
	clc
	ret

EndProc SFT_VM_Crit_Init

VxD_CODE_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;   Find_DOS_Instance_Data_Map
;
;   DESCRIPTION:
;	Find all of the instance data associated with DOS and DOS RAM BIOS.
;
;   ENTRY:
;	None
;
;   EXIT:
;	OK
;
;	Or Fatal Error
;
;   USES:
;	All but ebx,edi,esi,ebp
;
;------------------------------------------------------------------------------
BeginProc Find_DOS_Instance_Data_Map,PUBLIC

	push	ebx
	push	edi
	push	esi
    ;
    ; Get DOS BIOS info set
    ;
	call	SetDOSBIOSId
    ;
    ; Set up nested execution for INT simulation
    ;
	VMMCall Begin_Nest_V86_Exec
	VMMCall Get_Cur_VM_Handle

	mov	ebp, [ebx.CB_Client_Pointer]
    ;
    ; If DOS is in HMA, make sure A20 state in XMS driver is LOCAL.
    ;
	cmp	[Major_DOS_Version], 5	; Q: Is DOS major >= 5?
	jb	short NoHMADos		;  N: Not HMA DOS
	mov	[ebp.client_AX],3306h
	mov	eax,21h

	VMMCall Exec_Int

	mov	al,[ebp.Client_DH]
	test	al,00010000B		; DOS in HMA?
	jz	short NoHMADos		;  N: Not HMA DOS

	VxDCall V86MMGR_Get_Version

	cmp	eax,030Ah
IFDEF DEBUG
	jae	short FDID10
	debug_out "V86MMGR version #EAX does not have V86MMGR_SetLocalA20 service"
FDID10:
ENDIF
	jb	short NoHMADos		;  Hmm, bad V86MMGR

	VxDCall V86MMGR_SetLocalA20

NoHMADos:
    ;
    ; Set SHAREisIN for PATCH code and PerVMFiles
    ;
	mov	[ebp.client_AX],(MultSHARE SHL 8) OR 0
	mov	eax,2Fh
	VMMCall Exec_Int
	mov	eax,[ebp.client_EAX]
	mov	[SHAREisIN],al		; NZ if share installed
    ;
    ; We require DOS version of AT LEAST 3.X, Check.
    ;
	cmp	[Major_DOS_Version], 3	    ; Q: Is DOS major < 3?
	jb	DOSError		    ; Y: Below 3 is an unsupported DOS
    ;
    ; Special check for OS/2 compatibility box. Need to check this Before
    ;	doing SLEAZY DOS calls like Get_In_Vars
    ;
	cmp	[Major_DOS_Version], 10     ; Q: Is DOS major >= OS/2 3.x box version
	jae	DOSError		    ; Y: Unsupported DOS
    ;
    ; Instance The DOS BIOS single drive management byte
    ;
	VMMCall _AddInstanceItem,<<offset32 SngDrv_Inst>,0>
    ;
    ; Get pointer to DOS INDOS and ERRORMODE flags
    ;
	mov	[ebp.client_AX],3400h
	mov	eax,21h
	VMMCall Exec_Int		    ; ES:BX = ptr to INDOS

	movzx	eax,[ebp.client_ES]
	shl	eax,4			    ; Seg to Lin addr
	movzx	ebx,[ebp.client_BX]
	dec	ebx			    ; ERRORMODE at INDOS - 1
	add	eax,ebx
	mov	[ErrmodeIndosLAddr],eax
    ;
    ; Get DOS inside secret variables, and DOS segment value
    ;
    ; NOTE: How this code relies on the fact that the segment part of the
    ;	    SYSI vars address is the "segment" of DOS for later computations!
    ;
	mov	[ebp.client_AX],5200h
	mov	eax,21h
	VMMCall Exec_Int		    ; ES:BX = ptr to SysInitVars struc

	movzx	eax,[ebp.client_ES]
	mov	[DOS_Start_Segment],eax
	shl	eax,4
	movzx	ebx,[ebp.client_BX]
	mov	[DOS_Start_Lin],eax
	add	eax,ebx
	mov	[SysInitVarsAddr],eax
    ;
    ; Check if someone is on INT 2F and says they have already IDed the
    ;	DOS/BIOS Instance Data via 1605h INT 2Fh
    ;
	mov	[ebp.client_AX],(W386_Int_Multiplex SHL 8) OR W386_Device_Broadcast
	mov	[ebp.client_BX],DOSMGR_Device_ID
	xor	eax,eax
	mov	[ebp.client_DX],ax
	mov	[ebp.client_CX],DOSMGR_CallOut_GetInternInstance
.erre DOSMGR_CallOut_GetInternInstance EQ 0
	mov	[ebp.client_ES],ax
	mov	eax,W386_API_Int
	VMMCall Exec_Int

	movzx	eax,[ebp.client_CX]
	mov	[INT2fAPIUsed],ax
	or	eax,eax
	jz	short DoFurtherCallOut
	movzx	eax,[ebp.client_DX]
	or	eax,eax
	jnz	short SetDevSeg
	mov	eax,070H		    ; Use standard 70H value
SetDevSeg:
	mov	[DOSBIOSDevSeg],ax
	movzx	esi,[ebp.client_ES]
	shl	esi,4
	or	esi,esi
	jz	short DoFurtherCallOut
	movzx	eax,[ebp.client_BX]
	add	esi,eax
	jz	short DoFurtherCallOut

	VMMCall Get_Cur_VM_Handle

	add	esi,[ebx.CB_High_Linear]
	mov	edi,offset32 INT2FSetPatch
	mov	ecx,SIZE DOS_PATCH
	cld
	rep	movsb
    ;
    ; Perform other call out functions to DOS
    ;
DoFurtherCallOut:
	mov	[ebp.client_AX],(W386_Int_Multiplex SHL 8) OR W386_Device_Broadcast
	mov	[ebp.client_BX],DOSMGR_Device_ID
	mov	[ebp.client_CX],DOSMGR_CallOut_GetExtInstance
	mov	eax,W386_API_Int
	VMMCall Exec_Int

	cmp	[ebp.client_AX],DMCO_Signature_AX
	jne	short NoExtInst
	cmp	[ebp.client_DX],DMCO_Signature_DX
	jne	short NoExtInst
	movzx	eax,[ebp.Client_BX]
	mov	[INT2fDOSInstList],eax
NoExtInst:
	mov	[ebp.client_AX],(W386_Int_Multiplex SHL 8) OR W386_Device_Broadcast
	mov	[ebp.client_BX],DOSMGR_Device_ID
	mov	[ebp.client_CX],DOSMGR_CallOut_SetDOSPatches
	movzx	eax,[DMDPAskList]
	mov	[ebp.client_EDX],eax
	mov	eax,W386_API_Int
	VMMCall Exec_Int

	cmp	[ebp.client_AX],DMCO_Signature_AX
	jne	short NoPatch
	cmp	[ebp.client_DX],DMCO_Signature_DX
	jne	short NoPatch
	movzx	eax,[ebp.Client_BX]
	mov	[INT2fDOSPatchList],eax
	inc	[INT2fDidDOSPatch]
NoPatch:
	cmp	[INT2fAPIUsed],0
	je	short NoINT2fApi1
	jmp	FoundVer

NoINT2fApi1:
    ;
    ; See if DOS/BIOS instance data is IDed via old WIN386 2.X INT 2Fh
    ;
	call	Chk_OEM_DOS_Inst_Tbl
	or	eax,eax 		    ; Q: OLD INT 2F DOS inst table present?
	jne	FoundVerSetOld2f	    ;  Y: go with it!
    ;
    ; Check to see if we're to go directly to INSTANCE.386 before looking in                                       ;
    ;	internal tables
    ;
	mov	edi,offset32 UseInstStrng
	xor	esi, esi
	xor	eax,eax 		    ; Default value is FALSE
	VMMCall Get_Profile_Boolean
	mov	[UseInstFile],al

	cmp	[UseInstFile], TRUE	    ;  N:Q: Inst File been specified?
	jne	short UseDef		    ;	  N: Use default tables
					    ;	  Y: Try to get version info
ReadFile:
	mov	[TriedInstFile], TRUE	    ; Set flag to prevent infinite loop

	Call	_Get_OEM_Inst_Data	    ; Read file and build OEM table

	cmp	eax, TRUE		    ; Q: Current DOS version in file?
	jne	short UseDef		    ;  N: use default tables
	inc	[Inst386Used]
	mov	esi, offset32 OEM_Inst_Data
	jmp	short FoundVer		    ;  Y: cont

    ;
    ; Check for internal table for this DOS.
    ;
UseDef:
	movzx	eax, [Minor_DOS_Version]
	mov	ah, [Major_DOS_Version]
	mov	[TriedInstDef], TRUE	    ; Set flag to prevent infinite loop
	movzx	ebx, [DOS_BIOS_OEM]	    ; BIOS inst index in bx

	mov	esi, offset32 Start_DOS_Data
	shl	ebx, 2			    ; 4 bytes per entry
	add	esi, ebx
	cmp	esi, offset32 End_DOS_Data  ; In range?????
	jae	short ChkFile		    ;	N: Check Instance file
	mov	esi, [esi]		    ; Get pointer to appropriate table
    ;
    ; ROMDOS must identify its own instance data, we have no internal
    ;	tables for it.
    ;
	cmp	[DOSMGR_ROMDOSStartPage],0
	jne	short ChkFile
ChkVer:
	cmp	ah, [esi.DV_VerNumMaj]	    ; Do we have info for this version?
	jne	short ChkFooDn		    ;	N: See if need to look furthur
	cmp	al, [esi.DV_VerNumMin]	    ; Do we have info for this version?
	je	short FoundVer		    ;	Y: Process it
ChkFooDn:
	jb	short Chkfile		    ;	N: Check Instance file
	add	esi,size DOS_Ver_Data_Record ;	 M: Keep looking
	jmp	short ChkVer
    ;
    ; We don't have an internal table. If we havn't looked in INSTANCE.386
    ;	yet, go try there, else No instance data/unsupported DOS.
    ;
ChkFile:
	cmp	[TriedInstFile], TRUE	    ; Q: Already tried inst file?
	jne	ReadFile		    ;	N: go try it
	jmp	DOSError		    ;	Y: abort

    ;
    ; We found the data for this DOS
    ;
FoundVerSetOld2f:
	inc	[OLDINT2fAPIUsed]
FoundVer:
	cmp	[INT2fAPIUsed],0	    ; If IDed via new 1605 INT 2F,
	jnz	short NotZenith 	    ;	then skip this drivel.
    ;
    ; Set instance table pointer and BIOS device segment
    ;
	mov	[DOS_Ver_Data_Ptr], esi
	mov	ax, [esi.DV_SegBase]	    ; Get BIOS segment
	mov	[DOSBIOSDevSeg],ax
    ;
    ; If this is Zenith DOS, the instance tables are NUL. Need to fill them in
    ;	via the ridiculous Zenith instance FOO API.
    ;
	cmp	[DOS_BIOS_OEM],DBO_ZenithDosBios ; Is this the Zenith BIOS?
	jnz	short NotZenith 	    ; No, skip

	call	GetZenithInstanceData	    ; Get the Zenith data

NotZenith:
	cmp	[DOSBIOSDevSeg],0
IFDEF DEBUG
	jnz	short CODIT10
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short CODIT10a
	debug_out "DOS BIOS segment==0!!!!! Find_Dos_Instance_Data_Map"
CODIT10a:
	popfd
CODIT10:
ENDIF
	je	DOSError
    ;
    ; Get the current PSP value (used later in SFT stuff)
    ;
	mov	[ebp.client_AX],5100h
	mov	eax,21h
	VMMCall Exec_Int		; BX = Current PDB

	movzx	ebx,[ebp.client_BX]
	shl	ebx,4
	mov	[CurrentPDBLin], ebx	; Save it
    ;
    ; Set the location and number of the DOS CDSs
    ;
	VMMCall Get_Cur_VM_Handle

	mov	ebx, [ebx.CB_High_Linear]
	add	ebx, [SysInitVarsAddr]
	mov	eax, [ebx.SYSI_CDS]	; Seg in high 16, offset in low 16
	movzx	ecx,ax			; Offset in ecx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	mov	[CDS_AddrLin],eax
	movzx	eax, [ebx.SYSI_NCDS]
	mov	[Num_CDS],eax
    ;
    ; Set the linear address and SEGMENT of the first device in the device list
    ;
	mov	eax, [ebx.SYSI_DEV]
	mov	[Device_HeadV86Addr],eax
	movzx	ecx,ax			; Offset in ecx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	mov	[Device_HeadLin],eax
    ;
    ; Find first SFT_Addr != to DOS_Start
    ;
	mov	eax, [ebx.SYSI_SFT]
	movzx	ebx, word ptr [ebx.SYSI_SFT+2]
	shl	ebx,4
	movzx	ecx,ax			; Offset in ecx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	mov	[SFT_AddrLin],eax
	testmem [INT2fDOSInstList],I_IDed_SFT_Instance
	jnz	short SkipSFT
	Begin_Touch_1st_Meg
	cmp	word ptr [eax.SFLink+2], -1
	jne	short FindSFT
	mov	[SFT_End_InstanceLin], eax
	mov	ebx, [SysInitVarsAddr]
	mov	eax, [ebx.SYSI_FCB]
	movzx	ecx,ax			; Offset in ecx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	jmp	short GotSFT

FindSFT:
	mov	esi,eax
	cmp	[DOS_Start_Lin], ebx
	jne	short FindSFTend
	movzx	ebx, word ptr [eax.SFLink+2]
	mov	eax, [eax.SFLink]
	shl	ebx,4
	movzx	ecx,ax			; Offset in ecx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	jmp	short FindSFT

FindSFTend:
	cmp	word ptr [esi.SFLink], -1
	je	short FndSFTend
	mov	esi,[esi.SFLink]
	mov	ecx,esi
	and	ecx,0000FFFFh
	shr	esi,16			; Convert to linear
	shl	esi,4
	add	esi,ecx
	jmp	short FindSFTend

FndSFTend:
	mov	[SFT_End_InstanceLin], esi
GotSFT:
	mov	[SFT_Addr_EndLin],eax
	End_Touch_1st_Meg
SkipSFT:
    ;
    ; Find linear address of Second DOS allocation block
    ;
	mov	eax, [DOS_Start_Lin]
	mov	ebx, [SysInitVarsAddr]
	Begin_Touch_1st_Meg
	movzx	eax, word ptr [ebx-2]
	shl	eax,4
	mov	[Arena_HeadLin],eax
	movzx	ebx,[eax.arena_size]	; Add First arena size
	End_Touch_1st_Meg
	inc	ebx
	shl	ebx,4
	add	eax, ebx		 ; and its starting location to get
	mov	[Second_ArenaLin], eax	 ; the address of the second arena
    ;
    ; Find internal DOS "swap area" instance Data
    ;
	testmem [INT2fDOSInstList],I_IDed_DOSSwap_Instance
	jnz	short SkipSwap
	mov	[ebp.client_AX],5D06h
	mov	eax,21h
	VMMCall Exec_Int		; DS:SI = ptr to Swap_Start
					; CX = swap size (bytes) if INDOS
					; DX = swap size (bytes) of Swap_Always
	movzx	eax,[ebp.client_DS]
	shl	eax,4
	movzx	ebx,[ebp.client_SI]
	add	eax,ebx
	movzx	edx,[ebp.client_DX]
	movzx	ecx,[ebp.client_CX]
	mov	[Swap_StartLin],eax
	mov	[Swap_Always_Len],edx
	mov	[Swap_INDOS_Len],ecx
    ;
    ; Find DOS stack area
    ;
SkipSwap:
	cmp	[INT2fAPIUsed],0		; IDed via INT 2F?
	jnz	DoneStacks			; Yes.

	mov	esi, [DOS_Ver_Data_Ptr]
	cmp	[esi.DV_StackOff], Find_Stack	; Need to search for stacks?
	je	short Chk33			; Yes.

	movzx	edi, [esi.DV_SegBase]
	mov	[StkTblSeg], edi		;  for patch search
	shl	edi,4
	add	edi, [esi.DV_StackOff]
    ;
    ; sanity check stack count & size
    ;
	Begin_Touch_1st_Meg
	movzx	ebx, [edi.DS_Size]
	cmp	ebx, MaxStackSize		; Q: too big?
	ja	StkError			;   Y: wrong instance
	cmp	ebx, MinStackSize		; Q: big enuf?
	jb	StkError			;   N: wrong instance
	movzx	eax, [edi.DS_Count]
	cmp	eax, MaxStackCount		; Q: too many?
	ja	StkError			;   Y: wrong instance
	cmp	eax, MinStackCount		; Q: enuf?
	jb	StkError			;   N: wrong instance
	mov	[StkTblAdrs], edi
	mul	ebx
	movzx	ebx, es:[di.DS_Next]
	add	eax, ebx
	mov	[Stack_Size], eax
	mov	eax, [edi.DS_Address]
	movzx	ebx,ax
	shr	eax,16
	shl	eax,4
	add	eax,ebx
	mov	[Stack_AddrLin], eax
	jmp	DoneStacksEndTch
    ;
    ; Need to search for the stacks. Note that on DOS < 3.30 we SHOULDN'T
    ;	get here. DOS 3.10 didn't have stacks, and DOS 3.20 has stacks at
    ;	a fixed offset in the BIOS at 70:xxxx.
    ;
Chk33:
	mov	[Stack_Size], 0
	cmp	[esi.DV_VerNumMaj], 3		; Q: DOS 3.30 or above?
	jb	DoneStacks			;  N: cont
	ja	short DoStacks			;  Y: get stack data
	cmp	[esi.DV_VerNumMin], 30		; Q: DOS 3.30 or above?
	jb	DoneStacks			;  N: cont
DoStacks:					;  Y: find stack data
    ;
    ; First, compute END of the CDSs. We know that SYSINIT does STACKS
    ;	right after LASTDRIVE.
    ;
	mov	[ebp.client_AX],(W386_Int_Multiplex SHL 8) OR W386_Device_Broadcast
	mov	[ebp.client_BX],DOSMGR_Device_ID
	mov	[ebp.client_CX],DOSMGR_CallOut_GetStructSize
	mov	[ebp.client_DX],GetSize_CDS
	mov	eax,W386_API_Int
	VMMCall Exec_Int

	cmp	[ebp.client_AX],DMCO_Signature_AX
	jne	short BindCDS
	cmp	[ebp.client_DX],DMCO_Signature_DX
	jne	short BindCDS
	movzx	eax,[ebp.Client_CX]
	jmp	short GotCDSz

BindCDS:
	mov	eax, size curdir_list
	cmp	[Major_DOS_Version],4
	jb	short GotCDSz
	add	eax,7				; CDS 7 bytes bigger on DOS 4
GotCDSz:
	mul	[Num_CDS]
	add	eax, [CDS_AddrLin]
	add	eax,15				; Round up to next para boundary
	and	eax,0FFFFFFF0h
	mov	esi,eax
    ;
    ; Note: When no DOS stacks are allocated in DOS > 3.3, even the stack info
    ; structure doesn't exist.  In it's place we will find the arena header
    ; for the next arena.  Therefore, before we calculate the size of the
    ; stack area, we must first verify that the location we expect to find the
    ; stack structure is not occupied by an arena header.
    ;
	Begin_Touch_1st_Meg
	cmp	[esi.arena_signature],arena_signature_normal; Q: Arena header?
	je	short DoneStacksEndTch			    ;  Y: cont
	cmp	[esi.arena_signature],arena_signature_end   ; Q: Arena header?
	je	short DoneStacksEndTch			    ;  Y: cont
    ;
    ; ON DOS 4.00 there is a boundary tag on all SYSINIT allocated
    ;	objects which is one paragraph long. Thus the current ESI is off by
    ;	16 for pointing at the stack area.
    ;
	cmp	[Major_DOS_Version],4
	jb	short GotStk1
	add	esi,10h
GotStk1:
    ;
    ; sanity check stack count & size
    ;
	movzx	eax, [esi.DS33_STACKSIZE]
	cmp	eax, MaxStackSize		; Q: too big?
	ja	StkError			;   Y: wrong instance
	cmp	eax, MinStackSize		; Q: big enuf?
	jb	StkError			;   N: wrong instance
	movzx	ebx, [esi.DS33_STACKCOUNT]
	cmp	ebx, MaxStackCount		; Q: too many?
	ja	StkError			;   Y: wrong instance
	cmp	ebx, MinStackCount		; Q: enuf?
	jb	StkError			;   N: wrong instance

	mov	[StkTblAdrs], esi
	mov	[StkTblSeg], esi
	shr	[StkTblSeg], 4

	mul	ebx				; Setup instance info
	movzx	ebx, [esi.DS33_STACKAT] 	; add in headers
	add	eax, ebx
	mov	[Stack_Size], eax

	mov	eax, [esi.DS33_STACK_ADDR]
	movzx	ebx,ax
	shr	eax,16
	shl	eax,4
	add	eax,ebx
	mov	[Stack_AddrLin], eax

DoneStacksEndTch:
	End_Touch_1st_Meg
DoneStacks:
    ;
    ; Instance the V86 interrupt vector table
    ;
	call	AllocInstanceStruc
	jc	MemError

	xor	eax, eax
	mov	[esi.InstLinAddr],eax
	mov	[esi.InstSize],(256 * 4)	; size of interrupt table
	mov	[esi.InstType],ALWAYS_Field

	VMMCALL _AddInstanceItem,<esi,eax>
	or	eax,eax
	jz	MemError
    ;
    ;	Get Specific DOS version bound Instance Data Items
    ;	    This data is DOS data which we need to Instance, but which is NOT
    ;	    in the Get_DOS_Data region.
    ;
    ;	    If we got instance data from INSTANCE.386, or the INSTANCE INT 2F,
    ;	    it is up to those guys to specify this so we are done.
    ;	    Else we will use the stock DOS internal tables we have for the DOS.
    ;
	cmp	[INT2fAPIUsed],0
	jne	DoneDOS 			; If specified from INT 2F, skip
	cmp	[OLDINT2fAPIUsed],0
	jne	DoneDOS 			; If specified from OLD INT 2F, skip
	cmp	[Inst386Used],0
	jne	DoneDOS 			; If specified from INSTANCE.386 skip
	mov	al,[Major_DOS_Version]
	cmp	al,3
	je	short DOS3InternData
	cmp	al,4
	jne	DOSError			; N: Unsupported DOS
    ;
    ; ON DOS 4 we require DOS data version = 1. Check
    ;
DOS4InternData:
	mov	edi, [DOS_Start_Lin]		; DOS
						;   Also set AX for fall through
						;   to NextDOS
	Begin_Touch_1st_Meg
	cmp	byte ptr [edi.4], 1		; Is DATA_Version = 1 ?
	End_Touch_1st_Meg
	jne	DOSError			; N: this is an unsupported DOS
	mov	ebx, offset32 DOS4_Inst_Data
	jmp	short NextDos

DOS3InternData:
    ;
    ; ON DOS 3 we require DOS data version = 0. Check
    ;
	mov	edi, [DOS_Start_Lin]		; DOS segment
						;   Also set AX for fall through
						;   to NextDOS
	Begin_Touch_1st_Meg
	cmp	byte ptr [edi.4], 0		; Is DATA_Version = 0 ?
	End_Touch_1st_Meg
	jne	DOSError			; N: this is an unsupported DOS
	mov	ebx, offset32 DOS3_Inst_Data
    ;
    ; Instance the extra DOS data from the internal tables or old INT 2F table
    ;
NextDOS:
	cmp	[ebx.DDI_len], Last_Inst_Field
	je	short DoneDOSa

	call	AllocInstanceStruc
	jc	MemError

	movzx	edx, [ebx.DDI_off]
	add	edx, edi			; Linear address of item
	movzx	ecx, [ebx.DDI_len]
	movzx	eax, [ebx.DDI_status]

	mov	[esi.InstLinAddr],edx		; Address of item
	mov	[esi.InstSize],ecx		; size of item
	mov	[esi.InstType],eax

	VMMCALL _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	MemError

	add	ebx, size DV_DOS_Inst_Record	; Get next instance item
	jmp	short NextDOS

DoneDOSa:
	mov	ebx, [DOS_Ver_Data_Ptr] 	; Get Auxilary DOS infor
	mov	ebx, [ebx.DV_AuxInstPtr]
NextDOSa:
	cmp	[ebx.DDI_len], Last_Inst_Field	; Q: Any left
	je	short DoneDOS			;  N: cont

	call	AllocInstanceStruc
	jc	MemError

	movzx	edx, [ebx.DDI_off]
	add	edx, edi			; Linear address of item
	movzx	ecx, [ebx.DDI_len]
	movzx	eax, [ebx.DDI_status]

	mov	[esi.InstLinAddr],edx		; Address of item
	mov	[esi.InstSize],ecx		; size of item
	mov	[esi.InstType],eax

	VMMCALL _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	MemError

	add	ebx, size DV_DOS_Inst_Record	; Get next instance item
	jmp	short NextDOSa

DoneDOS:
	cmp	[INT2fAPIUsed],0		; New INT 2F used?
	jnz	short DoneBIOS			; Yes, his job to instance BIOS
	mov	ebx, [DOS_Ver_Data_Ptr]
	mov	ebx, [ebx.DV_StartInst]
    ;
    ; Instance the BIOS data from the internal tables or old INT 2F table
    ;
NextBIOS:
	cmp	[ebx.DBI_len], Last_Inst_Field
	je	short DoneBIOS

	call	AllocInstanceStruc
	jc	MemError

	movzx	edi, [ebx.DBI_seg]
	shl	edi,4
	movzx	edx, [ebx.DBI_off]
	add	edx, edi			; Linear address of item
	movzx	ecx, [ebx.DBI_len]
	movzx	eax, [ebx.DBI_status]

	mov	[esi.InstLinAddr],edx		; Address of item
	mov	[esi.InstSize],ecx		; size of item
	mov	[esi.InstType],eax

	VMMCALL _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	MemError

	add	ebx, size DV_BIOS_Inst_Record	 ; Get next instance item
	jmp	short NextBIOS

DoneBIOS:
    ;
    ; Instance the DOS "swap area" data
    ;
	testmem [INT2fDOSInstList],I_IDed_DOSSwap_Instance
	jnz	short SkipSwap2

	call	AllocInstanceStruc
	jc	MemError

	mov	edi,[Swap_StartLin]
	mov	ecx,[Swap_Always_Len]

	mov	[esi.InstLinAddr],edi		; Address of item
	mov	[esi.InstSize],ecx		; size of item
	mov	[esi.InstType],ALWAYS_Field

	VMMCALL _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	MemError

	call	AllocInstanceStruc
	jc	MemError

	mov	edi,[Swap_StartLin]
	add	edi,[Swap_Always_Len]
	mov	ecx,[Swap_INDOS_Len]
	sub	ecx,[Swap_Always_Len]

	mov	[esi.InstLinAddr],edi		; Address of item
	mov	[esi.InstSize],ecx		; size of item
	mov	[esi.InstType],INDOS_Field

	VMMCALL _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	MemError
SkipSwap2:
    ;
    ; Get SFT Instance Data
    ;
	Call	Get_SFT_Instance
	jc	FIDMErr
    ;
    ; Get Current Directory Instance data. We instance the ENTIRE DOS CDSs.
    ;	In the case of NET CDSs this is not altogether correct, but the
    ;	DOSNET device takes care of this stuff.
    ;
	testmem [INT2fDOSInstList],I_IDed_CDS_Instance
	jnz	short SkipCDS1
	call	AllocInstanceStruc
	jc	MemError
SkipCDS1:
	mov	[ebp.client_AX],(W386_Int_Multiplex SHL 8) OR W386_Device_Broadcast
	mov	[ebp.client_BX],DOSMGR_Device_ID
	mov	[ebp.client_CX],DOSMGR_CallOut_GetStructSize
	mov	[ebp.client_DX],GetSize_CDS
	mov	eax,W386_API_Int
	VMMCall Exec_Int

	cmp	[ebp.client_AX],DMCO_Signature_AX
	jne	short BindCDS2
	cmp	[ebp.client_DX],DMCO_Signature_DX
	jne	short BindCDS2
	movzx	eax,[ebp.Client_CX]
	jmp	short GotCDSSz

BindCDS2:
	mov	eax, size curdir_list
	cmp	[Major_DOS_Version],4
	jb	short GotCDSSz
	add	eax,7				; CDS 7 bytes bigger on DOS 4
GotCDSSz:
	mov	[OneCDS_Size],eax		; Save size of ONE CDS
	mul	[Num_CDS]			; Convert to size of all CDSs
	mov	[CDS_Size],eax			; Set size for Create_VM use
	mov	edx, [CDS_AddrLin]
	testmem [INT2fDOSInstList],I_IDed_CDS_Instance
	jnz	short SkipCDS2

	mov	[esi.InstLinAddr],edx		; Address of item
	mov	[esi.InstSize],eax		; size of item
	mov	[esi.InstType],ALWAYS_Field

	VMMCALL _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	DEBFAR MemError
SkipCDS2:
    ;
    ; Get DOS Stack Instance Data
    ;
	cmp	[INT2fAPIUsed],0
	jnz	short FIDMexit			; Skip if speced from new INT 2F
	mov	ecx, [Stack_Size]
	jecxz	short FIDMexit

	call	AllocInstanceStruc
	jc	DEBFAR MemError

	mov	eax,[Stack_AddrLin]

	mov	[esi.InstLinAddr],eax		; Address of item
	mov	[esi.InstSize],ecx		; size of item
	mov	[esi.InstType],ALWAYS_Field

	VMMCALL _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	DEBFAR MemError

FIDMexit:				    ; return to caller

	VMMCall End_Nest_Exec

	pop	esi
	pop	edi
	pop	ebx
	ret

FIDMerr:
IFDEF DEBUG
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short FooBeea
	debug_out "Error [#eax] Find_DOS_Instance_Data_Map"
FooBeea:
ENDIF
	FATAL_ERROR eax


StkError:
	End_Touch_1st_Meg
	cmp	[TriedInstFile], TRUE	    ; Q: Already tried inst file?
	jne	ReadFile		    ;	N: go try it
	mov	[OEM_Inst_Tbl_ptr], offset32 OEM_3x_Inst ; Used as flag
	cmp	[TriedInstDef], TRUE	    ; Q: Already tried default table?
	jne	UseDef			    ;	N: go try it
DOSError:
IFDEF DEBUG
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short FooBeeb
	debug_out "Error unsupported DOS Find_DOS_Instance_Data_Map"
FooBeeb:
ENDIF
	mov	eax, offset32 Unsupported_DOS_Err    ; Bad dos version
	jmp	DEBFAR FIDMerr

MemError:
	debug_out "Error Insuff mem Find_DOS_Instance_Data_Map"
	VMMCall Fatal_Memory_Error

EndProc Find_DOS_Instance_Data_Map


;******************************************************************************
;
;   Get_SFT_Instance
;
;   DESCRIPTION:
;	We need to instance the -1 link in the last SFT table to support
;	folks like Windows who will grow the SFT table into their own
;	"per VM" memory.
;
;	We also instance the SF_Flags field of the SFT of STDOUT. This is
;	the SFT for the CON device which is also STDIN and STDERR. This SFT
;	is shared by all VMs via command so we need to "instance" its raw
;	vs. cooked mode state in the SF_FLAGS.
;
;   ENTRY:
;	None
;
;   EXIT:
;	carry set if error
;	    EAX is error message PTR
;
;   USES:   ALL but EBP
;
;------------------------------------------------------------------------------

BeginProc Get_SFT_Instance

	mov	edi, offset32 INIPerVMFiles
	xor	esi, esi
	mov	eax, 10 		; Default value is 10

	VMMCall Get_Profile_Decimal_Int

	cmp	[SHAREisIN],0
	je	short PerVMFOk
IFDEF DEBUG
	or	eax,eax
	jz	short SkpTrace
	trace_out "PerVMFiles set to 0 because SHARE is loaded"
SkpTrace:
ENDIF
	xor	eax,eax 		; PerVMFiles = 0 if SHARE is installed
PerVMFOk:
	mov	[PerVMFilesNum],eax
	or	eax,eax
	jnz	short Get_SFT_Sz
	testmem [INT2fDOSInstList],I_IDed_SFT_Instance
	jnz	GSEIexit		; Carry clear if jump
Get_SFT_Sz:
	call	Compute_SFT_size
	jc	GSEIexit
	mov	eax,[PerVMFilesNum]
	or	eax,eax
	jz	NoPerVMSFTs
    ;
    ; Compute current FILES= value
    ;
	xor	ecx,ecx
	mov	esi,[SFT_AddrLin]
	Begin_Touch_1st_Meg
CntBsLp:
	add	cx,[esi.SFCount]
	cmp	word ptr [esi.SFLink], -1
	je	short GotBsCnt
	mov	esi,[esi.SFLink]
	mov	edx,esi
	and	edx,0000FFFFh
	shr	esi,16			; Convert to linear
	shl	esi,4
	add	esi,edx
	jmp	short CntBsLp

GotBsCnt:
	End_Touch_1st_Meg
	mov	[PerVMFilesTableLinkLin],esi
    ;
    ; Adjust the PerVMFilesNum value if needed
    ;
	mov	edx,255
	sub	edx,ecx 		; EDX is MAX value
IFDEF DEBUG
	jnc	short FOOD20
	debug_out "PER VM SFT limit underflow Get_SFT_Instance"
FOOD20:
ENDIF
	cmp	eax,edx
	jbe	short PerVMCntOK
	mov	eax,edx
PerVMCntOK:
	mov	[PerVMFilesNum],eax
	mul	[SFTsize]
	add	eax,SIZE SF

	VMMCall _Allocate_Global_V86_Data_Area, <eax, <GVDAInstance OR GVDAZeroInit OR GVDADWordAlign>>

	test	eax, eax
	jnz	SHORT GotPerVMTable
	Debug_Out "Could not allocate global VM data area space for PER VM SFT table"
	mov	[PerVMFilesNum],eax
	jmp	short NoPerVMSFTs

GotPerVMTable:
	mov	[PerVMFilesTableLin],eax
	mov	edx,[PerVMFilesNum]
	Begin_Touch_1st_Meg
	mov	[eax.SFCount],dx
	mov	[eax.SFLink],0FFFFFFFFh
	End_Touch_1st_Meg
	mov	edx,eax
	shr	edx,4
	shl	edx,16
	and	eax,0000000Fh
	mov	dx,ax
	mov	[PerVMFilesTableSegOff],edx
NoPerVMSFTs:
	testmem [INT2fDOSInstList],I_IDed_SFT_Instance
	jnz	short GSEIexit		; Carry clear if jump
    ;
    ; We instance the DWORD last SFT table link (value is -1).
    ; Need to do this because VM1 grows the SFT list in VM1, don't
    ; want other VMs to see this growing.
    ;
	call	AllocInstanceStruc
	jc	short GSEMemError

	mov	eax,[SFT_End_InstanceLin]

	mov	[esi.InstLinAddr],eax		; Address of item
	mov	[esi.InstSize],4		; dword link
	mov	[esi.InstType],ALWAYS_Field

	VMMCALL _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	short GSEMemError
    ;
    ; We instance the SF_Flags field of the SFT of STDOUT. This is the SFT
    ; for the CON device which is also STDIN and STDERR. This SFT is shared by
    ; all VMs via command so we need to "instance" its raw vs. cooked mode
    ; state in the SF_FLAGS.
    ;
	mov	ebx, 1
	Call	SFFromHandle
	jc	short GSEIexit
	add	ebx, sf_flags

	call	AllocInstanceStruc
	jc	short GSEMemError

	mov	[esi.InstLinAddr],ebx		; Address of item
	mov	[esi.InstSize],2		; word SF_FLAGS
	mov	[esi.InstType],ALWAYS_Field

	VMMCALL _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	short GSEMemError
	clc
GSEIexit:
	ret

GSEMemError:
	debug_out "Error Insuff mem Get_SFT_Instance"
	VMMCall Fatal_Memory_Error

EndProc Get_SFT_Instance


BeginDoc
;******************************************************************************
;
;   DOSMGR_Instance_Device
;
;   DESCRIPTION:
;	Instance the indicated INSTALLED DOS character device driver
;	This service is only valid at Init_Complete device call time.
;
;   ENTRY:
;	ESI -> 8 character device name string
;	    THIS STRING MUST EXACTLY MATCH THE NAME AS IT WILL BE FOUND
;	    IN THE DEVICE HEADER IN LOW MEMORY!!!!!!!
;	    No case conversion is performed (name in device header is upper case)
;	    Length is 8 (name must be space padded as DOS device names are)
;	    NO ':'s!! There is no ':' in the name in the device header.
;
;   EXIT:
;	Carry set if device could not be instanced
;	    o No device with this name in device list
;	    o Device is in DOS RAM BIOS (Segment of device == 70h)
;	    o User has overidden call with "GLOBAL=" in system.ini
;	Carry clear
;	    device instanced
;
;   USES:
;	FLAGS
;
;   NOTES:
;	This call applies only to INSTALLED character devices (device
;	    segment != 70h). It cannot instance devices that are in the DOS
;	    RAM BIOS because there is no way to deliniate their start and
;	    end addresses. It is the job of the DOS instancing to correctly
;	    instance things related to character devices in the DOS RAM BIOS.
;
;	This call instances the ENTIRE device. It cannot differentiate code
;	    and data.
;
;	This service is available at Init_Complete time only.
;	    o Service cannot work until DOSMGR_Device_Init is complete.
;	    o Service is in ICODE segment so it becomes invalid after
;		Init_Complete.
;	    o Calls to _AddInstanceItem are invalid after Init_Complete.
;
;	WARNING!! DO NOT USE THIS SERVICE TO INSTANCE DEVICES ADDED WITH THE
;	    DOSMGR_Add_Device SERVICE!!!!! This will not work properly. If
;	    you need to instance one of these devices you must call
;	    _AddInstanceItem yourself on it, or use the GVDAInstance flag
;	    on your _Allocate_Global_V86_Data_Area call.
;
;==============================================================================
EndDoc
BeginProc DOSMGR_Instance_Device, SERVICE

	pushad
	cmp	[InstDevOK],0
	stc
IFDEF DEBUG
	jnz	short DMID10
	debug_out "DOSMGR_Instance_Device called before DOSMGR_Device_Init"
DMID10:
ENDIF
	jz	short DMIDDone
    ;
    ; Check if device is GLOBAL
    ;
	mov	edi,offset32 GlobalDevNames
	mov	ecx,MAXGLOBALDEVS
DMIDChkGlob:
	push	esi
	push	edi
	push	ecx
	mov	ecx,8
	cld
	repe	cmpsb
	pop	ecx
	pop	edi
	pop	esi
	stc
IFDEF DEBUG
	jnz	short DMID20
	trace_out "Device at #esi is GLOBAL DOSMGR_Instance_Device"
DMID20:
ENDIF
	jz	short DMIDDone
	add	edi,8
	loopd	DMIDChkGlob
	call	Instance_This_Dev	; Sets carry appropriately
DMIDDone:
	popad
	ret

EndProc DOSMGR_Instance_Device


;******************************************************************************
;
;   Get_Device_Instance
;
;   DESCRIPTION:
;	This routine sets up the device related data structures for
;	DOSMGR_Instance_Device service. It also performs the SYSTEM.INI
;	processing of LOCAL= and GLOBAL=. For LOCAL= it performs the instance.
;	For GLOBAL= it sets the data structure up for DOSMGR_Instance_Device
;	to use.
;
;	Also Instance the last and FIRST device ptr structure of the device
;	driver list, so that, if a driver is added later in a VM, it won't
;	affect other VM's driver lists.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry clear
;	Fatal errors if there is an error
;
;   USES:
;	ALL but EBP, SEGS
;
;------------------------------------------------------------------------------

BeginProc Get_Device_Instance,PUBLIC

    ;
    ; Set up the ordered device list array
    ;
    ;
    ; If DOS IDed SFT instance, SFT_Addr_EndLin is not set (==0).
    ;
	mov	ecx, [SFT_Addr_EndLin]	; Load last driver end address
	mov	edi, [Device_HeadLin]	; Load initial driver start address
	call	OrderDevList		; Create an ordered list of Dev adrses
	jc	GDIMemError
    ;
    ;	Instance the last and FIRST device ptr structure of the device driver
    ;	list, so that, if a driver is added later to a VM, it won't affect
    ;	other VM's driver lists.
    ;
    ;	NOTE: Instancing the first device actually requires us to instance two
    ;	      headers because of the way some folks work. The SYSI_DEV field
    ;	      actually is a device header (for the NUL device). Some people
    ;	      link in here (changing the link of the NUL device) and some
    ;	      people link in at the next device (changing the link of the
    ;	      device the NUL device points at).
    ;
	testmem [INT2fDOSInstList],I_IDed_DevList_Instance
	jnz	short SkipBaseDev
	mov	edi, [SysInitVarsAddr]
	lea	edi, [edi.SYSI_DEV.SDEVNEXT]
	call	AllocInstanceStruc
	jc	GDIMemError
	mov	[esi.InstLinAddr],edi		; Address of item
	mov	[esi.InstSize],4		; Instance the link
	mov	[esi.InstType],ALWAYS_Field

	VMMCall _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	GDIMemError
	call	AllocInstanceStruc
	jc	GDIMemError
SkipBaseDev:
	mov	edi, [Device_HeadLin]		; Load initial driver start address
	testmem [INT2fDOSInstList],I_IDed_DevList_Instance
	jnz	short EndLp
	mov	[esi.InstLinAddr],edi
	add	[esi.InstLinAddr],SDEVNEXT	; Address of item
	mov	[esi.InstSize],4		; instance the link
	mov	[esi.InstType],ALWAYS_Field

	VMMCall _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	GDIMemError
EndLp:
	mov	esi,edi 		; Save current device addr
	Begin_Touch_1st_Meg
	mov	edi,[edi.SDEVNEXT]
	End_Touch_1st_Meg
	cmp	di, 0FFFFh		; End of Device list?
	je	short InstLastDev	; Y: Done with device instance data
	mov	ecx,edi
	and	ecx,0000FFFFh		; ecx is offset of dev
	shr	edi,16
	mov	eax,edi 		; eax is Segment of device for BIOS test
	shl	edi,4
	add	edi,ecx 		; edi is lin addr of device
	jmp	short EndLp

    ;
    ;	ESI -> device header of last device
    ;
InstLastDev:
	mov	ebx,edi 		; Save the value at the tail link
	mov	edi,esi
	testmem [INT2fDOSInstList],I_IDed_DevList_Instance
	jnz	short SkipAllo
	call	AllocInstanceStruc
	jc	GDIMemError

SkipAllo:
	cmp	[LastBaseDeviceLAddr],0
	jne	short Nosetit
	mov	[LastBaseDeviceLAddr],edi
	mov	[LastDeviceLink],ebx
Nosetit:
	testmem [INT2fDOSInstList],I_IDed_DevList_Instance
	jnz	short SkipLastInst
	mov	[esi.InstLinAddr],edi
	add	[esi.InstLinAddr],SDEVNEXT	; Address of item
	mov	[esi.InstSize],4		; instance the link
	mov	[esi.InstType],ALWAYS_Field

	VMMCall _AddInstanceItem,<esi,0>
	or	eax,eax
	jz	GDIMemError
SkipLastInst:
    ;
    ; Process the "LOCAL=" SYSTEM.INI strings
    ;
	mov	edi,offset32 LocalStrng
	xor	esi, esi
	VMMCall Get_Profile_String	; Get first occurance
	jc	short LocalDone 	; Not found
	jmp	short DoLocal

NextLocal:
	mov	edi,offset32 LocalStrng
	VMMCall Get_Next_Profile_String ; Get next occurance
	jc	short LocalDone
DoLocal:
	inc	[InstDevOK]		; Service now OK, ordered device
					;   list is built
	mov	edi,offset32 DevNameBuf
	mov	eax,20202020h
	mov	dword ptr [edi],eax
	mov	dword ptr [edi+4],eax
	mov	esi,edx
	mov	ecx,8			; Max length of device names
SetLp:
	cld
	lodsb
	or	al,al
	jz	short SetDn
	stosb
	loop	SetLp
SetDn:
	push	edx
	mov	esi,offset32 DevNameBuf
    ;
    ; Note that this call will override any GLOBAL= in config.sys
    ;	because we haven't built the GlobalDevNames array yet
    ;

	VxdCall DOSMGR_Instance_Device

	pop	edx
    ;
    ; Ignore error return
    ;
	jmp	short NextLocal

LocalDone:
    ;
    ; Process the "GLOBAL=" SYSTEM.INI strings
    ;
	mov	edi,offset32 GlobalStrng
	xor	esi, esi
	VMMCall Get_Profile_String	; Get first occurance
	jc	short GlobalDone	; Not found
	jmp	short DoGlobal

NextGlobal:
	mov	edi,offset32 GlobalStrng
	VMMCall Get_Next_Profile_String ; Get next occurance
	jc	short GlobalDone
DoGlobal:
	mov	edi,[NextGlobalDevName]
	cmp	edi,offset32 EndGlobalDevNames
IFDEF DEBUG
	jb	short GDI20
	debug_out "Exhausted MAXGLOBALDEVS Get_Device_Instance"
GDI20:
ENDIF
	jae	short GlobalDone
	add	[NextGlobalDevName],8
	mov	esi,edx
	mov	ecx,8			; Max length of device names
SetLp2:
	cld
	lodsb
	or	al,al
	jz	short SetDn2
	stosb
	loop	SetLp2
SetDn2:
	jmp	short NextGlobal

GlobalDone:
	clc
	ret

GDIMemError:
	debug_out "Error Insuff mem Get_Device_Instance"
	VMMCall Fatal_Memory_Error

EndProc Get_Device_Instance

;******************************************************************************
;
;   Instance_This_Dev
;
;   DESCRIPTION:
;	Instance one device by name
;
;   ENTRY:
;	ESI -> 8 char device name to instance
;
;   EXIT:
;	Carry Clear
;		Device instanced
;	Carry Set
;		Device not found or not instanceable
;
;   USES:
;	ALL but segs, EBP
;
;------------------------------------------------------------------------------
BeginProc Instance_This_Dev

	movzx	ebx, [DOSBIOSDevSeg]	; Get BIOS device segment
	mov	edi, [Device_HeadLin]	; Load initial driver start address
	mov	edx, [Device_HeadV86Addr]
	movzx	eax, [Device_HeadSeg]	; Load initial driver start Segment
	Begin_Touch_1st_Meg
ChkDev:
	cmp	eax, ebx		; Don't map devices located in DOS BIOS
	je	short NextDev		;  segment base (70h for 3.1 & 3.2)
	testmem [edi.SDEVATT], CharDev
	jz	short NextDev		; Skip non character devices
	push	esi
	push	edi
	lea	edi,[edi.SDEVNAME]
	mov	ecx,8
	cld
	repe	cmpsb
	pop	edi
	pop	esi
	jz	short InstDev		; correct device
NextDev:
	mov	edi,[edi.SDEVNEXT]
	mov	edx,edi 		; EDX is SEG:OFF of device
	cmp	di, 0FFFFh		; End of Device list?
	je	short DevExit		; Y: Done with device instance data
	mov	ecx,edi
	and	ecx,0000FFFFh		; ecx is offset of dev
	shr	edi,16
	mov	eax,edi 		; eax is Segment of device for BIOS test
	shl	edi,4
	add	edi,ecx 		; edi is lin addr of device
	jmp	short ChkDev

DevExit:
	stc
ITDDone:
	End_Touch_1st_Meg
	ret

InstDev:
	call	GetDevSize		; Returned in ecx
	jc	short ITDDone		; Device cannot be instanced
	call	AllocInstanceStruc
	jc	short ITDMemError

	mov	[esi.InstLinAddr],edi	; Address of item
	mov	[esi.InstSize],ecx	; instance whole device
	mov	[esi.InstType],ALWAYS_Field

	VMMCALL _AddInstanceItem,<esi,0>
	or	eax,eax 		; This clears carry
	jnz	short ITDDone
ITDMemError:
	debug_out "Error Insuff mem Instance_This_Dev"
	VMMCall Fatal_Memory_Error

EndProc Instance_This_Dev


;******************************************************************************
;
;   OrderDevList
;
;   DESCRIPTION:
;	Produce a sorted list of the devices which is sorted by address.
;	This list is used to SIZE devices.
;
;   ENTRY:
;	EDI = [Device_HeadLin]
;	ECX = Device driver end address for last device
;	    == 0 if this is not known because I_IDed_SFT_Instance
;
;   EXIT:
;	Carry Clear
;		DevOrderList ordered in descending order
;	Carry Set
;		Error
;
;   USES:
;	flags
;
;------------------------------------------------------------------------------
BeginProc OrderDevList

	pushad
	Begin_Touch_1st_Meg
	or	ecx,ecx
	jnz	short ODLNormDevOrder
	mov	ebx, [SysInitVarsAddr]
	mov	eax, [ebx.SYSI_SFT]
	movzx	ebx, word ptr [ebx.SYSI_SFT+2]
	shl	ebx,4
	movzx	ecx,ax			; Offset in ecx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	cmp	word ptr [eax.SFLink+2], -1
	jne	short FindSFT2
	mov	ebx, [SysInitVarsAddr]
	mov	eax, [ebx.SYSI_FCB]
	movzx	ecx,ax			; Offset in ecx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	jmp	short FndSFTend2

FindSFT2:
	mov	esi,eax
	cmp	[DOS_Start_Lin], ebx
	jne	short FindSFTend2
	movzx	ebx, word ptr [eax.SFLink+2]
	mov	eax, [eax.SFLink]
	shl	ebx,4
	movzx	ecx,ax			; Offset in ecx
	shr	eax,16			; Convert to linear
	shl	eax,4
	add	eax,ecx
	jmp	short FindSFT2

FindSFTend2:
	cmp	word ptr [esi.SFLink], -1
	je	short FndSFTend2
	mov	esi,[esi.SFLink]
	mov	ecx,esi
	and	ecx,0000FFFFh
	shr	esi,16			; Convert to linear
	shl	esi,4
	add	esi,ecx
	jmp	short FindSFTend2

FndSFTend2:
	mov	ecx,eax
ODLNormDevOrder:
	mov	[DevOrderList], ecx	; Insert first entry, Last driver end address
ODLlp:
	mov	ebx, -4
ODLlp2: 				; Find insertion pt for this adrs
	add	ebx, 4
	cmp	ebx, MAXDEVICES * 4
IFDEF DEBUG
	jb	short ODL10
	debug_out "OrderDevList overran device sort array 1"
ODL10:
ENDIF
	jae	short ODLErr
	cmp	edi,ecx
;;;;IFDEF DEBUG
;;;;	    jb	    short ODL05
;;;;	    trace_out "OrderDevList: device at #EDI is NOT a config.sys device."
;;;;	    trace_out "              This device cannot be instanced via DOSMGR_Instance_Device"
;;;;	    trace_out "              because it is unknown how to size it."
;;;;ODL05:
;;;;ENDIF
	jae	short ODLnext
	cmp	[ebx.DevOrderList], edi
	ja	short ODLlp2
	mov	edx,edi
ODLlp3: 				; Move previous entries down to
	xchg	edx, [ebx.DevOrderList] ; make room for new entry in list
	or	edx, edx
	jz	short ODLnext
	add	bx, 4
	cmp	ebx, MAXDEVICES * 4
IFDEF DEBUG
	jb	short ODL20
	debug_out "OrderDevList overran device sort array 2"
ODL20:
ENDIF
	jb	short ODLlp3
ODLErr:
	stc
	jmp	short ODLexit

ODLnext:
	mov	edi, [edi.SDEVNEXT]	; Load new start adrs
	mov	edx, edi
	and	edx,0000FFFFh
	cmp	edx, 0FFFFh		; End of Device list?
	je	short ODLOK		; Y: Done with device instance data
	shr	edi,16
	shl	edi,4
	add	edi,edx
	jmp	ODLlp

ODLOK:
	clc
ODLexit:
	End_Touch_1st_Meg
	popad
	ret

EndProc OrderDevList

;******************************************************************************
;
;   GetDevSize
;
;   DESCRIPTION:
;	Compute the size of a device
;
;   ENTRY:
;	EDI = Linear Address of device driver we're getting the size of
;	EDX = SEG:OFFSET Address of device driver we're getting the size of
;
;   EXIT:
;	Carry set
;	    Device cannot be sized
;	Carry Clear
;	    ECX = Size in bytes of device driver
;
;   USES:
;	ECX, (flags)
;
;------------------------------------------------------------------------------
BeginProc GetDevSize

	pushad

	Push_Client_State

	VMMCall Begin_Nest_V86_Exec
	VMMCall Get_Cur_VM_Handle

	mov	ebp, [ebx.CB_Client_Pointer]
	mov	[ebp.client_AX],(W386_Int_Multiplex SHL 8) OR W386_Device_Broadcast
	mov	[ebp.client_BX],DOSMGR_Device_ID
	mov	[ebp.client_CX],DOSMGR_CallOut_GetDeviceSize
	mov	[ebp.client_DI],dx
	shr	edx,16
	mov	[ebp.client_ES],dx
	mov	eax,W386_API_Int
	VMMCall Exec_Int

	xor	ecx,ecx
	dec	ecx
	cmp	[ebp.client_AX],DMCO_Signature_AX
	jne	short NoGetDSz2
	cmp	[ebp.client_DX],DMCO_Signature_DX
	jne	short NoGetDSz2
	movzx	ecx,[ebp.client_BX]
	shl	ecx,16
	mov	cx,[ebp.client_CX]
NoGetDSz2:

	VMMCall End_Nest_Exec

	Pop_Client_State

	or	ecx,ecx
IFDEF DEBUG
	jnz	short GDS03
	pushfd
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short GDS03a
	trace_out "GetDeviceSize INT 2F device #EDI not sizeable 1, not config.sys device"
GDS03a:
	popfd
GDS03:
ENDIF
	jz	DEBFAR GDSFail
	inc	ecx
	jz	short OldSize
	dec	ecx
	clc
	jmp	DEBFAR GDSexit

OldSize:
	cmp	edi,[DevOrderList]
IFDEF DEBUG
	jb	short GDS05
	trace_out "GetDeviceSize device #EDI not sizeable 2, not config.sys device"
GDS05:
ENDIF
	jae	DEBFAR GDSFail
	mov	ebx, -4 	; so loop starts with ebx = 0
	xor	ecx,ecx
GDSlp:
	add	ebx, 4
	cmp	ebx, MAXDEVICES * 4
IFDEF DEBUG
	jb	short GDS10
	debug_out "GetDeviceSize overran device sort array"
GDS10:
ENDIF
	jae	short GDSFail
	cmp	edi, [ebx.DevOrderList]
	jb	GDSlp
IFDEF DEBUG
	je	short GDS20
	debug_out "GetDeviceSize device address not on sort array"
GDS20:
ENDIF
	jne	short GDSFail
	mov	ecx, [ebx.DevOrderList-4]
	sub	ecx, edi	; Note that if this computes a positive size
				;  it clears carry, else it sets carry
IFDEF DEBUG
	jnc	short GDS30
	debug_out "GetDeviceSize computed negative size"
GDS30:
ENDIF
GDSexit:
	mov	[esp.Pushad_ECX],ecx
	popad
	ret

GDSFail:
	stc
	jmp	short GDSexit

EndProc GetDevSize

;******************************************************************************
;
; SFFromHandle
;
; DESCRIPTION:
;	Given a handle, get JFN and then index into SF table
;
; ENTRY:
;	EBX is handle #
;
; EXIT:
;	Carry Set / Error (error_invalid_handle)
;	    EAX is error message PTR
;	Carry Reset
;	    EBX = pointer to SFT entry
;
; USES:
;	FLAGS,EAX,EBX
;
;------------------------------------------------------------------------------

BeginProc SFFromHandle

	push	edi
	Begin_Touch_1st_Meg
	CALL	pJFNFromHandle		; get jfn pointer
	jc	short SFHerr		; return if error
	CMP	BYTE PTR [EDI],-1	; unused handle
	JE	short SFHerr		; nope, suck out SF
GetSF:
	movzx	ebx,BYTE PTR [EDI]	; get SFN
	CALL	SFFromSFN		; get real sf spot
	jc	short SFHerr		; return if error
	mov	ebx,edi 		; Return ptr in ebx
SFHexit:
	End_Touch_1st_Meg
	pop	edi
	ret				; say goodbye
SFHerr:
	debug_out "SFFFromHandle Bad Config"
	mov	eax, offset32 Bad_Configuration_Err
	stc
	jmp	short SFHexit

EndProc SFFromHandle

;******************************************************************************
;
;   pJFNFromHandle
;
;   DESRIPTION:
;	Given a handle, return the pointer to the JFN location
;	in the current PDBs data space
;
;   ENTRY:
;	EBX - Handle
;	Under Begin_Touch_1st_Meg
;
;   EXIT:
;	Carry Set - Error (error_invalid_handle)
;	Carry reset
;		EDI point to the handle spot in JFN table
;
;   USES:
;	EDI,EAX,FLAGS
;
;------------------------------------------------------------------------------
BeginProc pJFNFromHandle

	MOV	EDI,[CurrentPDBLin]	; get user process data block
	CMP	BX,[EDI.PDB_JFN_Length] ; is handle greater than allocated
	JB	short JFNAdd		; no, get offset
	STC				; signal error
	ret				; go back

JFNAdd:
	mov	edi,[edi.PDB_JFN_Pointer] ; get pointer to beginning of table
	mov	eax,edi 		; Convert to linear address
	and	eax,0000FFFFh		; Eax is offset
	shr	edi,16			; edi is seg
	shl	edi,4
	add	edi,eax
	ADD	EDI,EBX 		; add in offset
ReturnNoCarry:
	CLC				; no holes
	ret				; bye!

EndProc pJFNFromHandle

;******************************************************************************
;
;   SFFromSFN
;
;   DESRIPTION:
;	Index into SF tables for SFN.
;
;   ENTRY:
;	EBX has SF index
;	Under Begin_Touch_1st_Meg
;
;   EXIT:
;	Carry Set - Error
;	Carry Clear
;	    EDI points to SF entry
;
;   USES:
;	EAX, EBX, EDI
;
;------------------------------------------------------------------------------

BeginProc SFFromSFN

	mov	edi, [SFT_AddrLin]	; get pointer to beginning of table
ScanLoop:
	CMP	BX,[EDI].SFCount	; is handle in this table?
	JB	SHORT GetOffset 	; yes, go grab it
	SUB	BX,[EDI].SFCount
	mov	EDI,[EDI].SFLink	; get next table segment
	CMP	DI,-1			; end of tables?
	jz	short BadSF
	mov	eax,edi 		; Convert to linear address
	and	eax,0000FFFFh		; Eax is offset
	shr	edi,16			; edi is seg
	shl	edi,4
	add	edi,eax
	jmp	short ScanLoop		; no, try again

GetOffset:
	mov	eax,[SFTsize]		; Size of SFT entry
	push	edx			; Not supposed to blast this
	MUL	ebx			; times entry index
	pop	edx
	ADD	edi,eax 		 ; add offset to SFT
	ADD	edi,SFTable		; offset into structure
	CLC				; no holes
Restore:
	ret				; bye!

BadSF:
	STC				; error...
	JMP	SHORT Restore		; go restore

EndProc SFFromSFN

;******************************************************************************
;
; Compute_SFT_Size - Figure out size of DOS SFT tables
;
;   Entry:  None
;
;   Exit:   Carry Clear
;		SFTsize set
;	    Carry set
;		Couldn't compute size.
;		EAX is error message PTR
;
;   USES:
;	All but EBP
;
;   NOTE:	This routine is called from Get_SFT_Instance
;
;------------------------------------------------------------------------------
BeginProc Compute_SFT_size

	Begin_Touch_1st_Meg
	VMMCall Begin_Nest_V86_Exec
	VMMcall Get_Cur_VM_Handle
	mov	ebp, [ebx.CB_Client_Pointer]
    ;
    ; Allocate a buffer for INT 21h data
    ;
	VMMCall _Allocate_Temp_V86_Data_Area,<name_stringSz,0>
	or	eax,eax
	jz	CSFTSzErrMem
	mov	edi,eax 		; lAddr to EDI for copy
	shr	eax,4			; Convert lAddr to SEG
	mov	[CSFTSzBseg],eax
    ;
    ; Copy name string into low memory
    ;
	mov	esi, offset32 name_string
	mov	ecx,name_stringSz
	cld
	rep	movsb
	mov	esi, offset32 handles
	mov	[Second5_Flg],0
	mov	ecx,5
open_file_loop: 		; open the console five times
	mov	[ebp.client_AX],3D00h
	mov	eax,[CSFTSzBseg]
	mov	[ebp.client_DS],ax
	mov	[ebp.client_DX],0
	mov	eax,21h
	inc	[CON_SFT_Count]

	VMMCall Exec_Int		; AX is handle if call works

	movzx	eax,[ebp.client_AX]
	bt	[ebp.client_FLAGS],CF_BIT
	jnc	short Save_Hand
	mov	eax,-1		; An illegal handle number so the closes we
				;   do at the end don't close something we want
	dec	[CON_SFT_Count]
Save_Hand:
	mov	[esi],eax	; save the handle
	add	esi,4
	loop	open_file_loop
	mov	[Second5_Restart],esi
	xor	edi,edi 	; start searching from 0:0
get_first:
	call	find_con	; find first 'CON\0'
	cmp	eax,-1
	jz	short TrySecScn
	cmp	eax,-2
	jnz	short get_second
search_again:
	jmp	short get_first

TrySecScn:
	cmp	[Second5_Flg],0
	jne	CSFTSzErrDOS
	inc	[Second5_Flg]
	mov	esi,[Second5_Restart]
	mov	ecx,5
	jmp	short open_file_loop

get_second:
	mov	edi,eax
	mov	ebx,eax 	; ebx is location of first 'CON\0'
	add	edi, 3		; kludge for the size of desired string
	call	find_con	; find second 'CON\0'
	cmp	eax,-1
	jz	short TrySecScn
	cmp	eax,-2
	jz	short search_again

	mov	edx,eax 	; edx is location of second 'CON\0'
	sub	edx,ebx
	cmp	edx,100h	; file entries are within 100h bytes of another
	ja	short get_second
	mov	ebx,edx 	; ebx is distance between the first two
	mov	edx,eax 	; edx is location of second 'CON\0'
get_third:
	call	find_con
	cmp	eax,-1
	jz	short TrySecScn
	cmp	eax,-2
	jz	short search_again
	mov	ecx,eax
	sub	ecx,edx 	; ecx is distance between the 2nd & 3rd
	sub	ebx,ecx 	; bx = the difference in distances
	jz	short found
	cmp	ecx,100h	; file entries are within 100h bytes of another
	ja	short get_second
	mov	ebx,ecx 	; ebx is distance between the two
	mov	edx,eax 	; edx is location of the last 'CON\0'
	jmp	short get_third

found:
	mov	edx,ecx 	; move file table size to dx for file closing
	mov	esi, offset32 handles
	mov	ecx, 10
close_file_loop:		; close the file for each handle
	mov	ebx,[esi]
	mov	[ebp.client_AX],3E00h
	mov	[ebp.client_BX],bx
	mov	eax,21h
	VMMCall Exec_Int
	add	esi,4
	loop	close_file_loop
	mov	[SFTsize],edx		; Size of SFT entry
	clc
CSFTSzexit:
	push	eax			; Save possible error message pointer
	pushfd				; Save carry state
	mov	eax,[CSFTSzBseg]
	or	eax,eax
	jz	short CSFTSzNoBFree
	VMMCall _Free_Temp_V86_Data_Area
CSFTSzNoBFree:
	VMMCall End_Nest_Exec
	popfd				; Recover carry state
	pop	eax			; Recover possible error message
	End_Touch_1st_Meg
	ret

CSFTSzErrMem:
	mov	eax, offset32 Insuff_Mem_DOS_Err
	jmp	short CSFTSzErr

CSFTSzErrDOS:
	mov	eax, offset32 Unsupported_DOS_Err
	cmp	[CON_SFT_Count],10
	je	short CSFTSzErr
	mov	eax, offset32 Unsupported_DOS_SFT
CSFTSzErr:
	mov	esi, offset32 handles
	mov	ecx, 10
	push	eax
close_file_loop2:			; close the file for each handle
	mov	ebx,[esi]
	mov	[ebp.client_AX],3E00h
	mov	[ebp.client_BX],bx
	mov	eax,21h
	VMMCall Exec_Int
	add	esi,4
	loop	close_file_loop2
	pop	eax
IFDEF DEBUG
	test	[DM_D_QFlag],DM_DQ_Aa
	jz	short FooBeec
	debug_out "Error unsupported DOS Compute_SFT_Size"
FooBeec:
ENDIF
	stc
	jmp	DEBFAR CSFTSzexit

find_con:
	cmp	edi,80000h
	jae	short not_found
	xor	eax,eax
	mov	al, [find_string]
try_again:
	mov	ecx,80000h
	sub	ecx,edi
	cld
	repnz	scasb 		; search for the first letter ('C')
	jz	short continue
	mov	eax,-2
	jmp	short temp_ret

continue:
	mov	ecx,3
	mov	esi, offset32 find_string+1
	cld
	repz	cmpsb		; search for the next three letters
	jnz	short find_con
	lea	eax,[edi-4]	  ; return the string's location in ax
temp_ret:
	ret

not_found:
	mov	eax,-1
	ret

EndProc Compute_SFT_size

;******************************************************************************
;
;   Chk_OEM_DOS_Inst_Tbl
;
;   DESCRIPTION:
;	Issue the old WIN386 2.X Int 2F to see if the running DOS has an
;	instance table for WIN386 in it.
;
;	This routine uses a table in the OEM DOS data area to fill in the
;	instance data. See the EQUs in IVDMM.INC for equates for the
;	OEM info. The table is found by the following procedure:
;
;	Issue:	Int 2Fh, AH = 16h, AL = 03h,
;	Return: if AX = 05248h, then DS:SI points to start of Instance Table
;
;	Note: In the OEM DOS data table, the segment value 0002h is used to
;	represent the DOS code segment and will be converted by Win386 to the
;	actual segment value.
;
;	The OEM Instance table looks like this:
;
;	+--------------------------------------+
;	| Segment of DOS BIOS data area (Word) |
;	+--------------------------------------+
;	| Offset of MS Stack Table (Word)      |
;	+--------------------------------------+
;	| Count of instance items (Word)       |
;	+--------------------------------------+
;	| Segment of instance item 1 (Word)    |
;	+--------------------------------------+
;	| Offset of instance item 1 (Word)     |
;	+--------------------------------------+
;	| Size of instance item 1 (Word)       |
;	+--------------------------------------+
;	| Segment of instance item 2 (Word)    |
;	+--------------------------------------+
;	| Offset of instance item 2 (Word)     |
;	+--------------------------------------+
;	| Size of instance item 2 (Word)       |
;	+--------------------------------------+
;	|		   .		       |
;	+		   .		       +
;	|		   .		       |
;	+--------------------------------------+
;	| Segment of instance item n (Word)    |
;	+--------------------------------------+
;	| Offset of instance item n (Word)     |
;	+--------------------------------------+
;	| Size of instance item n (Word)       | (maximum of 20h entries)
;	+--------------------------------------+
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX == 0, if instance table not present, else
;	EAX != 0, instance data filled in with OEM data, and
;		  ESI points to start of OEM_Inst_Data
;
;   USES:
;	ALL but SEGS
;
;------------------------------------------------------------------------------
BeginProc Chk_OEM_DOS_Inst_Tbl

	VMMCall Begin_Nest_V86_Exec
	VMMcall Get_Cur_VM_Handle
	mov	ebp, [ebx.CB_Client_Pointer]

	mov	[ebp.client_AX],(W386_Int_Multiplex SHL 8) OR MW3_ReqInstTbl
	mov	eax,2Fh
	VMMCall Exec_Int			; If there AX = "RH" and
						;  DS:SI points to table
	movzx	eax,[ebp.client_AX]
	movzx	esi,[ebp.client_DS]
	movzx	ebx,[ebp.client_SI]
	shl	esi,4
	add	esi,ebx

	cmp	eax, "RH"			; Q: Signature ok?
	jne	short CODexitNO 	       ;  N: exit

	cld
	mov	edi, offset32 OEM_Inst_Data
	mov	al, [Major_DOS_Version]
	mov	[edi.DV_VerNumMaj], al		; Set DOS major version
	mov	al, [Minor_DOS_Version]
	mov	[edi.DV_VerNumMin], al		; Set DOS minor version
	lodsw
	or	eax,eax
	jnz	short SetBiosSeg
	mov	eax,070h
SetBiosSeg:
	mov	[edi.DV_SegBase], ax		; Set DOS Data base seg
	xor	eax,eax
	lodsw
	mov	[edi.DV_StackOff], eax		; Set DOS Stack offset

	xor	eax,eax
	lodsw
	cmp	eax, MaxInstItems
	jbe	short COD0
	mov	eax, MaxInstItems
COD0:
	mov	ecx, eax
	jecxz	short CODexitNO
	mov	edi, offset32 OEM_3x_Inst
CODlp:						; Transfer the tables
	xor	eax,eax
	lodsw
	cmp	eax, 2				; Q: DOS code segment default?
	jne	short COD1			;  N: cont
	mov	eax, [DOS_Start_Segment]	;  Y: substitute DOS segment
COD1:
	stosw					; Store segment
	lodsw
	stosw					; Store offset
	lodsw
	stosw					; Store size
	mov	eax, ALWAYS_Field
	stosw					; Store status
	mov	[OEM_Inst_Tbl_ptr], edi 	; Flag that we got stuff
	loop	CODlp
	mov	[edi.DBI_len], Last_Inst_Field

	mov	esi, offset32 OEM_Inst_Data	; Set return
	xor	eax, eax			; Set successful flag
	dec	eax
CODexit:
	VMMCall End_Nest_Exec
	ret

CODexitNO:
	xor	eax,eax
	jmp	short CODexit

EndProc Chk_OEM_DOS_Inst_Tbl

;******************************************************************************
;
;   GetZenithInstanceData
;
;
;   DESCRIPTION:
;	Follow the pointers to the Instance data table in the
;	Zenith DOS BIOS. Prepare the local tables with the data found
;	there.
;
;	This routine uses a table in the Zenith BIOS to fill in the
;	instance data. See the EQUs in IVDMM.INC for equates for the
;	Zenith info. The table is found by the following procedure:
;
;	1) Pick up the offset of the Zenith Information Table at offset
;	   0 (ZenithConfigPtr) in the Zenith BIOS (generally at 70:0)
;	2) Entry 0FH (WIN386InstanceData) in this table is the pointer
;	   to the Zenith 386 Windows Instance Data Table.
;
;
;	The Zenith 386 Windows Instance Data Table is structured as follows:
;
;	--------------------------------------
;	| Offset of MS Stack Variables (Word)|
;	--------------------------------------
;	| Count of instance items (Word)     |
;	--------------------------------------
;	| Offset of instance item 1 (Word)   |
;	--------------------------------------
;	| Size of instance item 1 (Word)     |
;	--------------------------------------
;	| Offset of instance item 2 (Word)   |
;	--------------------------------------
;	| Size of instance item 2 (Word)     |
;	--------------------------------------
;	|		 .		     |
;	-		 .		     -
;	|		 .		     |
;	--------------------------------------
;	| Offset of instance item n (Word)   |
;	--------------------------------------
;	| Size of instance item n (Word)     |
;	--------------------------------------
;
;   ENTRY:
;	Assumes Zenith BIOS has been identified.
;	ESI - pointer to DOS Version table to fill in
;
;   EXIT:
;	Instance data filled in with Zenith data
;
;   USES:
;	flags
;
;------------------------------------------------------------------------------
BeginProc GetZenithInstanceData

	push	eax
	push	ebx
	push	ecx
	push	esi

	movzx	edx,[esi.DV_SegBase]		; Get the BIOS segment
	mov	eax,edx
	shl	eax,4

	Begin_Touch_1st_Meg

	movzx	ebx,word ptr [eax.ZenithConfigPtr] ; Get the location of the config table
	movzx	ebx,word ptr [eax.ebx+WIN386InstanceData]   ; Get the location of the WIN instance data table
	add	ebx,eax

	movzx	eax,word ptr [ebx]		; Get stack location
	add	ebx,2
	mov	[esi.DV_StackOff],eax

	movzx	ecx,word ptr[ebx]		; Get the count of non-sharable items
IFDEF DEBUG
	cmp	ecx,ZenithVariableInstanceMax
	jbe	short ZIM10
	debug_out "Zenith Variable length Exceeded"
ZIM10:
ENDIF
	add	ebx,2
	mov	esi,offset32 ZenithVariableInstanceData    ; Get ready to fill in local data
ZInstance:
	mov	[esi.DBI_seg],dx	; Fill segment into local instance table
	movzx	eax,word ptr [ebx]
	mov	[esi.DBI_off],ax	; Fill offset into local instance table
	movzx	eax,word ptr [ebx+2]
	mov	[esi.DBI_len],ax	; Fill length into local instance table
	add	ebx,4
	mov	[esi.DBI_status],ALWAYS_Field	; Always swap this data
	add	esi,size DV_BIOS_Inst_Record	; Get next entry into table
	loop	ZInstance			; Do it again

	End_Touch_1st_Meg

	pop	esi
	pop	ecx
	pop	ebx
	pop	eax
	ret

GetZenithInstanceData	endp

;******************************************************************************
;
;   CatTest
;
;   DESCRIPTION:
;	This procedure is used by SetDOSBIOSId to determine which category
;	the DOS/BIOS fits into.  This is used to determine
;	the DOS_BIOS_OEM type.	It will always return the category in AL
;	and the.  If AL returns 0 then the DOS/BIOS could not be determined.
;
;	The procedure uses two tables.	The first table contains offsets into
;	the second table.  This table must be pointed to by ESI upon entry to
;	the proceudre.	It's structure is:
;
;	    Category ID (Byte)
;	    OFFSET to category test table (dWord)
;	    ... (Repeat for next ID and Offset to next test table)
;	    ... (Next ID & Offset)
;	    ...
;	    0 byte to end category test table (end of all tests)
;
;	The table for each category test is a list of test instructions and
;	parameters.  The following is a summary of these instructions:
;
;	    EndTest (0) 	-- End of test table, machine type determined
;	    StringCompare (2)	-- Compares string of bytes to string at an
;				   absolute memory address.  This test takes
;				   four parameters (in order): Offset (word),
;				   Segment (word), String Length (byte),
;				   String (String Length bytes).
;
;	For each category in table do
;	    For each test in category test table do
;		Perform test & abort if test fails
;		If all tests passed then return category type (AL)
;	If no matching category then return AL = 0
;
;   ENTRY:
;	[ESI] = Table of category tests
;
;   EXIT:
;	AL = Category ID
;
;   USES:
;	ALL but SEGS,EBP
;
;******************************************************************************

BeginProc CatTest

CategoryLoop:
	mov	al,[esi]	     ; AL = Category type
	or	al,al
	jz	short EndCatTest    ; If category type = 0 then quit testing

	inc	esi		    ; [ESI] = Offset of test table
	push	esi		    ; Save ESI so can start with next category
	mov	esi,[esi]	    ; [ESI] = Test instruction table

DoNextTest:
	mov	ah,[esi]	    ; AH = Test type
	inc	esi		    ; ESI points to 1st param of test

	or	ah,ah
	jnz	short TestMachineID ; If not end of test then perfom next test

	pop	esi		    ; Finished tests for current category so
	jmp	short EndCatTest    ; return current category ID in AL

TestMachineID:			    ; Machine ID instruction test
;;;; TEST 1 IS NOT USED!!!!
;;;;	    cmp     ah,MachineID
;;;;	    jne     short TestStringCompare
;;;;
;;;;	    mov     ah,[si]		; AH = Machine ID
;;;;	    cmp     ah,bl		; Q: Do machine IDs match
;;;;	    jne     short WrongCategory ;    N: Wrong category
;;;;	    inc     si			;    Y: Increment past ID byte
;;;;	    jmp     short DoNextTest	;	and Do the next test for category

TestStringCompare:		    ; Compare strings instruction test
	cmp	ah,StringCompare
	jne	short Test3

	mov	edi,[esi]	    ; EDI = Offset of string
	add	esi,4

	mov	ecx,[esi]	    ; ECX = # characters to compare
	add	esi,4		    ; [ESI] = 1st char of string

	Begin_Touch_1st_Meg
	cld			    ; Be sure to auto-increment
	repe	cmpsb		    ; Q: Do strings match
	End_Touch_1st_Meg
	jne	short WrongCategory ;	 N:  Then wrong category
	jmp	short DoNextTest    ;	 Y:  Do the next test for this category

Test3:
	nop			    ; *** Put next test here ***

WrongCategory:
	pop	esi		    ; Restore pointer to category table
	add	esi,4		    ; Increment to next category
	jmp	CategoryLoop	    ; And test for that category

EndCatTest:
	ret

EndProc CatTest


;******************************************************************************
;
;   SetDOSBIOSId
;
;   DESCRIPTION:
;	Set DOS version and DOS/BIOS type
;
;   ENTRY:
;	None
;
;   EXIT:
;	Major_DOS_Version and Minor_DOS_Version
;	DOS_OEM_Number -- The OEM number returned by DOS function 30h
;	DOS_BIOS_OEM -- An internally defined OEM number for the DOS
;
;   USES:
;	ALL but SEGS,EBP
;
;------------------------------------------------------------------------------

BeginProc SetDOSBIOSId

	VMMCall Get_Machine_Info

	mov	[Major_DOS_Version],ah
	mov	[Minor_DOS_Version],al
	mov	[DOS_OEM_Number],bh

	cmp	bh,0FFh 		; Q: MS DOS Packaged Product?
	je	short SMI_Chk_ATT	;   Y: Double check it
	mov	al,bh			; Assume OEM number was correct
	cmp	al,DON_IBM_Compaq	; Q: Someone trying to look like IBM?
	jnz	short SMI_PP		;   N: Nope, must be OK
	mov	esi,offset32 DosBiosTypeTable
	call	CatTest 		; Test for DOS BIOS type
	jmp	short SMI_PP

SMI_Chk_ATT:
	mov	esi,offset32 DosBiosTypeTable
	call	CatTest 		; Test for DOS BIOS type
	cmp	al, 0			; Q: Did we find a known offender?
	jne	short SMI_PP		;  Y: use resultant DBO
	mov	al, DBO_MSPackagedProduct ; N: use Packaged product
SMI_PP:
	mov	[DOS_BIOS_OEM],al


	ret

EndProc SetDOSBIOSId


;******************************************************************************
;
;   AllocInstanceStruc
;
;   DESCRIPTION:
;	Allocate a standard instance structure for _AddInstanceItem
;	on the heap
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry Clear
;	    ESI -> Instance structure
;	      InstLink fields zeroed
;	Carry Set
;	    Instance structure could not be allocated
;
;   USES:
;	EAX, EDX, ESI, FLAGS
;
;------------------------------------------------------------------------------
BeginProc AllocInstanceStruc

	push	ecx
	push	ebx
	push	edi
AISAllo:
	mov	esi,[InstHpCurrLoc]
	or	esi,esi
	jz	short AISAllocHp
	mov	eax,esi
	add	eax,SIZE InstDataStruc
	cmp	eax,[InstHpLimit]
	ja	short AISAllocHp
	mov	[InstHpCurrLoc],eax
;; Don't need this because block is HeapZeroInited
;;	  mov	  [esi.InstLinkF],0
;;	  mov	  [esi.InstLinkB],0
AISOk:
	clc
AISExit:
	pop	edi
	pop	ebx
	pop	ecx
	ret

AISAllocHp:
	xor	eax,eax
	mov	[InstHpCurrLoc],eax
	mov	[InstHpLimit],eax
	mov	esi,offset32 InstHeapHArray
	mov	ecx,MAXHEAPINSTH
AISFndLP:
	cmp	dword ptr [esi],0
	jz	short AISHHnd
	add	esi,4
	loop	AISFndLP
	debug_out "AllocInstanceStruc ran out of InstHeapHArray"
AISErr:
	stc
	jmp	short AISExit

AISHHnd:
; esi is spot in InstHeapArray to put heap handle
	mov	ebx,SIZE InstDataStruc
	mov	eax,NUMINSTBLOCK
	mul	ebx
	cmp	eax,4096-4		; Heap allows this many?
	ja	short AISComputeMax
AISBCnt:
	mov	edi,eax

	VMMCALL _HeapAllocate,<edi,HeapZeroInit>
	or	eax,eax
IFDEF DEBUG
	jnz	short AIS10
	debug_out "AllocInstanceStruc HeapAllocate failed"
AIS10:
ENDIF
	jz	short AISErr
	mov	[InstHpCurrLoc],eax
	mov	[esi],eax
	add	eax,edi 		; Pointer to end of block
	mov	[InstHpLimit],eax
	jmp	AISAllo

AISComputeMax:
	xor	edx,edx
	mov	eax,4096-4
	div	ebx			; EAX is # of structs in MAX heap alloc
	mul	ebx			; EAX is # of bytes in this many structs
	jmp	short AISBCnt

EndProc AllocInstanceStruc


;******************************************************************************
;
;   _Get_OEM_Inst_Data
;
;   DESCRIPTION:
;	Process Instance.386 file.
;
;   ENTRY:
;	SS:EBP -> Client frame for Begin_Nest_V86_Exec
;	Minor_DOS_Version Set
;	Major_DOS_Version Set
;
;   EXIT:
;	EAX == TRUE
;	    Instance info found
;	    OEM_Inst_Data table filled in with info
;
;	EAX == FALSE
;	    Instance info not found
;
;	    o No Instance.386 file
;	    o Data for DOS version not in Instance.386
;
;   USES:
;	'C' Standard
;
;------------------------------------------------------------------------------

BeginProc _Get_OEM_Inst_Data

	push	esi
	push	edi
	push	ebx
    ;
    ; Open INSTANCE.386 file
    ;
	mov	edi,offset32 IFileFnameBuf
	mov	edx,offset32 IFileName

	VMMcall OpenFile

IFDEF DEBUG
	jnc	short GID20
	debug_out "Open INSTANCE.386 failed _Get_OEM_Inst_Data"
GID20:
ENDIF
	jc	GIDFail 		; No file
	mov	[IFileHandle],eax
    ;
    ; Allocate low mem buf for INT 21 calls
    ;
	VMMCall _Allocate_Temp_V86_Data_Area,<MAXIFILESZ,0>
	or	eax,eax
IFDEF DEBUG
	jnz	short GID10
	debug_out "_Allocate_Temp_V86_Data_Area failed _Get_OEM_Inst_Data"
GID10:
ENDIF
	jz	GIDFailClose
	mov	edi,eax 		; lAddr to EDI for copy
	shr	eax,4			; Convert lAddr to SEG
	mov	[IFileBufseg],eax
	mov	[IFilePtr],edi
    ;
    ; Read in file
    ;
	mov	[ebp.client_AX],3F00h
	mov	eax,[IFileBufseg]
	mov	[ebp.client_DS],ax
	mov	[ebp.client_DX],0
	mov	ebx,[IFileHandle]
	mov	[ebp.client_BX],bx
	mov	[ebp.client_CX],MAXIFILESZ
	mov	eax,21h
	VMMCall Exec_Int

	movzx	eax,[ebp.client_AX]
	bt	[ebp.client_FLAGS],CF_BIT
IFDEF DEBUG
	jnc	short GID30
	debug_out "Read INSTANCE.386 failed _Get_OEM_Inst_Data"
GID30:
ENDIF
	jc	GIDFailClose		; Couldn't read file

	cmp	eax,MAXIFILESZ
IFDEF DEBUG
	jb	short GID40
	debug_out "MAXIFILESZ to small _Get_OEM_Inst_Data"
GID40:
ENDIF
	jae	GIDFailClose		; File to big!!!!

	or	eax,eax
IFDEF DEBUG
	jnz	short GID50
	debug_out "Read 0 bytes! _Get_OEM_Inst_Data"
GID50:
ENDIF
	jz	GIDFailClose		; didn't read anything!!!
	mov	[IFileSize],eax

	mov	ebx,[IFileHandle]
	mov	[ebp.client_AX],3E00h
	mov	[ebp.client_BX],bx
	mov	eax,21h

	VMMCall Exec_Int

chk_ver:
	mov	al,20h
FindVer:
	or	al,al
	jz	GIDFail
	cmp	al,'['
	jz	short GotVer
GetLineChar:
	call	get_IFilechar
	cmp	al,';'			; Comment?
	jnz	short FindVer		; No
	call	ScanToIFlEOL		; read rest of line
	or	al,al
	jz	GIDFail
	jmp	short GetLineChar

GotVer:
	call	getIfileNum10
	testreg eax,0FFFFFF00h
	jnz	short chk_ver
	cmp	al,[Major_DOS_Version]
	jnz	short chk_ver
	call	get_IFilechar
	or	al,al
	jz	GIDFail
	cmp	al,'.'
	jnz	short chk_ver
	call	getIfileNum10
	testreg eax,0FFFFFF00h
	jnz	short chk_ver
	cmp	al,[Minor_DOS_Version]
	jnz	short chk_ver
GetItem:
	call	ScanToIFlEOL			; read rest of line
	or	al,al
	jz	short ItemsDone
	call	getIfileNum16
	cmp	eax,1
	jne	short StdItem
	mov	esi, offset32 OEM_Inst_Data
	call	getIfileNum16
	or	ax,ax
	jnz	short SetBiosSeg2
	mov	ax,070h
SetBiosSeg2:
	mov	[esi.DV_SegBase], ax
	call	getIfileNum16
	mov	[esi.DV_StackOff], eax
	jmp	short GetItem

StdItem:
	inc	eax
	jz	short GetItem
	dec	eax
	mov	ebx,eax
	call	get_IFilechar
	or	al,al
	jz	short ItemsDone
	cmp	al,':'
	jnz	short GetItem
	push	ebx			; Seg of item
	call	getIfileNum16
	push	eax			; Offset of item
	call	getIfileNum16		; EAX is size
	pop	ebx			; EBX is offset
	pop	edx			; EDX is segment
	mov	ecx,edx
	or	ecx,ebx
	or	ecx,eax
	jz	short ItemsDone
	call	Update_Inst_Tbl
	jmp	short GetItem

ItemsDone:
	mov	esi, offset32 OEM_Inst_Data
	mov	al, [Minor_DOS_Version]
	mov	ah, [Major_DOS_Version]
	mov	[esi.DV_VerNumMin], al	; Finish dummying up Table
	mov	[esi.DV_VerNumMaj], ah

	VMMCall _Free_Temp_V86_Data_Area

	mov	eax,TRUE
GIDDone:
	pop	ebx
	pop	edi
	pop	esi
	ret

GIDFailClose:
	mov	ebx,[IFileHandle]
	mov	[ebp.client_AX],3E00h
	mov	[ebp.client_BX],bx
	mov	eax,21h

	VMMCall Exec_Int

GIDFail:
	mov	eax,[IFileBufseg]
	or	eax,eax
	jz	short GIDNoFree

	VMMCall _Free_Temp_V86_Data_Area

GIDNoFree:
	mov	eax,FALSE
	jmp	short GIDDone

EndProc _Get_OEM_Inst_Data


;*****************************************************
;
; get_IFilechar
;
; DESCRIPTION:
;	GetChar routine for INSTANCE.386 file
;
; ENTRY:
;	None
;
; EXIT:
;	AL = next char from INSTANCE.386 file
;	   == 0 if at EOF
;
; USES:
;	FLAGS,EAX
;
;====================================================

BeginProc get_IFilechar

	xor	al,al
	cmp	[IFileSize],0
	jz	short getcDone
	mov	eax,[IFilePtr]
	Begin_Touch_1st_Meg
	mov	al,byte ptr [eax]
	End_Touch_1st_Meg
	inc	[IFilePtr]
	dec	[IFileSize]
getcDone:
	ret

EndProc get_IFilechar

;*****************************************************
;
; unget_IFilechar
;
; DESCRIPTION:
;	UnGetChar routine for INSTANCE.386 file Puts the
;	previously read char back. NOTE THAT YOU HAD BETTER
;	NOT CALL THIS IF YOU ARE ALREADY AT THE START!!!!!!
;
; ENTRY:
;	None
;
; EXIT:
;	None
;
; USES:
;	FLAGS
;
;====================================================

BeginProc unget_IFilechar

	dec	[IFilePtr]
	inc	[IFileSize]
	ret

EndProc unget_IFilechar

;*****************************************************
;
; ScanToIFlEOL
;
; DESCRIPTION:
;	Read chars out of INSTANCE.386 starting at the
;	current position till we get to the start of
;	the next line in the file
;
; ENTRY:
;	None
;
; EXIT:
;	AL == 0 if reached EOF
;
; USES:
;	FLAGS,EAX
;
;====================================================

BeginProc ScanToIFlEOL

	call	get_IFilechar
	or	al,al
	jz	short ScnDone
	cmp	al,0Dh
	jnz	short ChkLF
FiddleEnd:
	call	get_IFilechar
	or	al,al
	jz	short ScnDone
	cmp	al,0Dh
	jz	short ScnDone
	cmp	al,0Ah
	jz	short ScnDone
	call	unget_IFilechar
ScnDone:
	ret

ChkLF:
	cmp	al,0Ah
	jz	short FiddleEnd
	jmp	short ScanToIFlEOL

EndProc ScanToIFlEOL

;*****************************************************
;
; getIfileNum10
;
; DESCRIPTION:
;	Read a base 10 number from INSTANCE.386
;	This routine skips over leading garbage till
;	it hits a numeric digit, CR, LF, or EOF.
;
; ENTRY:
;	None
;
; EXIT:
;	EAX = Number read
;	    == -1 if no number was read
;
; USES:
;	FLAGS,EAX,EBX,ECX
;
;====================================================

BeginProc getIfileNum10

	xor	ecx,ecx
	dec	ecx
SKipLeadLp:
	call	get_IFilechar
	or	al,al
	jz	short GetN10Done
	cmp	al,0Dh
	jz	short GetN10Done
	cmp	al,0Ah
	jz	short GetN10Done
	cmp	al,'0'
	jb	short SKipLeadLp
	cmp	al,'9'
	ja	short SKipLeadLp
	xor	ecx,ecx
	jmp	short GotFrstChr

GetNLp:
	call	get_IFilechar
GotFrstChr:
	or	al,al
	jz	short GetN10Done
	cmp	al,'0'
	jb	short GetN10PutBack
	cmp	al,'9'
	ja	short GetN10PutBack
	sub	al,'0'
	movzx	ebx,al
	mov	eax,10
	mul	ecx
	add	eax,ebx
	mov	ecx,eax
	jmp	short GetNLp

GetN10PutBack:
	call	unget_IFilechar
GetN10Done:
	mov	eax,ecx
	ret

EndProc getIfileNum10

;*****************************************************
;
; getIfileNum16
;
; DESCRIPTION:
;	Read a base 16 (hex) number from INSTANCE.386
;	This routine skips over leading garbage till
;	it hits a numeric digit, CR, LF, or EOF.
;
; ENTRY:
;	None
;
; EXIT:
;	EAX = Number read
;	    == -1 if no number was read
;
; USES:
;	FLAGS,EAX,EBX,ECX
;
;====================================================

BeginProc getIfileNum16

	xor	ecx,ecx
	dec	ecx
SKipLeadLp2:
	call	get_IFilechar
	or	al,al
	jz	short GetN16Done
	cmp	al,0Dh
	jz	short GetN16Done
	cmp	al,0Ah
	jz	short GetN16Done
	cmp	al,'0'
	jb	short SKipLeadLp2
	cmp	al,'9'
	jbe	short StartNum
	or	al,20h
	cmp	al,'a'
	jb	short SKipLeadLp2
	cmp	al,'f'
	ja	short SKipLeadLp2
StartNum:
	xor	ecx,ecx
	jmp	short GotFrstChr2

GetNLp2:
	call	get_IFilechar
GotFrstChr2:
	or	al,al
	jz	short GetN16Done
	cmp	al,'0'
	jb	short GetN16PutBack
	cmp	al,'9'
	jbe	short ProcDig1
	or	al,20h
	cmp	al,'a'
	jb	short GetN16PutBack
	cmp	al,'f'
	ja	short GetN16PutBack
	sub	al,'a'-10
	jmp	short GotDig

ProcDig1:
	sub	al,'0'
GotDig:
	movzx	eax,al
	shl	ecx,4
	add	ecx,eax
	jmp	short GetNLp2

GetN16PutBack:
	call	unget_IFilechar
GetN16Done:
	mov	eax,ecx
	ret

EndProc getIfileNum16

;;;;
;;;; Some old dead code that should be Kept around for posterity
;;;;
;;;; Magic: dw	    3BC3h
;;;;
;;;;	     push    ds
;;;;	     pop     es
;;;;	     mov     bx,word ptr [DaBingle]
;;;;	     inc     bx
;;;;	     mov     ax,word ptr [DaSysI+1Ah]
;;;;	     or      ax,ax
;;;;	     jnz     short DaFini
;;;;	     mov     word ptr [DaBingle],bx
;;;;	     jmp     short DaFinished
;;;;
;;;;
;;;;	     push    ds
;;;;	     pop     es
;;;;	     mov     bx,word ptr [DaBingle]
;;;;	     inc     bx
;;;;	     mov     ax,word ptr [DaSysI+1Ah]
;;;;	     test    bx,DaNTw
;;;;	     jnz     Fooey1d
;;;; Fooey1a:
;;;;	     or      ax,ax
;;;; Fooey1b:
;;;;	     jnz     DaFini
;;;; Fooey1c:
;;;;	     mov     word ptr [DaBingle],bx
;;;;	     jmp     short DaFinished
;;;; Fooey1d:
;;;;	     mov     ax,word ptr [DaCnt+14h]
;;;;	     cmp     ax,[DaDS]
;;;;	     jmp     short Fooey1b
;;;;


;******************************************************************************
;
;   Update_Inst_Tbl
;
;   DESCRIPTION:
;	This routine builds an instance table from the INSTANCE.386 file
;	entries
;
;   ENTRY:
;	EAX is size
;	EBX is offset
;	EDX is segment
;
;   EXIT:
;	OEM Instance Table entry made and ptr updated
;
;   USES:
;	Flags
;
;------------------------------------------------------------------------------

BeginProc Update_Inst_Tbl

	pushad
	mov	ebx, [OEM_Inst_Tbl_ptr]
	cmp	ebx, offset32 Max_OEM_Inst_Tbl_Sz
IFDEF DEBUG
	jb	short UITD10
	debug_out "Overflowed OEM_Inst_Tbl Update_Inst_Tbl"
UITD10:
ENDIF
	jae	short UITexit		    ; Ignore too much data
	mov	eax,[esp.Pushad_EDX]
	cmp	eax, 2			    ; Q: DOS code segment default?
	jne	short UIM0		    ;  N: cont
	mov	eax, [DOS_Start_Segment]    ;  Y: substitute DOS segment
UIM0:
	mov	[ebx.DBI_seg], ax
	mov	eax, [esp.Pushad_EBX]
	mov	[ebx.DBI_off], ax
	mov	eax, [esp.Pushad_EAX]
	mov	[ebx.DBI_len], ax
	mov	[ebx.DBI_status],ALWAYS_Field	; Always swap this data
	add	ebx, size DV_BIOS_Inst_Record
	mov	[OEM_Inst_Tbl_ptr], ebx
	mov	[ebx.DBI_len], Last_Inst_Field
UITexit:
	popad
	ret

EndProc Update_Inst_Tbl

VxD_ICODE_ENDS

	END
