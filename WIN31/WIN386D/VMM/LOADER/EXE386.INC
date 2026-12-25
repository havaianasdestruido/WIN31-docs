
;   Title
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
; 
; 	exe386.inc
; 	Wieslaw Kalkus
; 	5 August 1988
; 
;   Description
; 
; 	Data structure definitions for the OS/2
; 	executable file format (flat model).
; 
;   Modification History
; 
; 	88/08/05	Wieslaw Kalkus	Initial version
;  

ERESWDS =  0010h

EXE_HDR     STRUC
e_magic     DW	?		; magic in same location
e_cblp	    DW	?
e_cp	    DW	?
e_crlc	    DW	?
e_cparhdr   DW	?
e_minalloc  DW	?
e_maxalloc  DW	?
e_ss	    DW	?
e_sp	    DW	?
e_csum	    DW	?
e_cs	    DW	?
e_ip	    DW	?
e_lfarlc    DW	?
e_ovno	    DW	?
e_res	    DW	ERESWDS DUP (?)
e_lfanew    DD	?
EXE_HDR     ENDS

old_magic	    equ 'ZM'

    ;_________________________________________________________________
    ;								      |
    ;								      |
    ;  OS/2 .EXE FILE HEADER DEFINITION - 386 version 0:32	      |
    ;								      |
    ;_________________________________________________________________|
    ;

BITPERWORD	EQU	16
BITPERBYTE	EQU	8
OBJPAGELEN	EQU	4096
E32MAGIC1	EQU	'L'		;New magic number  "LE"
E32MAGIC2	EQU	'E'		;New magic number  "LE"
E32MAGIC 	EQU	0454ch          ;New magic number  "LE" 
E32RESBYTES1 	EQU	0               ;First bytes reserved 
E32RESBYTES2	EQU	4		;Second bytes reserved
E32RESBYTES3	EQU	28		;Third bytes reserved
E32EBO		EQU	000h		;Little Endian Byte Order
E32BEBO 	EQU	001h		;Big Endian Byte Order
E32EWO		EQU	000h		;Little Endian Word Order
E32BEWO 	EQU	001h		;Big Endian Word Order
E32EVEL 	EQU	0		;32-bit EXE format level
E32CPU286	EQU	0001h		;Intel 80286 or upwardly compatibile
E32CPU386	EQU	0002h		;Intel 80386 or upwardly compatibile
E32CPU486	EQU	0003h		;Intel 80486 or upwardly compatibile


E32MAGIC	equ 'EL'
DEV386		equ 4

e32_exe STRUC				;New 32-bit .EXE header
e32_magic	    db 2 DUP(?) 	;Magic number E32_MAGIC
e32_border	    db ?		;The byte ordering for the .EXE
e32_worder	    db ?		;The word ordering for the .EXE
e32_level	    dd ?		;The EXE format level for now = 0
e32_cpu 	    dw ?		;The CPU type
e32_os		    dw ?		;The OS type
e32_ver 	    dd ?		;Module version
e32_mflags	    dd ?		;Module flags
e32_mpages	    dd ?		;Module # pages
e32_startobj	    dd ?		;Object # for instruction pointer
e32_eip 	    dd ?		;Extended instruction pointer
e32_stackobj	    dd ?		;Object # for stack pointer
e32_esp 	    dd ?		;Extended stack pointer
e32_pagesize	    dd ?		;.EXE page size
e32_lastpagesize    dd ?		;Last page size in .EXE
e32_fixupsize	    dd ?		;Fixup section size
e32_fixupsum	    dd ?		;Fixup section checksum
e32_ldrsize	    dd ?		;Loader section size
e32_ldrsum	    dd ?		;Loader section checksum
e32_objtab	    dd ?		;Object table offset
e32_objcnt	    dd ?		;Number of objects in module
e32_objmap	    dd ?		;Object page map offset
e32_itermap	    dd ?		;Object iterated data map offset
e32_rsrctab	    dd ?		;Offset of Resource Table
e32_rsrccnt	    dd ?		;Number of resource entries
e32_restab	    dd ?		;Offset of resident name table
e32_enttab	    dd ?		;Offset of Entry Table
e32_dirtab	    dd ?		;Offset of Module Directive Table
e32_dircnt	    dd ?		;Number of module directives
e32_fpagetab	    dd ?		;Offset of Fixup Page Table
e32_frectab	    dd ?		;Offset of Fixup Record Table
e32_impmod	    dd ?		;Offset of Import Module Name Table
e32_impmodcnt	    dd ?		;Number of entries in Import Module Name Table
e32_impproc	    dd ?		;Offset of Import Procedure Name Table
e32_pagesum	    dd ?		;Offset of Per-Page Checksum Table
e32_datapage	    dd ?		;Offset of Enumerated Data Pages
e32_preload	    dd ?		;Number of preload pages
e32_nrestab	    dd ?		;Offset of Non-resident Names Table
e32_cbnrestab	    dd ?		;Size of Non-resident Name Table
e32_nressum	    dd ?		;Non-resident Name Table Checksum
e32_res2	    db E32RESBYTES2 DUP(?)
e32_debuginfo	    dd ?		;Offset of the debugging information
e32_debuglen	    dd ?		;The length of the debugging info. in bytes
e32_instpreload     dd ?		;Number of instance pages in preload section of .EXE file
e32_instdemand	    dd ?		;Number of instance pages in demand load section of .EXE file
e32_res3	    db E32RESBYTES3-4 DUP(?)  ;Pad structure to 196 bytes
Dev386_Device_ID    dw ?		; only if DEV386 set in e32_os
Dev386_DDK_Version  dw ?		; only if DEV386 set in e32_os
e32_exe ENDS


;
;  Format of E32_MFLAGS(x):
;
;  High word of dword flag field is not used for now
;  Low word has the following format:
;
;  15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0  - bit no
;   |	  |	   | | |     | |   |
;   |	  |	   | | |     | |   +------- Per-Process Library Initialization
;   |	  |	   | | |     | +----------- No Internal Fixups for Module in .EXE
;   |	  |	   | | |     +------------- No External Fixups for Module in .EXE
;   |	  |	   | | +------------------- Incompatible with PM Windowing
;   |	  |	   | +--------------------- Compatible with PM Windowing
;   |	  |	   +----------------------- Uses PM Windowing API
;   |	  +-------------------------------- Module not Loadable
;   +-------------------------------------- Library Module
;



E32NOTP 	EQU	08000h		;Library Module - used as NENOTP
E32NOLOAD	EQU	02000h		;Module not Loadable
E32PMAPI	EQU	00300h		;Uses PM Windowing API
E32PMW		EQU	00200h		;Compatible with PM Windowing
E32NOPMW	EQU	00100h		;Incompatible with PM Windowing
E32NOEXTFIX	EQU	00020h		;NO External Fixups in .EXE
E32NOINTFIX	EQU	00010h		;NO Internal Fixups in .EXE
E32IBINIT	EQU	00004h		;Per-Process Library Initialization
E32APPMASK	EQU	00700h		;Aplication Type Mask



;   RELOCATION DEFINITIONS - RUN-TIME FIXUPS
;  


;   In 32-bit .EXE file run-time relocations are written as varying size
;   records, so we need many size definitions.
;  

RINTSIZE16	EQU 8
RINTSIZE32	EQU 10
RORDSIZE	EQU 8
RNAMSIZE16	EQU 8
RNAMSIZE32	EQU 10
RADDSIZE16	EQU 10
RADDSIZE32	EQU 12



;
;  Format of NR_STYPE(x)
;
;	7 6 5 4 3 2 1 0  - bit no
;	    | | | | | |
;	    | | +-+-+-+--- Source type
;	    | +----------- Fixup to 16:16 alias
;	    +------------- List of source offset follows fixup record
;


NRSTYP		EQU 00fh		;Source type mask
NRSBYT		EQU 000h		;lo byte (8-bits)
NRSSEG		EQU 002h		;16-bit segment (16-bits)
NRSPTR		EQU 003h		;16:16 pointer (32-bits)
NRSOFF		EQU 005h		;16-bit offset (16-bits)
NRPTR48 	EQU 006h		;16:32 pointer (48-bits)
NROFF32 	EQU 007h		;32-bit offset (32-bits)
NRSOFF32	EQU 008h		;32-bit self-relative offset (32-bits)

NRSRCMASK	EQU 00fh		;Source type mask
NRALIAS 	EQU 010h		;Fixup to alias
NRCHAIN 	EQU 020h		;List of source offset follows
					;fixup record, source offset field 
					;in fixup record contains number 
					;of elements in list 


;
;  Format of NR_FLAGS(x) and R32_FLAGS(x):
;
;	7 6 5 4 3 2 1 0  - bit no
;	  | | |   | | |
;	  | | |   | +-+--- Reference type
;	  | | |   +------- Additive fixup
;	  | | +----------- 32-bit Target Offset Flag (1 - 32-bit; 0 - 16-bit)
;	  | +------------- 32-bit Additive Flag (1 - 32-bit; 0 - 16-bit)
;	  +--------------- 16-bit Object/Module ordinal (1 - 16-bit; 0 - 8-bit)
;

NRADD		EQU 004h		;Additive fixup
NRRTYP		EQU 003h		;Reference type mask
NRRINT		EQU 000h		;Internal reference
NRRORD		EQU 001h		;Import by ordinal
NRRNAM		EQU 002h		;Import by name
NRROSF		EQU 003h		;Operating system fixup

NR32BITOFF	EQU 010h		;32-bit Target Offset
NR32BITADD	EQU 020h		;32-bit Additive fixup
NR16OBJMOD	EQU 040h		;16-bit Object/Module ordinal


;   Data structures for storing run-time fixups in linker virtual memory.
; 
;   Each object has a list of Object Page Directories which specify
;   fixups for given page. Each page has its own hash table which is
;   used to detect fixups to the same target.
;  

PAGEPERDIR	EQU 62
LG2DIR		EQU 7


_OBJPAGEDIR STRUC
Obj_next	 dw ?			;Virtual pointer to next dir on list
Obj_ht		 dw PAGEPERDIR DUP(?)	;Pointers to individual hash tables
_OBJPAGEDIR ENDS


;   OBJECT TABLE
;  

o32_obj STRUC				;Flat .EXE object table entry
o32_size	 dd ?			;Object virtual size
o32_base	 dd ?			;Object base virtual address
o32_flags	 dd ?			;Attribute flags
o32_pagemap	 dd ?			;Object page map index
o32_mapsize	 dd ?			;Number of entries in object page map
o32_reserved	 dd ?			;Reserved
o32_obj ENDS



;
;  Format of O32_FLAGS(x)
;
;  High word of dword flag field is not used for now.
;  Low word has the following format:
;
;  15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0  - bit no
;   |  |  |  |	       | | | | | | | | |
;   |  |  |  |	       | | | | | | | | +--- Readable Object
;   |  |  |  |	       | | | | | | | +----- Writeable Object
;   |  |  |  |	       | | | | | | +------- Executable Object
;   |  |  |  |	       | | | | | +--------- Resource Object
;   |  |  |  |	       | | | | +----------- Object is Discardable
;   |  |  |  |	       | | | +------------- Object is Shared
;   |  |  |  |	       | | +--------------- Object has preload pages
;   |  |  |  |	       | +----------------- Object has invalid pages
;   |  |  |  |	       +------------------- Object has zero-filled pages
;   |  |  |  +----------------------------- 16:16 alias required (80x86 specific)
;   |  |  +-------------------------------- Big/Default bit setting (80x86 specific)
;   |  +----------------------------------- Object is conforming for code (80x86 specific)
;   +-------------------------------------- Object I/O privilege level (80x86 specific)
;
;

OBJREAD 	EQU 00001h		;Readable Object
OBJWRITE	EQU 00002h		;Writeable Object
OBJRSRC 	EQU 00008h		;Resource Object
OBJINVALID	EQU 00080h		;Object has invalid pages
OBJZEROFIL	EQU 00100h		;Object has zero-filled pages
OBJALIAS16	EQU 01000h		;16:16 alias required (80x86 specific)
OBJBIGDEF	EQU 02000h		;Big/Default bit setting (80x86 specific)
OBJIOPL 	EQU 08000h		;Object I/O privilege level (80x86 specific)

;   Name these flags differently for EXEHDR.EXE - avoid conflicts with 286 version
;  
OBJDISCARD	EQU	00010h		;Object is Discardable
OBJSHARED	EQU	00020h		;Object is Shared
OBJPRELOAD	EQU	00040h		;Object has preload pages
OBJEXEC 	EQU	00004h		;Executable Object
OBJCONFORM	EQU	04000h		;Object is conforming for code (80x86 specific)

;   Life will be easier, if we keep the same names for the following flags:
;  
NSDISCARD	EQU 00010h		;Object is Discardable
NSMOVE		EQU NSDISCARD		;Moveable object is for sure Discardable
NSSHARED	EQU 00020h		;Object is Shared
NSPRELOAD	EQU 00040h		;Object has preload pages
NSEXRD		EQU 00004h		;Executable Object
NSCONFORM	EQU 04000h		;Object is conforming for code (80x86 specific)



o32_map STRUC				;Object Page Map entry
o32_pageidx	db 3 DUP(?)		;24-bit page # in .EXE file
o32_pageflags	db ?			;Per-Page attributes
o32_map ENDS




VALID		EQU 000h		;Valid Physical Page in .EXE
ITERDATA	EQU 001h		;Iterated Data Page
INVALID 	EQU 002h		;Invalid Page
ZEROED		EQU 003h		;Zero Filled Page


;   RESOURCE TABLE
;  


rsrc32 STRUC				;Resource Table Entry
rsrc_type    db 4 DUP(?)		;Resource type
rsrc_name    db 4 DUP(?)		;Resource name
rsrc_obj     dw ?			;Object number
rsrc_offset  dd ?			;Offset within object
rsrc32 ENDS


;   ENTRY TABLE DEFINITIONS
;  


b32_bundle STRUC
b32_cnt     db ?			;Number of entries in this bundle
b32_type    db ?			;Bundle type
b32_obj     dw ?			;Object number
b32_bundle ENDS 			;Follows entry types


FIXENT16    EQU 3
FIXENT32    EQU 5
GATEENT16   EQU 5



;   BUNDLE TYPES
;  

EMPTY	 	EQU	000h		;Empty bundle 
ENTRY16 	EQU	001h		;16-bit offset entry point
GATE16	 	EQU	002h		;286 call gate (16-bit IOPL) 
ENTRY32 	EQU	003h		;32-bit offset entry point
TYPEINFO 	EQU	080h		;Typing information present flag 

ENTRY32_struc	STRUC
e32_flags	db  ?
e32_offset	dd  ?
ENTRY32_struc	ENDS

;
;  Format for E32_EFLAGS(x)
;
;	7 6 5 4 3 2 1 0  - bit no
;	| | | | | | | |
;	| | | | | | | +--- exported entry
;	| | | | | | +----- uses shared data
;	+-+-+-+-+-+------- parameter word count
;

E32EXPORT	EQU 001h		;Exported entry
E32SHARED	EQU 002h		;Uses shared data
E32PARAMS	EQU 0f8h		;Parameter word count mask
