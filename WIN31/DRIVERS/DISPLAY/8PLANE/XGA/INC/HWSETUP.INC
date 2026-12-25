PhyDevInfo struc                   ; This Struct Is Owned By The Code Segment
PdiVramSize   dw ?                 ; It Describes A Row Of The 'Secondary Info'
PdiPatchProc  dd ?                 ; Pointer To A Patch Work Routine
PdiEntryIdent dw ?                 ; UNIQUE Patch Identifier
PhyDevInfo ends
;;
;/* The Unique Patch Identifier Equates
;;
Pdi_8503    equ 1
Pdi_8505    equ 2
Pdi_8507    equ 3
Pdi_8512    equ 4
Pdi_8514    equ 5
Pdi_8515    equ 6
Pdi_8604    equ 7
