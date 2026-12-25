;============================================================================
; STRUCTS.INC
;
; Copyright (c) 1991      Logitech Corporation
;
; 06-Nov-1990 -by- Wynn 
; Version 2.00 for release for MouseWare 6.0
;
;============================================================================
;                   C A V E A T  P R O G R A M M E R
;============================================================================
;
;       The assembler does not flag structure errors, ie....
;
;       mov     Struct.bogus, ax
;
;============================================================================
;                       STRUCTURE DECLARATIONS
;============================================================================
;
S_Modifiers     STRUC           ;Interrupt handler dynamic modifiers
Drag            DW      ? 
Swap            DW      ? 
Orient          DW      ? 
BaudRate        DW      ? 
Lefty           DW      ? 
S_Modifiers     ENDS

S_DriverInfo    STRUC           ;Device information available to WinApp
Device          DW      ?
Model           DW      ?
Port            DW      ?
Battery         DW      ?
Channel         DW      ?
Version         DW      ?
Buttons         DW      ?
Hand            DW      ?
xType           DW      ?
Dual            DW      ?
DualInfo        DW      ?
Int33           DW      ? 
S_DriverInfo     ENDS

S_StatusReport  STRUC           ;MouseMan status report (4 bytes)
SByte1          DB      ?
SByte2          DB      ?
SByte3          DB      ?
SByte4          DB      ?
S_StatusReport  ENDS

S_XtendedReport STRUC           ;MouseMan extended status report (7 bytes)
EByte1          DB      ?
EByte2          DB      ?
EByte3          DB      ?
EByte4          DB      ?
EByte5          DB      ?
EByte6          DB      ?
EByte7          DB      ?
EByte8          DB      ?       ;Keep things even!
S_XtendedReport ENDS

COMMENT !
Used for debugging 

S_FileInfo      STRUC           ;Windows file structure
cBytes          DB      ?
fFixedDisk      DB      ?
nErrCode        DW      ?
nEreserved      DB 4   DUP (?)
szPathName      DB 120 DUP (?)
S_FileInfo      ENDS
END COMMENT !

;============================================================================
;                       COMMUNAL STRUCTURE ALLOCATION
;============================================================================
sBegin  Data
        even
COMM    Modifiers:S_Modifiers
COMM    DriverInfo:S_DriverInfo
COMM    StatusReport:S_StatusReport
COMM    XtendedReport:S_XtendedReport
COMMENT !
COMM    FileInfo:S_FileInfo
END COMMENT !
sEnd    Data
;============================================================================
;=================================PVCS======================================
;
;$Header:
;
;$Log:

