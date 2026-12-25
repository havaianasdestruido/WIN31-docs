;/******************************************************************************
;/* Module Name:
;/*  Xrop.inc
;/* Description:
;/*  This include file is used by BoardBlt.asm
;/*  It contains the data defining the sequence of operations to apply in order
;/*  to produce 3 term ROP blits.
;/* Programmer:
;/*  G.Thulbourn
;/* Date:
;/*  14/2/90
;/* Change Activity:
;/*  <B010<  PRH - 20/6/91   ROPs 0 and 256 are now performed without the use
;/*                          of a brush.
;/*
;/******************************************************************************



;First some equates to make the typing a little easier:

        bk          equ     0h     ;<B010< blackness
        wh          equ     0Fh    ;<B010< whiteness


        sr          equ     013h   ;overpaint
        srn         equ     01ch   ;overpaint not
        sa          equ     011h   ;a  and  b
        sna         equ     014h   ;!a and  b
        san         equ     01eh   ;
        nsa         equ     012h   ;
        so          equ     017h   ;a  or   b
        sno         equ     01dh   ;
        son         equ     018h   ;
        nso         equ     01bh   ;
        sx          equ     016h   ;a  xor  b
        snx         equ     019h
        sxn         equ     019h
        nsx         equ     019h

;<B010<        pb          equ     020h
;<B010<        pw          equ     02fh
        np          equ     02ah
        pr          equ     023h   ;overpaint
        prn         equ     02ch   ;overpaint not
        pa          equ     021h   ;a  and  b
        pna         equ     024h   ;!a and  b
        pan         equ     02eh   ;
        npa         equ     022h   ;
        po          equ     027h   ;a  or   b
        pno         equ     02dh   ;
        pon         equ     028h   ;
        npo         equ     02bh   ;
        px          equ     026h   ;a  xor  b
        pnx         equ     029h
        pxn         equ     029h
        npx         equ     029h

        da          equ     041h   ;a  and  b
        dna         equ     044h   ;!a and  b
        dan         equ     04eh   ;
        nda         equ     042h   ;
        do          equ     047h   ;a  or   b
        dno         equ     04dh   ;
        don         equ     048h   ;
        ndo         equ     04bh   ;
        dxo         equ     046h   ;a  xor  b
        dnx         equ     049h
        dxn         equ     049h
        dsx         equ     049h


;And here are our "operand-present" flags (the actual equated values are in
;BOARDBLT.ASM):


SrcPresent      equ     10h     ; Indicate that Srce is used during this op
PatternPresent  equ     20h     ; Indicate that Pattern is used during this op
DstCopyPresent  equ     40h     ; Indicate that Dest copy is used during this op

        S       equ     SrcPresent
        P       equ     PatternPresent
        D       equ     DstCopyPresent
        PS      equ     P OR S
        SD      equ     S OR D
        PD      equ     P OR D
        SPD     equ     S OR P OR D



; This half of the table contains 3 bytes for each ROP code from
; 0..7Fh.  The 'second' half of the ROPs use the same entries as the
; first half, but add a trailing NOT
; Each ROP contains an entry of a pointer to the parse string for that
; ROP and a byte containing its length and flags indicating what
; operands are involved in the operation

ROP_TABLE       label   byte
        dw      DataOFFSET ROP0
        db      ROP0Len                   ;<B010< No flags for this ROP
;<B010<        db      ROP0Len OR P
        dw      DataOFFSET ROP1
        db      ROP1Len OR PS
        dw      DataOFFSET ROPP2
        db      ROPP2Len OR SPD
        dw      DataOFFSET ROP3
        db      ROP3Len OR PS
        dw      DataOFFSET ROP4
        db      ROP4Len OR PS
        dw      DataOFFSET ROP5
        db      ROP5Len OR P
        dw      DataOFFSET ROP6
        db      ROP6Len OR PS
        dw      DataOFFSET ROP7
        db      ROP7Len OR PS
        dw      DataOFFSET ROP8
        db      ROP8Len OR PS
        dw      DataOFFSET ROP9
        db      ROP9Len OR PS
        dw      DataOFFSET ROPA
        db      ROPALen OR P
        dw      DataOFFSET ROPB
        db      ROPBLen OR PS
        dw      DataOFFSET ROPC
        db      ROPCLen OR PS
        dw      DataOFFSET ROPD
        db      ROPDLen OR PS
        dw      DataOFFSET ROPE
        db      ROPELen OR PS
        dw      DataOFFSET ROPF
        db      ROPFLen OR P
        dw      DataOFFSET ROP10
        db      ROP10Len OR PS
        dw      DataOFFSET ROP11
        db      ROP11Len OR S
        dw      DataOFFSET ROP12
        db      ROP12Len OR PS
        dw      DataOFFSET ROP13
        db      ROP13Len OR PS
        dw      DataOFFSET ROP14
        db      ROP14Len OR SPD
        dw      DataOFFSET ROP15
        db      ROP15Len OR SPD
        dw      DataOFFSET ROP16
        db      ROP16Len OR SPD
        dw      DataOFFSET UNIMPLEMENTED        ; (ROP 17)
        db      0
        dw      DataOFFSET UNIMPLEMENTED        ; (ROP 18)
        db      0
        dw      DataOFFSET ROP19
        db      ROP19Len OR SPD
        dw      DataOFFSET ROP1A
        db      ROP1ALen OR SPD
        dw      DataOFFSET ROP1B
        db      ROP1BLen OR SPD
        dw      DataOFFSET ROP1C
        db      ROP1CLen OR PS
        dw      DataOFFSET ROP1D
        db      ROP1DLen OR SPD
        dw      DataOFFSET ROP1E
        db      ROP1ELen OR PS
        dw      DataOFFSET ROP1F
        db      ROP1FLen OR PS
        dw      DataOFFSET ROP20
        db      ROP20Len OR PS
        dw      DataOFFSET ROP21
        db      ROP21Len OR PS
        dw      DataOFFSET ROP22
        db      ROP22Len OR S
        dw      DataOFFSET ROP23
        db      ROP23Len OR PS
        dw      DataOFFSET UNIMPLEMENTED        ; (ROP 24)
        db      0
        dw      DataOFFSET ROP25
        db      ROP25Len OR SPD
        dw      DataOFFSET ROP26
        db      ROP26Len OR SPD
        dw      DataOFFSET ROP27
        db      ROP27Len OR SPD
        dw      DataOFFSET ROP28
        db      ROP28Len OR SPD
        dw      DataOFFSET ROP29
        db      ROP29Len OR SPD
        dw      DataOFFSET ROP2A
        db      ROP2ALen OR SPD
        dw      DataOFFSET UNIMPLEMENTED        ; (ROP 2B)
        db      0
        dw      DataOFFSET ROP2C
        db      ROP2CLen OR PS
        dw      DataOFFSET ROP2D
        db      ROP2DLen OR PS
        dw      DataOFFSET ROP2E
        db      ROP2ELen OR PS
        dw      DataOFFSET ROP2F
        db      ROP2FLen OR PS
        dw      DataOFFSET ROP30
        db      ROP30Len OR PS
        dw      DataOFFSET ROP31
        db      ROP31Len OR PS
        dw      DataOFFSET ROP32
        db      ROP32Len OR PS
        dw      DataOFFSET ROP33
        db      ROP33Len OR S
        dw      DataOFFSET ROP34
        db      ROP34Len OR PS
        dw      DataOFFSET ROP35
        db      ROP35Len OR PS
        dw      DataOFFSET ROP36
        db      ROP36Len OR PS
        dw      DataOFFSET ROP37
        db      ROP37Len OR PS
        dw      DataOFFSET ROP38
        db      ROP38Len OR PS
        dw      DataOFFSET ROP39
        db      ROP39Len OR PS
        dw      DataOFFSET ROP3A
        db      ROP3ALen OR PS
        dw      DataOFFSET ROP3B
        db      ROP3BLen OR PS
        dw      DataOFFSET ROP3C
        db      ROP3CLen OR PS
        dw      DataOFFSET ROP3D
        db      ROP3DLen OR PS
        dw      DataOFFSET ROP3E
        db      ROP3ELen OR PS
        dw      DataOFFSET ROP3F
        db      ROP3FLen OR PS
        dw      DataOFFSET ROP40
        db      ROP40Len OR PS
        dw      DataOFFSET ROP41
        db      ROP41Len OR SPD
        dw      DataOFFSET UNIMPLEMENTED        ; (ROP 42)
        db      0
        dw      DataOFFSET ROP43
        db      ROP43Len OR PS
        dw      DataOFFSET ROP44
        db      ROP44Len OR S
        dw      DataOFFSET ROP45
        db      ROP45Len OR SPD
        dw      DataOFFSET ROP46
        db      ROP46Len OR SPD
        dw      DataOFFSET ROP47
        db      ROP47Len OR PS
        dw      DataOFFSET ROP48
        db      ROP48Len OR PS
        dw      DataOFFSET ROP49
        db      ROP49Len OR SPD
        dw      DataOFFSET ROP4A
        db      ROP4ALen OR SPD
        dw      DataOFFSET ROP4B
        db      ROP4BLen OR PS
        dw      DataOFFSET ROP4C
        db      ROP4CLen OR PS
        dw      DataOFFSET UNIMPLEMENTED        ; (ROP 4D)
        db      0
        dw      DataOFFSET ROP4E
        db      ROP4ELen OR SPD
        dw      DataOFFSET ROP4F
        db      ROP4FLen OR PS
        dw      DataOFFSET ROP50
        db      ROP50Len OR P
        dw      DataOFFSET ROP51
        db      ROP51Len OR SPD
        dw      DataOFFSET ROP52
        db      ROP52Len OR SPD
        dw      DataOFFSET ROP53
        db      ROP53Len OR PS
        dw      DataOFFSET ROP54
        db      ROP54Len OR SPD
        dw      DataOFFSET ROP55
        db      ROP55Len OR P
        dw      DataOFFSET ROP56
        db      ROP56Len OR SPD
        dw      DataOFFSET ROP57
        db      ROP57Len OR SPD
        dw      DataOFFSET ROP58
        db      ROP58Len OR SPD
        dw      DataOFFSET ROP59
        db      ROP59Len OR SPD
        dw      DataOFFSET ROP5A
        db      ROP5ALen OR P
        dw      DataOFFSET ROP5B
        db      ROP5BLen OR SPD
        dw      DataOFFSET ROP5C
        db      ROP5CLen OR SPD
        dw      DataOFFSET ROP5D
        db      ROP5DLen OR SPD
        dw      DataOFFSET ROP5E
        db      ROP5ELen OR SPD
        dw      DataOFFSET ROP5F
        db      ROP5FLen OR P
        dw      DataOFFSET ROP60
        db      ROP60Len OR PS
        dw      DataOFFSET ROP61
        db      ROP61Len OR SPD
        dw      DataOFFSET ROP62
        db      ROP62Len OR SPD
        dw      DataOFFSET ROP63
        db      ROP63Len OR PS
        dw      DataOFFSET ROP64
        db      ROP64Len OR SPD
        dw      DataOFFSET ROP65
        db      ROP65Len OR SPD
        dw      DataOFFSET ROP66
        db      ROP66Len OR S
        dw      DataOFFSET ROP67
        db      ROP67Len OR SPD
        dw      DataOFFSET ROP68
        db      ROP68Len OR SPD
        dw      DataOFFSET ROP69
        db      ROP69Len OR PS
        dw      DataOFFSET ROP6A
        db      ROP6ALen OR SPD
        dw      DataOFFSET ROP6B
        db      ROP6BLen OR SPD
        dw      DataOFFSET ROP6C
        db      ROP6CLen OR PS
        dw      DataOFFSET ROP6D
        db      ROP6DLen OR SPD
        dw      DataOFFSET ROP6E
        db      ROP6ELen OR SPD
        dw      DataOFFSET ROP6F
        db      ROP6FLen OR PS
        dw      DataOFFSET ROP70
        db      ROP70Len OR PS
        dw      DataOFFSET UNIMPLEMENTED        ; (ROP 71)
        db      0
        dw      DataOFFSET ROP72
        db      ROP72Len OR SPD
        dw      DataOFFSET ROP73
        db      ROP73Len OR PS
        dw      DataOFFSET ROP74
        db      ROP74Len OR SPD
        dw      DataOFFSET ROP75
        db      ROP75Len OR SPD
        dw      DataOFFSET ROP76
        db      ROP76Len OR SPD
        dw      DataOFFSET ROP77
        db      ROP77Len OR S
        dw      DataOFFSET ROP78
        db      ROP78Len OR PS
        dw      DataOFFSET ROP79
        db      ROP79Len OR SPD
        dw      DataOFFSET ROP7A
        db      ROP7ALen OR SPD
        dw      DataOFFSET ROP7B
        db      ROP7BLen OR PS
        dw      DataOFFSET ROP7C
        db      ROP7CLen OR PS
        dw      DataOFFSET ROP7D
        db      ROP7DLen OR SPD
        dw      DataOFFSET UNIMPLEMENTED        ; (ROP 7E)
        db      0
        dw      DataOFFSET ROP7F
        db      ROP7FLen OR SPD



; The second half of the table contains the parse strings for the ROPs
; 0..7Fh.  These indicate the sequence of mixes used in generating
; a particular Raster Operation


UNIMPLEMENTED           db      0
  ; Certain ROPs can not easily be implemented when you are only allowed to
  ; have one dest buffer. The ones that require extra intermediate buffers
  ; are not implemented.... yet!


ROP0    db              bk              ;<B010<
;<B010< ROP0    db              pb              ; Is this efficient?
ROP0Len         equ     $-ROP0

ROP1    db              so, pon
ROP1Len         equ     $-ROP1

ROPP2    db             sr,pon,da
ROPP2Len        equ     $-ROPP2

ROP3    db              sr,pon
ROP3Len         equ     $-ROP3

ROP4    db              pon,sa
ROP4Len         equ     $-ROP4

ROP5    db              pon
ROP5Len         equ     $-ROP5

ROP6    db              sxn,pon
ROP6Len         equ     $-ROP6

ROP7    db              sa,pon
ROP7Len         equ     $-ROP7

ROP8    db              pna,sa
ROP8Len         equ     $-ROP8

ROP9    db              sx,pon
ROP9Len         equ     $-ROP9

ROPA    db              pna
ROPALen         equ     $-ROPA

ROPB    db              nsa,pon
ROPBLen         equ     $-ROPB

ROPC    db              sr,pna
ROPCLen         equ     $-ROPC

ROPD    db              sna,pon
ROPDLen         equ     $-ROPD

ROPE    db              son,pon
ROPELen         equ     $-ROPE

ROPF    db              prn
ROPFLen         equ     $-ROPF

ROP10   db              son,pa
ROP10Len        equ     $-ROP10

ROP11   db              son
ROP11Len        equ     $-ROP11

ROP12   db              pxn,son
ROP12Len        equ     $-ROP12

ROP13   db              pa,son
ROP13Len        equ     $-ROP13

ROP14   db              sr,pxn,don
ROP14Len        equ     $-ROP14

ROP15   db              sr,pa,don
ROP15Len        equ     $-ROP15

ROP16   db              sr,pan,da,sx,px
ROP16Len        equ     $-ROP16


ROP19   db              sr,pan,da,sxn
ROP19Len        equ     $-ROP19

ROP1A   db              sr,pa,do,px
ROP1ALen        equ     $-ROP1A

ROP1B   db              sr,px,da,sxn
ROP1BLen        equ     $-ROP1B

ROP1C   db              pa,so,px
ROP1CLen        equ     $-ROP1C

ROP1D   db              px,sa,dxn
ROP1DLen        equ     $-ROP1D

ROP1E   db              so,px
ROP1ELen        equ     $-ROP1E

ROP1F   db              so,pan
ROP1FLen        equ     $-ROP1F

ROP20   db              sna,pa
ROP20Len        equ     $-ROP20

ROP21   db              px,son
ROP21Len        equ     $-ROP21

ROP22   db              sna
ROP22Len        equ     $-ROP22

ROP23   db              npa,son
ROP23Len        equ     $-ROP23


ROP25   db              sr,pan,da,pxn
ROP25Len        equ     $-ROP25

ROP26   db              sr,pa,do,sx
ROP26Len        equ     $-ROP26

ROP27   db              sr,pxn,do,sx
ROP27Len        equ     $-ROP27

ROP28   db              sr,px,da
ROP28Len        equ     $-ROP28

ROP29   db              sr,pa,do,sx,pxn
ROP29Len        equ     $-ROP29

ROP2A   db              sr,pan,da
ROP2ALen        equ     $-ROP2A


ROP2C   db              so,pa,sx
ROP2CLen        equ     $-ROP2C

ROP2D   db              nso,px
ROP2DLen        equ     $-ROP2D

ROP2E   db              px,so,px
ROP2ELen        equ     $-ROP2E

ROP2F   db              nso,pan
ROP2FLen        equ     $-ROP2F

ROP30   db              srn,pa
ROP30Len        equ     $-ROP30

ROP31   db              pna,son
ROP31Len        equ     $-ROP31

ROP32   db              so,po,sx
ROP32Len        equ     $-ROP32

ROP33   db              srn
ROP33Len        equ     $-ROP33

ROP34   db              sa,po,sx
ROP34Len        equ     $-ROP34

ROP35   db              sxn,po,sx
ROP35Len        equ     $-ROP35

ROP36   db              po,sx
ROP36Len        equ     $-ROP36

ROP37   db              po,san
ROP37Len        equ     $-ROP37

ROP38   db              po,sa,px
ROP38Len        equ     $-ROP38

ROP39   db              npo,sx
ROP39Len        equ     $-ROP39

ROP3A   db              sx,po,sx
ROP3ALen        equ     $-ROP3A

ROP3B   db              npo,san
ROP3BLen        equ     $-ROP3B

ROP3C   db              sr,px
ROP3CLen        equ     $-ROP3C

ROP3D   db              son,po,sx
ROP3DLen        equ     $-ROP3D

ROP3E   db              sna,po,sx
ROP3ELen        equ     $-ROP3E

ROP3F   db              sr,pan
ROP3FLen        equ     $-ROP3F

ROP40   db              nsa,pa
ROP40Len        equ     $-ROP40

ROP41   db              sr,px,don
ROP41Len        equ     $-ROP41


ROP43   db              san,pa,sxn
ROP43Len        equ     $-ROP43

ROP44   db              nsa
ROP44Len        equ     $-ROP44

ROP45   db              srn,pa,don
ROP45Len        equ     $-ROP45

ROP46   db              pa,so,dxo
ROP46Len        equ     $-ROP46

ROP47   db              px,sa,pxn
ROP47Len        equ     $-ROP47

ROP48   db              px,sa
ROP48Len        equ     $-ROP48

ROP49   db              pa,so,dxo,pxn
ROP49Len        equ     $-ROP49

ROP4A   db              so,pa,dxo
ROP4ALen        equ     $-ROP4A

ROP4B   db              sno,px
ROP4BLen        equ     $-ROP4B

ROP4C   db              pan,sa
ROP4CLen        equ     $-ROP4C


ROP4E   db              sr,px,do,px
ROP4ELen        equ     $-ROP4E

ROP4F   db              sno,pan
ROP4FLen        equ     $-ROP4F

ROP50   db              npa
ROP50Len        equ     $-ROP50

ROP51   db              sr,pna,don
ROP51Len        equ     $-ROP51

ROP52   db              sa,po,dxo
ROP52Len        equ     $-ROP52

ROP53   db              sx,pa,sxn
ROP53Len        equ     $-ROP53

ROP54   db              sr,pon,don
ROP54Len        equ     $-ROP54

ROP55   db              np              ; Is this efficient?
ROP55Len        equ     $-ROP55

ROP56   db              sr,po,dxo
ROP56Len        equ     $-ROP56

ROP57   db              sr,po,dan
ROP57Len        equ     $-ROP57

ROP58   db              sr,po,da,px
ROP58Len        equ     $-ROP58

ROP59   db              srn,po,dxo
ROP59Len        equ     $-ROP59

ROP5A   db              px
ROP5ALen        equ     $-ROP5A

ROP5B   db              son,po,dxo
ROP5BLen        equ     $-ROP5B

ROP5C   db              sx,po,dxo
ROP5CLen        equ     $-ROP5C

ROP5D   db              srn,po,dan
ROP5DLen        equ     $-ROP5D

ROP5E   db              nsa,po,dxo
ROP5ELen        equ     $-ROP5E

ROP5F   db              pan
ROP5FLen        equ     $-ROP5F

ROP60   db              sx,pa
ROP60Len        equ     $-ROP60

ROP61   db              sa,po,sx,dxn
ROP61Len        equ     $-ROP61

ROP62   db              po,sa,dxo
ROP62Len        equ     $-ROP62

ROP63   db              pno,sx
ROP63Len        equ     $-ROP63

ROP64   db              sr,po,da,sx
ROP64Len        equ     $-ROP64

ROP65   db              sr,pno,dxo
ROP65Len        equ     $-ROP65

ROP66   db              sx
ROP66Len        equ     $-ROP66

ROP67   db              sr,pon,do,sx
ROP67Len        equ     $-ROP67

ROP68   db              son,po,sx,dxn
ROP68Len        equ     $-ROP68

ROP69   db              sx,pxn
ROP69Len        equ     $-ROP69

ROP6A   db              sr,pa,dxo
ROP6ALen        equ     $-ROP6A

ROP6B   db              sr,po,da,sx,pxn
ROP6BLen        equ     $-ROP6B

ROP6C   db              pa,sx
ROP6CLen        equ     $-ROP6C

ROP6D   db              po,sa,dxo,pxn
ROP6DLen        equ     $-ROP6D

ROP6E   db              srn,po,da,sx
ROP6ELen        equ     $-ROP6E

ROP6F   db              sxn,pan
ROP6FLen        equ     $-ROP6F

ROP70   db              san,pa
ROP70Len        equ     $-ROP70


ROP72   db              sr,px,do,sx
ROP72Len        equ     $-ROP72

ROP73   db              pno,san
ROP73Len        equ     $-ROP73

ROP74   db              px,so,dxo
ROP74Len        equ     $-ROP74

ROP75   db              sr,pno,dan
ROP75Len        equ     $-ROP75

ROP76   db              srn,pa,do,sx
ROP76Len        equ     $-ROP76

ROP77   db              san
ROP77Len        equ     $-ROP77

ROP78   db              sa,px
ROP78Len        equ     $-ROP78

ROP79   db              so,pa,sx,dxn
ROP79Len        equ     $-ROP79

ROP7A   db              nso,pa,dxo
ROP7ALen        equ     $-ROP7A

ROP7B   db              pxn,san
ROP7BLen        equ     $-ROP7B

ROP7C   db              sno,pa,sx
ROP7CLen        equ     $-ROP7C

ROP7D   db              sr,pxn,dan
ROP7DLen        equ     $-ROP7D


ROP7F   db              sr,pa,dan
ROP7FLen        equ     $-ROP7F

total           equ     $-ROP0

