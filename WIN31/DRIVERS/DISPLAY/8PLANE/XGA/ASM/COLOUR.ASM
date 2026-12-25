page   60,132
title  Select Colour Routines
SUBTTL IBM Confidential
;/***************************************************************************
;/* Module Name:        Colour.asm
;/*
;/* Description:        This routine will be passed an RGB colour in DL:AX.
;/*                     It will find the closest approximation to the passed
;/*                     colour in our colour table and pass back the RGB
;/*                     intensities in AX:DL and the LUT colour index in DH.
;/*
;/*
;/*
;/* Entry Points:
;/* Publics:            ColourTranslate
;/*                     GetIndexOfRGBFar
;/*                     GetIndexOfRGB
;/*
;/*
;/* Externals:          GetRGBOfIndex
;/*
;/* Local Routines:
;/*
;/* Version: 1.01
;/*
;/* Programmer:         Roger Campbell
;/*
;/* Date:               05-Jan-90
;/*
;/* Change Activity:
;/*                     Mostly unchanged from 8514 driver except for the
;/*                     replacement of the _cstods stuff with something
;/*                     decent.
;/*    <01<  12-3-90  PRH     Removed all reference to ColorFlagTable.
;/*    <20<  26-3-90  RJN     Fixed Palette
;/*
;/***************************************************************************
.286


.xlist
include         CMACROS.INC
include         xdata.INC       ; * changed from 8514.inc
include         xequ.INC        ; *
.list


subttl          Code Area
page +
sBegin          Code
assumes         cs,Code
assumes         ds,nothing

externNP        GetRGBOfIndex           ; in Colorinf.asm

page +
;/*----------------------------------------------------------------------------
;/* Routine Name:       ColourTranslate
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:
;/*
;/*
;/* Variables:          SystemPaletteColors     byte    No. colours in palette
;/*                     WriteEnable             byte
;/*
;/*
;/* Stack Variables:    NONE
;/*
;/* Assumptions:
;/*
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*         AL          Red
;/*         AH          Green
;/*         DL          Blue
;/*
;/* Exit:
;/*      <register>     <description>
;/*         AL       =  RED intensity that we're going to use.
;/*         AH       =  GREEN intensity that we're going to use.
;/*         DL       =  BLUE intensity that we're going to use.
;/*         DH       =  colour index.
;/*
;/*
;/* Code:
;/*
;/*----------------------------------------------------------------------------
cProc           ColourTranslate, <NEAR,PUBLIC>

cBegin
.386
                                        ; <20< removed greyscale code

        push    ds                      ; <20< this is needed because
        push    DataBase                ; <20< we are called from robject
        pop     ds                      ; <20< and ds is not set to data seg
        assumes ds,Data                 ; <20<

        call    GetIndexOfRGB           ; <20< finds index of nearest RGB
                                        ; <20< returns it in DH
CTGetRGBOfIndex:

        mov     al, dh                  ; <20< get the colour index to return
        call    GetRGBOfIndex           ; <20< color index passed in al
                                        ; <20< leaves dh untouched
        pop     ds                      ; <20< restore caller's DS

CTExit:

; At this point AL contains the RED intensity that we're going to use.
;               AH contains the GREEN intensity that we're going to use.
;               DL contains the BLUE intensity that we're going to use.
;               DH contains the colour index.
cEnd

;/*----------------------------------------------------------------------------
;/* Routine Name:       GetIndexOfRGBFar
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Far call entry for GetIndexOfRGB
;/*
;/*
;/* Variables:          NONE
;/*
;/*
;/* Stack Variables:    NONE
;/*
;/* Assumptions:        NONE
;/*
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*         AL          Red
;/*         AH          Green
;/*         DL          Blue
;/*
;/* Exit:
;/*      <register>     <description>
;/*         AL          Logical Index
;/*
;/* Code:
;/*   Set up our data segment
;/*   get the index of the RGB supplied
;/*
;/*----------------------------------------------------------------------------

cProc   GetIndexOfRGBFar, <FAR, PUBLIC>
cBegin  nogen
        push    ds
        push    DataBase
        pop     ds                      ; * changed from  mov  ds,cs:[_cstods]
        call    GetIndexOfRGB
        pop     ds
        ret
cEnd    nogen

;/*----------------------------------------------------------------------------
;/* Routine Name:       GetIndexOfRGB
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Given an RGB set, provide an index of the best fit
;/*                     entry in the palette.
;/*
;/* Variables:          lMinLo          word
;/*                     wIndex          word
;/*                     lMinHi          byte
;/*
;/* Stack Variables:    NONE
;/*
;/* Assumptions:
;/*
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*         AL          Red
;/*         AH          Green
;/*         DL          Blue
;/*
;/*
;/*
;/* Exit:
;/*      <register>     <description>
;/*         AL       =  Logical Index
;/*         CL       =  [SystemPaletteColors] - AL  (only if exact match)
;/*                     otherwise = 0
;/* Used:
;/*      AH,BX,DX,DI,SI,
;/*
;/*
;/* Code:
;/*    FOR ((colour element = 0 TO number of system palette colours) OR
;/*                             ( exact match found )
;/*    {
;/*       Get input table logical colours bl = red; bh = green ; dl = blue
;/*       Match =
;/*       square of MOD(palette red - logical red) +
;/*       square of MOD(palette green - logical green) +
;/*       square of MOD(palette blue - logical blue)
;/*       IF ( Match != 0)
;/*       {
;/*          IF ( error code < previous error code )
;/*             save error number with colour element [ lMinHi | lMinlo | Windex
;/*       }
;/*    }
;/*    number of palette colours - index
;/*    translate index using PhysicalIndexTable
;/*
;/*----------------------------------------------------------------------------

cProc   GetIndexOfRGB, <NEAR, PUBLIC>, <si, di, cx, bx, ax>

        localW  lMinLo
        localW  wIndex
        localB  lMinHi

cBegin
        assumes cs, Code
        assumes ds, Data
        assumes es, nothing

        mov     bx, ax                  ; logical colors are in
        xor     ax, ax                  ; bl: red, bh: green, dl: blue
        dec     ax
        mov     lMinLo, ax              ; initialize error term to some
        mov     lMinHi, al              ; hideously large value (00ffffffh)
        mov     si, DataOFFSET Palette  ; DS:SI-->Physical palette (RGB)
        mov     cx, [SystemPaletteColors]       ; <20< gives 16,20 or 256
        cmp     cl, 20                          ; <20< If 20 (palette manager)
        jne     LetsBoogy                       ; <20< then we will use the
        mov     si, DataOFFSET SystemColors     ; <20< the compact copy of the
                                                ; <20< palette data
LetsBoogy:
        sub     dh, dh                  ; initialize true error to 0
        lodsb                           ;  get physical red into AL
        sub     al, bl                  ; subtract red we want
        ja      SquareRed               ; if the result was negative change
        neg     al                      ; the sign of the difference
SquareRed:
        mul     al                      ; square difference now
        mov     di, ax                  ; and save error squared in di

        lodsb                           ; now do the same thing with green
        sub     al, bh
        ja      SquareGreen
        neg     al
SquareGreen:
        mul     al
        add     di, ax
        adc     dh, dh

        lodsb                           ; now compute delta B squared
        sub     al, dl
        ja      SquareBlue
        neg     al
SquareBlue:
        mul     al
        add     di, ax
        adc     dh, 0
        or      di, di                  ; look for exact match
        jz      PossibleExactMatch
NotExactMatch:
        cmp     lMinHi, dh              ; Compare current error term
        ja      SetNewlMin              ; with minimal error found previously
        jb      MatchLoopBottom         ; and swap them if necessary
        cmp     lMinLo, di
        ja      SetNewlMin
MatchLoopBottom:
        loop    LetsBoogy
        jmp     short ExitCleanup
SetNewlMin:
        mov     wIndex, cx
        mov     lMinHi, dh
        mov     lMinLo, di
        loop    LetsBoogy
        jmp     short ExitCleanup
PossibleExactMatch:
        or      dh, dh
        jnz     NotExactMatch
        mov     bx, cx
        jmp     short EndItNow
ExitCleanup:
        mov     bx, wIndex
EndItNow:
        mov     dx, [SystemPaletteColors]       ; <20< Calculate index into
        sub     dx, bx                          ; <20< palette of best fit RGB
        cmp     [SystemPaletteColors],20        ; <20< If we were using the
        jne     Exit                            ; <20< compact palette,
        cmp     dx, 10                          ; <20< and were past half way,
        jb      Exit                            ; <20< we need to adjust the
        add     dx,236                          ; <20< index to refer to the
                                                ; <20< full 256 entry Palette
Exit:
        mov     dh,dl
cEnd

sEnd            Code
end

