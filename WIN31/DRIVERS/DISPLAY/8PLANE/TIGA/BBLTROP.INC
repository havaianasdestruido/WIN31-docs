;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: BBLTROP.INC                                                     ;
;                                                                        ;
;------------------------------------------------------------------------;
;  03/23/91 - Added nohost bit - MAD                                     ;
;  04/23/91 - Changed 0x00 & 0xFF to DEST only  - MAD                    ;
;------------------------------------------------------------------------;
page +
;
;
;First some equates to make the typing a little easier:
;
n               equ     01h
TrailNot        equ     81h

;
;
;And here are our "operand-present" flags (the actual equated values are in
;BOARDBLT.ASM):
;
S               equ     SrcPresent
P               equ     PatternPresent
D               equ     DstPresent
TN              equ     TrailingNotPresent
SB              equ     S OR P
SD              equ     S OR D
SN              equ     S OR TN
PD              equ     P OR D
PN              equ     P OR TN
DN              equ     D OR TN
SPD             equ     S OR P OR D
SPN             equ     S OR P OR TN
SPDN            equ     S OR P OR D OR TN
;
;
public  BBltRopTable
BBltRopTable    label   byte
        db      D
        db      SPDN
        db      SPD
        db      SPN
        db      SPD
        db      PN
        db      SPN
        db      SPN
        db      SPD
        db      SPN
        db      PD
        db      SPN
        db      SB
        db      SPDN
        db      SPN
        db      PN
        db      SB
        db      SN
        db      SPDN
        db      SPDN
        db      SPDN
        db      SPDN
        db      SPD
        db      SPDN
        db      SPD
        db      SPDN
        db      SPD
        db      SPDN
        db      SPD
        db      SPDN    + NoHostBlit
        db      SB
        db      SPN
        db      SPD
        db      SPDN
        db      SD
        db      SPN
        db      SPD
        db      SPDN
        db      SPD
        db      SPD
        db      SPD
        db      SPDN
        db      SPD
        db      SPDN
        db      SB
        db      SB
        db      SPD
        db      SPN
        db      SB
        db      SPDN
        db      SPD
        db      SN
        db      SB
        db      SB
        db      SPD
        db      SPN
        db      SB
        db      SB
        db      SB
        db      SPN
        db      SB
        db      SB
        db      SPD
        db      SPN
        db      SB
        db      SPDN
        db      SPD
        db      SPN
        db      S
        db      SPDN
        db      SPD
        db      SPN
        db      SB
        db      SPDN
        db      SPD
        db      SPD
        db      SB
        db      SPDN
        db      SPD
        db      SPDN
        db      P
        db      SPDN
        db      SPD
        db      SPN
        db      SPDN
        db      TN
        db      SPD
        db      SPDN
        db      SPD
        db      SPD
        db      P
        db      SPD
        db      SPD
        db      SPDN
        db      SPD
        db      PN
        db      SB
        db      SPDN
        db      SPD
        db      SPD
        db      SPD
        db      SPD
        db      S
        db      SPD
        db      SPDN
        db      SPN
        db      SPD
        db      SPDN
        db      SPD
        db      SPDN
        db      SPD
        db      SPN
        db      SB
        db      SPDN
        db      SPD
        db      SPDN
        db      SPD
        db      SPDN
        db      SPD
        db      SN
        db      SB
        db      SPDN
        db      SPD
        db      SPN
        db      SPD
        db      SPDN
        db      SPD
        db      SPDN
;
