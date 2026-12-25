;/* define IDs for machines and displays.

;------------------------------------------------------------------------------
;
;        Machine Data values used by MachineTest
;
;------------------------------------------------------------------------------

; These equates match the #defines because these will be the values returned
; when the MachineTest function is called.

;
; Machine detection:  Machine ID equates  
;

DEFAULT_MACHINE   equ   1
AST_386_486       equ   2      ; Specific
ATT_PC            equ   3      ; STR_CMP
EVEREX_386_25     equ   4      ; Specific
HP_PC             equ   5      ; STR_CMP
IBMPS2_70P        equ   6      ; INT15_C0
IBMPS2_L40SX      equ   7      ; INT15_C0
NCR_386SX         equ   8      ; Specific
NEC_PM_SX_PLUS    equ   9      ; STR_CMP
NEC_PROSPEED      equ   10     ; Specific
TOSHIBA_1200XE    equ   11     ; STR_CMP
TOSHIBA_1600      equ   12     ; STR_CMP
TOSHIBA_5200      equ   13     ; STR_CMP
ZENITH_386        equ   14     ; STR_CMP
ATT_NSX20         equ   15     ; STR_CMP
APM               equ   16     ; Not implemented
APM_SL            equ   17     ; Not implemented

;   STANDARD ROM BIOS MACHINE TYPES used in ROM_BIOS_Machine_ID

IBM_PCAT          equ      0FCh
IBM_PCAT_SUB1     equ      000h
IBM_PCAT_SUB2     equ      001h
IBM_PS2_50_SUB    equ      004h
IBM_PS2_60_SUB    equ      005h
IBM_PS2_30        equ      0FAh
IBM_PS2_80        equ      0F8h
IBM_PS2_30_SUB    equ      000h
IBM_PS2_80_SUB    equ      000h
IBM_PS2_80_SUB2   equ      001h
IBM_PS2_25        equ      0FAh
IBM_PS2_25_SUB    equ      001h
IBM_PS2_70        equ      0f8h
IBM_PS2_70_SUB    equ      004h
IBM_PS2_70_SUB2   equ      009h
IBM_PS2_70_SUBP   equ      00Bh
IBM_PS2_L40SX_M   equ      0F8h
IBM_PS2_L40SX_SM  equ      023h

; These table entries determine what type of test will take place. ie test
; machine ID, do a string compare at an absolute location or end the test.

EndTest           equ      0
MachineID         equ      1
StringCompare     equ      2

; Ok, here are the various display ID's needed and returned from the 
; hardtest.asm detection module

; Display ID's. These are returned from the GetDisplayID() func

UNKNOWN_DISPLAY   equ      0d 
COMPAQ_PLASMA     equ      1d 
ATT_VDC400_MONO   equ      2d 
IBMCGA            equ      3d 
HPMULTIMODE       equ      4d 
VGA               equ      5d 
GAD_8514          equ      6d 
CTVGA             equ      7d 
HERC_HIRES_MONO   equ      8d 
EGA_128K          equ      9d 
EGA_192K          equ      10d
EGA_256K          equ      11d
VIDEO7VGA         equ      12d
VGA_MONO          equ      13d
COMPAQ_AGB        equ      14d
TIGA_CD           equ      15d
IBM_XGA           equ      16d
COMPAQ_AVGA       equ      17d

WIN286_ONLY       equ      17d    ;* Display types above this are 286 only.

EGA_64K           equ      18d
MCGA              equ      19d
EGAHIRES_MONO     equ      20d

EGA_COLOR         equ      21d

; Mouse ID's returned by GetMouseType().
;
; n.b., values 1 through 5 should not be changed or reassigned.  They match
; the return values from the mouse driver INT 33h's function 36.

UNKNOWN_MOUSE     equ      0     ; Don't know whether or not a mouse is
                                 ; installed...
NO_MOUSE          equ      1     ; No mouse installed.
MSPS2_MOUSE       equ      2
LT_MOUSE          equ      3
HP_MOUSE          equ      4

; ID Values for the various networks we detect. These are the values that
; are returned from the GetNetID(); function call.
;
UNKNOWN_NET       equ      0
MS_NET            equ      1
LANMAN_NET        equ      2
NOVELL_NET        equ      3
BANYAN_NET        equ      4
PCLP              equ      5

; Display ID's These are returned from the low level VideoAdapter() func

CGA               equ      1
EGACOLOR          equ      4
FAILED            equ     -1

; Hard disk ID's returned from GetHardDiskType().

HD_OTHER          equ      0
HD_WDCTRL         equ      1


if 0

/*
/* define IDs for machines, displays and Mice */

/* Machine IDs for Win 3.0. An explanation is needed here. The function
   fnGetMachineID will return an ID number 0 - N where N is the last define
   below. The ID values that are greater that the 286-386 cutoff value will
   onle have revelence if we are installing win386. Otherwise the values 
   greater that the cutoff will map to ID 1. */

#define DEFAULT_MACHINE       1
#define AST_386_486           2 
#define ATT_PC                3
#define EVEREX_386_25         4
#define HP_PC                 5
#define IBMPS2_70P            6
#define IBMPS2_L40SX          7
#define NCR_386SX             8
#define NEC_PM_SX_PLUS        9
#define NEC_PROSPEED          10
#define TOSHIBA_1200XE        11
#define TOSHIBA_1600          12
#define TOSHIBA_5200          13
#define ZENITH_386            14
#define APM                   15
#define APM_SL                16


/* Display ID's. These are returned from the GetDisplayID() func */

#define UNKNOWN_DISPLAY       0 
#define COMPAQ_PLASMA         1 
#define ATT_VDC400_MONO       2 
#define IBMCGA                3 
#define HPMULTIMODE           4 
#define VGA                   5 
#define GAD_8514              6 
#define CTVGA                 7 
#define HERC_HIRES_MONO       8 
#define EGA_128K              9 
#define EGA_192K              10
#define EGA_256K              11
#define VIDEO7VGA             12
#define VGA_MONO              13
#define COMPAQ_AGB            14
#define TIGA_CD               15
#define IBM_XGA               16
#define COMPAQ_AVGA           17

#define WIN286_ONLY           17  // Display types above this are 286 only.

#define EGA_64K               18
#define MCGA                  19
#define EGAHIRES_MONO         20

#define EGA_COLOR             21

/* Display ID's These are returned from the low level VideoAdapter() func */

#define CGA                   1
#define FAILED               -1

/* Hard disk ID's returned from GetHardDiskType(). */

#define HD_OTHER              0
#define HD_WDCTRL             1

/* Memory amounts returned from the EGAmemory() func. */

#define MEM_64K               0
#define MEM_128K              1
#define MEM_192K              2
#define MEM_256K              3

/* Keyboard types returned from GetKeybID() function. */

#define UNKNOWN_KEYB          0
#define OLI_83KEY             1
#define OLI_102KEY            2
#define OLI_86KEY             3
#define OLI_A101_102KEY       4
#define XT_83KEY              5
#define ATT_302               6
#define PCAT_ENHANCED         7
#define PCAT_86KEY            8
#define PCXT_84KEY            9
#define HP_DIN                10

/* ID Values for the various networks we detect. These are the values that
   are returned from the GetNetID(); function call. */

#define UNKNOWN_NET           0
#define MS_NET                1
#define LANMAN_NET            2
#define NOVELL_NET            3
#define BANYAN_NET            4
#define PCLP                  5

/* Mouse ID's returned by GetMouseType().

   n.b., values 1 through 5 should not be changed or reassigned.  They match
   the return values from the mouse driver INT 33h's function 36.
*/

#define UNKNOWN_MOUSE         0    /* Can't tell whether or not a mouse is
                                      installed... */

#define NO_MOUSE              1    /* Type of mouse installed. */
#define MSPS2_MOUSE           2
#define LT_MOUSE              3
#define HP_MOUSE              4

/* ID for Either-Link MC card. MicroChannel Only. */

#define EITHER_NET            0x6042

/* ID for IBM XGA adapter MC card. MicroChannel Only. */

#define IBM_XGA_ID            0x8FDB

/*
endif
;*/
