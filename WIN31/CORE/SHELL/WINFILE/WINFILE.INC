;****************************************************************************
;*									    *
;*  WINFILE.INC -							    *
;*									    *
;*	Windows File System Assembly Definitions			    *
;*									    *
;****************************************************************************

include cmacros.inc

SelectDisk		equ 0Eh
FCBFindFirstFile	equ 11h
FCBFindNextFile 	equ 12h
FCBDeleteFile		equ 13h
FCBRenameFile		equ 17h
GetCurrentDisk		equ 19h
GetFileSize		equ 23h
GetDTAAddress		equ 2Fh
GetDiskFreeSpace	equ 36h
CreateDir		equ 39h
RemoveDir		equ 3Ah
ChangeCurrentDir	equ 3Bh
CreateFile		equ 3Ch
DeleteFile		equ 41h
GetSetFileAttributes	equ 43h
GetCurrentDir		equ 47h
FindFirstFile		equ 4Eh
FindNextFile		equ 4Fh
RenameFile		equ 56h

ATTR_READWRITE		equ 00h
ATTR_READONLY		equ 01h
ATTR_HIDDEN		equ 02h
ATTR_SYSTEM		equ 04h
ATTR_VOLUME		equ 08h
ATTR_DIR		equ 10h
ATTR_ARCHIVE		equ 20h

BOOTSECSIZE		equ 512

FAT_READ		equ 1
FAT_WRITE		equ 2

WM_FILESYSCHANGE	equ 0034h
LMEM_NODISCARD		equ 0020h
LMEM_NOCOMPACT		equ 0010h
LMEM_FIXED		equ 0000h

; DTASIZE 		equ 24		; WORDS!!!!
DTASIZEWORDS 		equ 22		; WORDS!!!!


;*--------------------------------------------------------------------------*
;*  Structure Definitions						    *
;*--------------------------------------------------------------------------*

; Extended File Control Block structure (for Volume stuff)

EXTFCB		struc
  EFCB_Flag	db  ?			; Should be set to 0FFh
  EFCB_Reserve1 db  5 dup(?)
  EFCB_Attrib	db  ?
  EFCB_Drive	db  ?
  EFCB_Filename db 11 dup(?)
  EFCB_Reserve2 db  5 dup(?)
  EFCB_NewName	db 11 dup(?)
  EFCB_Reserve3 db  9 dup(?)
EXTFCB		ends


; BIOS Parameter Block -

BPB		struc
  BPB_cbSec		dw  ?	    ; Bytes per sector
  BPB_secPerClus	db  ?	    ; Sectors per cluster
  BPB_cSecRes		dw  ?	    ; Reserved sectors
  BPB_cFAT		db  ?	    ; FATS
  BPB_cDir		dw  ?	    ; Root Directory entries
  BPB_cSec		dw  ?	    ; Total number of sectors
  BPB_bMedia		db  ?	    ; Media descriptor
  BPB_secPerFAT 	dw  ?	    ; Sectors per FAT
  BPB_secPerTrack	dw  ?	    ; Sectors per track
  BPB_cHead		dw  ?	    ; Heads
  BPB_cSecHidden	dw  ?	    ; Hidden sectors
BPB		ends


; DOS 4.0 uses Extended BPB in Boot sector. The following struct is
; the  extension part of it.

BPB_EXTENSION	struc
  BPB_EX_cSecHidden_HiWord  dw  ?   ; The high word of no of hidden sectors
  BPB_EX_cTotalSectors	    dd  ?   ; Total sectors, if BPB_cSec is zero
BPB_EXTENSION	ends


; Drive Parameter Block -

DPB		struc
  DPB_drive		db  ? ;	Logical drive number associated with DPB
  			      ; (A=0,B=1,...)
  DPB_unit		db  ? ; Driver unit number of DPB
  DPB_sector_size	dw  ? ; Size of physical sector in bytes
  DPB_cluster_mask	db  ? ; Sectors/Cluster - 1
  DPB_cluster_shift	db  ? ; Log2 of Sectors/Cluster
  DPB_first_FAT 	dw  ? ; Starting record of FATs
  DPB_FAT_count 	db  ? ; Number of FATs for this drive
  DPB_root_entries	dw  ? ; Number of root directory entries
  DPB_first_sector	dw  ? ; First sector of first cluster
  DPB_max_cluster	dw  ? ; Number of clusters on this drive + 1
  DPB_FAT_size		db  ? ; Number of records occupied by one FAT
  			      ; From DOS 4.X, this field is made a WORD
  DPB_dir_sector	dw  ? ; Starting record of directory
  DPB_reserved1 	dd  ? ; Pointer to driver
  DPB_media		db  ? ; Media byte
  DPB_first_access	db  ? ; This is initialised to -1 to force a media
  			      ; check the first time this DPB is used.
  DPB_reserved2 	db  4 DUP (?)
  DPB_next_free		dw  ? ; Cluster # of last allocated cluster
  DPB_free_cnt		dw  ? ; Count of free clusters
  DPB_DOS4_Extra	db  ? ; DPB_FAT_size field is a WORD in DOS 4.X.
  			      ; To compensate for it, we have one extra byte
DPB		ends

; MSDOS Boot Sector -

BOOTSEC 	struc
  BOOT_jump		db  3 DUP (?)		; 3 byte jump
  BOOT_label		db  8 DUP (?)		; OEM name and version
  BOOT_BPB		db  size BPB DUP (?)	; BPB
  BOOT_bootdrive	db  ?			; INT 13h indicator for boot device
			db  BOOTSECSIZE-12-3-size BPB DUP (?)
  BOOT_phydrv		db  ?			; Same as bootdrive, except for 3.2
  BOOT_signature	dw  ?			; Boot sector signature
BOOTSEC 	ends


; MSDOS Boot sector for DOS Versions 4.0 and above

BOOTSEC_DOS4	struc
  BOOT_jump_DOS4	db  3 DUP (?)
  BOOT_label_DOS4	db  8 DUP (?)		; OEM name and version
  BOOT_BPB_DOS4		db  size BPB DUP (?)	; BPB
  BOOT_BPB_extension	db  size BPB_EXTENSION DUP (?) ; Extended BPB
  BOOT_phydrv_DOS4	db  ?
  BOOT_reserved_DOS4	db  ?
  BOOT_ExSignature_DOS4 db  ?
  BOOT_SerialNo_DOS4	dd  ?
  BOOT_VolLabel_DOS4	db  11 DUP (?)  
  BOOT_FATmarker_DOS4	db  8  DUP (?)
  			; This is followed by Boot strap
BOOTSEC_DOS4	ends


;*--------------------------------------------------------------------------*
;*  Global Data and Externs						    *
;*--------------------------------------------------------------------------*

sBegin DATA

externA     __0000h
externA     __ROMBIOS

externB     _VolumeEFCB
externB     _szReservedMarker
externB     _bpbList	    ; Array of known floppy BPBs

externW     _cCluster
externW     _rgiDrive
externW     _rgiInt13Drive
externW     _hwndFrame
externW     _wFATSector     ; The current sector we are filling with FAT entries
externW     _wFATMode	    ; Can be FAT_READ or FAT_WRITE

externD     _lpDTAGlobal

sEnd   DATA

externFP    DOS3Call
