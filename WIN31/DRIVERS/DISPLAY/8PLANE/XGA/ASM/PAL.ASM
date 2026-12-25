;/*----------------------------------------------------------------------------
;/* Routine Name:       SetPalette
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            GDI calls this routine to set the physical colours in
;/*                     the hardware palette of expressway .
;/*
;/*  ?
;/* Variables:
;/*  ?
;/* Stack Variables:    nStartIndex     word    offset of 1st index to load into
;/*                     nNumEntries     word    number of entries to load
;/*                     lpPalette      dwordptr table of RGB values to load
;/*
;/*
;/*
;/* Assumptions:        This routine expects the palette in RGB+flags format:
;/*                     first byte red, then green, then blue, then flags,
;/*                     in a dword.
;/*
;/* Code:
;/*     IF pointer to palette valid
;/*     {
;/*        Set base address of first palette entry to update
;/*        For number of entries to save in palette
;/*        {
;/*           load four bytes RGB + Flags from table
;/*           store three bytes RGB in palette
;/*        }
;/*     }
;/*
;/*----------------------------------------------------------------------------
cProc   SetPalette, <FAR, PUBLIC, WIN, PASCAL>  ;<D33< save of SI,DI by macro
        parmW   nStartIndex
        parmW   nNumEntries
        parmD   lpPalette
cBegin
        winentry                        ;<D33< save 32-bit regs

        mov  ax,0                       ;<MWC< Set Result For Critical Failure
        Start_Critical  Section_Exit    ;<MWC< Do Or Die?

        assumes cs, DynamicEight
        assumes ds, data                ;nothing
        assumes es, nothing

        cmp     seg_lpPalette,0         ; check for null pointer
        jz      SetPaletteExit

        mov     ah,START_SEQUENCE       ; start sequence of RGB
        mov     al,palette_sequence     ; sequence register
        ioregwrite      index,ax        ; write it to index

        push    ds                      ; <20< set es to our data segment
        pop     es                      ; <20<

        lds     si,lpPalette            ; ds:si => palette data
        mov     cx,nNumEntries
        mov     bx,nStartIndex

        mov     di, DataOFFSET Palette  ; <20< es:di points to Palette in data
        add     di,bx                   ; <20< segement
        add     di,bx                   ; <20< add index three times, once
        add     di,bx                   ; <20< for each RGB entry

                                        ; Note: dx has been set up to point to
                                        ; the index register so it is now more
                                        ; efficient not to use the macros as
                                        ; we are going to use the same index
                                        ; register for a while.

        mov     al,palette_index_lo
        mov     ah,bl                   ; select palette data location
        out     dx,ax                   ; write it to index
        mov     al,palette_index_write_hi
        mov     ah,bh                   ; palette location hi byte (0)
;       out     dx,ax                   ; <P154< don't write it to index

        mov     al,palette_data         ; load data port address
        out     dx,al                   ; index => palette data
        add     dx,dataio-index         ; data port for expressway

PaletteDataOut:
        lodsw                           ; get the RG data word
        out     dx,ax                   ; write out to data port
        stosw                           ; <20<
        lodsw                           ; get the B+flags data
        out     dx,al                   ; write out B to data port
        stosb                           ; <20<
        loop    PaletteDataOut


SetPaletteExit:

Section_Exit:                   ;<MWC< Skip Critical Section Target
        End_Critical            ;<MWC< Critical Section Complete Code

        winexit                         ;<D33< restore 32-bit regs
cEnd
;/*----------------------------------------------------------------------------
;/* Routine Name:       GetPalette
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            GDI calls this routine to get the physical colours in
;/*                     the hardware palette of expressway.
;/*
;/*  ?
;/* Variables:
;/*  ?
;/* Stack Variables:    nStartIndex     word    offset of 1st index to save
;/*                     nNumEntries     word    number of entries to save
;/*                     lpPalette      dwordptr table of RGB values to fill
;/*
;/*  ?
;/* Assumptions:
;/*  ?
;/* Code:
;/*     IF pointer to palette valid
;/*     {
;/*        Set base address of first palette entry to get
;/*        For number of entries to load from palette
;/*        {
;/*           load three bytes RGB from palette
;/*           store four bytes RGB + Flags(0) in table
;/*        }
;/*     }
;/*----------------------------------------------------------------------------

cProc   GetPalette, <FAR, PUBLIC, WIN, PASCAL>  ;<D33< save of SI,DI by macro
        parmW   nStartIndex
        parmW   nNumEntries
        parmD   lpPalette
cBegin
        winentry                        ;<D33< save 32-bit regs

        assumes ds, Data

        cmp     seg_lpPalette,0         ; check for null pointer
        jz      short GetPaletteExit

        les     di,lpPalette            ; es:di => palette data
        mov     cx,nNumEntries
        mov     bx,nStartIndex

        mov     si, DataOFFSET Palette  ; <20< ds:si points to Palette in data
        add     si,bx                   ; <20< segement
        add     si,bx                   ; <20< add index three times, once
        add     si,bx                   ; <20< for each RGB entry

PaletteDataIn:
        lodsw                           ; <20<
        stosw                           ; save the RG data word
        lodsb                           ; <20<
        mov     ah,0                    ; zero flags
        stosw                           ; store the B data byte + flag byte
        loop    PaletteDataIn           ;

GetPaletteExit:
        winexit                         ;<D33< restore 32-bit regs
cEnd

sEnd    DynamicEight
end