;******************************************************************************
;
; NAME: DMQSDATA.INC
;
; DESCRIPTION: General include file that defines the data structures and
;              information that is used by the DMQS (Display Mode Query and
;              Set) Extended BIOS function support for the XGA Display
;              Hardware.
;
; CHANGE HISTORY:
;
;    10/08/91 <KJE> - Creation
;
;******************************************************************************

;******************************************************************************
; Constant Definition Area
;******************************************************************************
MAX_REG_MODE_TRIPLETS   EQU   100

;******************************************************************************
; DMQS (Display Mode Query Set) Data Structure based upon the EBIOS
; INT 10h/1Dh return structure.
;******************************************************************************
DMQSStruc struc

   NextOffset   DW  ? ; Offset in bytes to DMQS data for next XGA instance.
   DMQSRes1     DW  ? ;
   DMQSRes2     DB  ? ;
   SlotNumber   DB  ? ; Micro Channel Slot number.
   XGAFLevelID  DB  ? ; XGA Function Level Identifier.
   XGARLevelID  DB  ? ; XGA Resolution Level.
   VendorID     DB  ? ; Vendor Identifier.
   VendorField  DB  ? ; Vendor Defined Field.
   IORegBase    DW  ? ; XGA I/O Register Base.
   MemRegBase   DW  ? ; Location of memory mapped XGA coprocessor registers
                      ;  in system address space. Multiply the value of this
                      ;  field by 10h to get the physical address.
   Meg1Aperture DW  ? ; Location of 1 Meg memory mapped XGA aperture in
                      ;  physical address space. A value of 0 indicates
                      ;  not allocated. Multiply this field by 100000h to get
                      ;  the physical address.
   Meg4Aperture DW  ? ; Location of 4 Meg memory mapped XGA aperture in
                      ;  physical address space. Multiply this field by
                      ;  100000h to get the physical address.
   VRAMBase     DW  ? ; Location of video memory in XGA system address
                      ;  space. Multiply this field by 100000h to get
                      ;  the physical address.
   CompMonID    DW  ? ; Composite monitor ID of the attached monitor.
   VRAMSize     DB  ? ; Amount of VRAM available on the XGA, in multiples
                      ;  of 256K bytes.
   DMQSRes3     DW  ? ;
   DMQSRes4     DW  ? ;
   DMQSRes5     DW  ? ;
   DMQSRes6     DW  ? ;
   DMQSRes7     DB  ? ;

DMQSStruc ends

;******************************************************************************
; MCF (Monitor Configuration File) HEADER data structure used in conjunction
; with the EBIOS DMQS Services
;******************************************************************************
MCFHeaderStruc struc

   DGSHeaderRec  DB 34 DUP(0) ; DGS header data; needed to be recognized
                              ;  as a valid DGS file by the PS/2 Diagnostics
                              ;  program...this 386 code to make this file
                              ;  executable.

   FileSize      DW ?         ; File size (in bytes).

   MCFMonID      DW ?         ; Monitor ID for XGA.

   RevisionLevel DB ?         ; DMQS Monitor Configuration File Revision
                              ;  Level.

   ModeCount     DB ?         ; Number of modes supported by this monitor.

   MonitorType   DW ?         ; Monitor Type
                              ;
                              ;    00h - Mono CRT
                              ;    01h - Color CRT
                              ;    02h - Mono LCD
                              ;    03h - Color LCD

   MilWidth      DW ?         ; Width of screen in millimeters.

   MilHeight     DW ?         ; Height of screen in millimeters.

   MCFHRes1      DW ?         ;
   MCFHRes2      DW ?         ;

MCFHeaderStruc ends

;******************************************************************************
; MCF (Monitor Configuration File) MODE REGISTER TRIPLET data structure used
; in conjunction with the EBIOS DMQS Services. This structure will contain
; the data needed to set the Direct and Indexed registers of the XGA hardware
; in preparing it for a specific mode.
;******************************************************************************
MCFRegSetStruc struc

   RegType       DB ?       ; Register Type
                            ;
                            ;   00h - Direct Access I/O Register
                            ;   01h - Indexed Access I/O Register

   RegIndex      DB ?       ; Register Index from Base I/O
                            ;
                            ;   DIRECT  - 0h thru Fh
                            ;   INDEXED - 0h thru Fh

   RegValue      DB ?       ; Value to be written to the register for
                            ;  setting it into the selected mode.

MCFRegSetStruc ends

;******************************************************************************
; MCF (Monitor Configuration File) MODE data structure used in conjunction
; with the EBIOS DMQS Services.
;******************************************************************************
MCFModeStruc struc

   MCFModeSize   DW ?       ; Length of this structure (including all
                            ;  register setting sequences, which can
                            ;  be of any number).

   ResWidth      DW ?       ; Resolution in the horizontal direction.

   ResHeight     DW ?       ; Resolution in the vertical direction.

   MinImpLvl     DW ?       ; Minimum XGA implementation levels on which
                            ;  this mode is supported (A monitor may be
                            ;  capable of more modes than an earlier
                            ;  adapter implementation may be capable of
                            ;  supporting).

   VendorInfo    DW ?       ; Vendor specific information for unique modes.

   ModeType      DW ?       ; Mode Function Type flags: Normal, Interlaced.

   NextMCFOffset DW ?       ; The offset in bytes to the XGA register
                            ;  mode set data. This offset is based from
                            ;  the beginning of this structure.

   MCFRegSet     DB MAX_REG_MODE_TRIPLETS DUP ((SIZE MCFRegSetStruc) DUP (0))
                            ; Define the array of Mode Setting triplet
                            ;  structures used to set the XGA into the
                            ;  mode specified in this MCF structure.
                            ;  See the definition of the structure type
                            ;  used in defining this array.
MCFModeStruc ends

;******************************************************************************
; The Physical Device Information structure is the structure that will be
; used to pass back the information read in by the DMQS services to the
; XGA Device Driver "Enable" routines. This structure is also defined in
; the related modules which call into the DMQS services.
;******************************************************************************
PhyDevInfo struc

   PdiVramSize    DW ?
   PdiPelsPerInch DW ?
   PdiHorzSize    DW ?
   PdiVertSize    DW ?
   PdiLogicalPels DW ?
   PdiHorzRes     DW ?
   PdiVertRes     DW ?
   PdiBitsPixel   DW ?

PhyDevInfo ends
