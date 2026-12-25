        page    ,132
;---------------------------Module-Header-------------------------------;
; Module Name: FD_FNTA.ASM
;
; Contains Code moved from C to assembly to speed up the True type
; rasterizer.
;
; Created:  Tue 30-May-1991
; Author: Jean-Francois Peyroux [jeanp]
;
;         Copyright (c) Microsoft Corporation 1991
;
;         All Rights Reserved
;-----------------------------------------------------------------------;

	.xlist
        .286
	.list
        include fd_fnta.inc

ifdef   MemL
_near   equ <far>
else
_near   equ <near>
endif

ifdef       IN_ASM

_FD_FNT segment word public 'CODE'

            assume cs:_FD_FNT
            assume ds:nothing
            assume es:nothing

extrn       @Unicode2Mac   : far

if 1

FH          typedef     sfnt_FontHeader
HH          typedef     sfnt_HorizontalHeader
IM          typedef     IFIMETRICS

;---------------------------Public-Routine------------------------------;
; @GetIFIMetrics                                                        ;
;                                                                       ;
; Fill a string in the IFIMETRICS structure, strings are either         ;
; Unicode strings or Mac strings                                        ;
;                                                                       ;
; Entry:								;
;       BX      pfnt                                                    ;
;       AX      apTable                                                 ;
;       DX      uoff                                                    ;
;               pfm                                                     ;
;               cb                                                      ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Tue 30-May-1991 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;
;---------------------------Pseudo code --------------------------------;
;{
;  unsigned                  PlatformID = pfnt->PlatformID;
;  unsigned                  SpecificID = pfnt->SpecificID;
;  unsigned                  uLangageID = pfnt->uLangageID;
;  sfnt_FontHeaderPtr        pFontHeader = apTable [FONTHEADER];
;  sfnt_HorizontalHeaderPtr  pHzHeader = apTable [HZHEADER];
;  sfnt_OS2Ptr               pOS2 = apTable [OS2_TABLE];
;  sfnt_PostScriptInfoPtr    pPost = apTable [POST_TABLE];
;  unsigned                  j, fNamesFound;
;  sfnt_NamingTablePtr       pNames = apTable [NAMES_TABLE];
;  unsigned                  cNames2, cNames = (unsigned) SWAPW (pNames->count);
;  sfnt_NameRecord           FAR *pNameRecord = (sfnt_NameRecord FAR *)((char FAR *) pNames + sizeof (sfnt_NamingTable));
;  PCHAR                     pStringArea = (char FAR *) pNames + SWAPW (pNames->stringOffset);
;  IFIMETRICS                fm;
;  unsigned                  uString = sizeof (fm);
;  IFINAME                   *apszFontNames [4] = { &fm.Familyname, &fm.StyleName, &fm.Uniqname, &fm.Facename };
;  unsigned                  NameID;
;
;    // reset everything
;  memset (&fm, 0, sizeof (fm));
;  cNames2 = cNames;
;
;  for (j = 0, cNames2 = cNames; j < 2; j++)
;  {
;    for (cNames = cNames2; cNames--; pNameRecord++)
;      if (pNameRecord->platformID == PlatformID
;              && pNameRecord->specificID == SpecificID
;              && (unsigned) pNameRecord->languageID == uLangageID
;                // Get the index
;              && (NameID = (pNameRecord->nameID >> 8) - 1) < sizeof (apszFontNames) / sizeof (apszFontNames [0]))
;      {
;        int       Offset = (int) (uString - uOff);
;        unsigned  igi;
;        IFINAME   *pIfiName = apszFontNames [NameID];
;
;          // Zero terminated string
;        pIfiName->Offset = (USHORT) uString;
;        igi = pIfiName->Length = SWAPW (pNameRecord->length);
;
;          // Mac -> double the size
;        if (PlatformID == 0x100)
;          pIfiName->Length *= 2;
;
;          // Increment uString to the next available space
;        uString += (pIfiName->Length += 2);
;        if (Offset >= 0 && cb > (unsigned) Offset + pIfiName->Length)
;          FillIFIName (PlatformID, igi, pStringArea + SWAPW (pNameRecord->offset), (PGLYPH)(pfm + Offset));
;      }
;
;    if (fNamesFound = (fm.Facename.Length != 0 && fm.Familyname.Length != 0))
;      break;
;    uLangageID = PlatformID == 0x300 ? 0x0904 : 0;
;  }
;
;  if (!fNamesFound)
;    return 0;
;
;
;  if (uOff >= sizeof (fm))
;    return 1;
;
;    // Field that you get from the Header.
;  fm.cb = sizeof (fm);
;  fm.sEmSquare = (short) SWAPW (pFontHeader->unitsPerEm);
;  fm.sYMax = (short) SWAPW (pFontHeader->yMax);
;  fm.sYMin = (short) SWAPW (pFontHeader->yMin);
;  fm.sMaxCharInc = (short) SWAPW (pHzHeader->advanceWidthMax);
;  fm.sCharSlopeRise = SWAPW (pHzHeader->horizontalCaretSlopeNumerator);
;  fm.sCharSlopeRun = SWAPW (pHzHeader->horizontalCaretSlopeDenominator);
;  fm.sAscender = SWAPW (pHzHeader->yAscender);
;  fm.sDescender = SWAPW (pHzHeader->yDescender);
;  fm.sDescender = SWAPW (pHzHeader->yLineGap);
;  fm.usMinimumPPEM = (short) SWAPW (pFontHeader->lowestRecPPEM);
;
;  if (pOS2)
;  {
;#if 0
;    fm.sSubscriptXSize     = (short) SWAPW (pOS2->ySubscriptXSize);
;    fm.sSubscriptYSize     = (short) SWAPW (pOS2->ySubscriptYSize);
;    fm.sSubscriptXOffset   = (short) SWAPW (pOS2->ySubscriptXOffset);
;    fm.sSubscriptYOffset   = (short) SWAPW (pOS2->ySubscriptYOffset);
;    fm.sSuperscriptXSize   = (short) SWAPW (pOS2->ySuperScriptXSize);
;    fm.sSuperscriptYSize   = (short) SWAPW (pOS2->ySuperScriptYSize);
;    fm.sSuperscriptXOffset = (short) SWAPW (pOS2->ySuperScriptXOffset);
;    fm.sSuperscriptYOffset = (short) SWAPW (pOS2->ySuperScriptYOffset);
;    fm.sSuperscriptYOffset = (short) SWAPW (pOS2->ySuperScriptYOffset);
;#endif
;    fm.fsSelection         = (short) SWAPW (pOS2->usSelection);
;    fm.fsType              = (short) SWAPW (pOS2->fsType);
;    fm.sAveCharWidth       = (short) SWAPW (pOS2->xAvgCharWidth);
;    fm.usWeightClass       = (short) SWAPW (pOS2->usWeightClass);
;    fm.giFirstChar         = (short) SWAPW (pOS2->usFirstChar);
;    fm.giLastChar          = (short) SWAPW (pOS2->usLastChar);
;    memcpy (&fm.Panose, &pOS2->Panose, sizeof (fm.Panose));
;  }
;  else
;  {
;    fm.usWeightClass = pFontHeader->macStyle & 1 ? 7 : 5;
;  //fm.giFirstChar = 0;
;    fm.giLastChar =  0xff;
;    fm.fsSelection = (pFontHeader->macStyle & 1 ? 0x20 : 0) + (pFontHeader->macStyle & 2 ? 1 : 0);
;    fm.sAveCharWidth = fm.sMaxCharInc / 2;
;  //fm.fsType = 0;                                            /* ??? */
;  }
;
;    // If PostTable, grab the Underline position and thickness
;  if (pPost)
;  {
;    fm.sUnderscorePosition = (short) SWAPW (pPost->underlinePosition);
;    fm.sUnderscoreSize = (short) SWAPW (pPost->underlineThickness);
;    fm.sItalicAngle = (long) SWAPL (pPost->italicAngle);
;  }
;
;  memcpy ((PVOID) pfm, (PCHAR) &fm + uOff, min (cb, sizeof (fm) - uOff));
;  return 1;
;}
;-----------------------------------------------------------------------;

FONTHEADER  equ         0
HZHEADER    equ         1
NAMES_TABLE equ         2
OS2_TABLE   equ         3
POST_TABLE   equ        4
LAST_TABLE  equ         5

@GetIFIMetrics proc far pascal public uses di si, pfm :far ptr byte, cb :word
        local   cNames      :word
        local   pStringArea :ptr byte
        local   uOff        :word
        local   uString     :word
        local   fm          :_IFIMETRICS
        local   apTable     :ptr word
        local   aszFontName [4] :word
        local   ds_save     :word
        local   fFirst      :word
        local   uLangageID  :word
        local   SpecificID  :word
        local   PlatformID  :word

;       SS=ES=DS

        mov     cx, ss
        mov     es, cx
        mov     si, bx
        add     si, _FONT.PlatformID ;
        lea     di, PlatformID       ;Push is the stack frame
        movsw                        ;  PlatformID
        movsw                        ;  SpecificID
        movsw                        ;  uLangageID

        mov     apTable, ax          ;Save apTable
        mov     uOff, dx             ;Save uOoff
        mov     uString, size (IM)
        mov     ds_save, ds          ;save ds

;  memset (&fm, 0, sizeof (fm))

        lea     di, fm
        mov     cx, size (IM) / 2
        xor     ax, ax
        rep     stosw

;  *apszFontNames [4] = { &fm.Familyname, &fm.StyleName, &fm.Uniqname, &fm.Facename }

        lea     ax, fm.Familyname
        mov     aszFontName [0], ax
        lea     ax, fm.StyleName
        mov     aszFontName [2], ax
        lea     ax, fm.UniqName
        mov     aszFontName [4], ax
        lea     ax, fm.FaceName
        mov     aszFontName [6], ax
        mov     fFirst, 1

; sfnt_NamingTablePtr       pNames = apTable [NAMES_TABLE];
; unsigned                  cNames2, cNames = (unsigned) SWAPW (pNames->count);
; sfnt_NameRecord           FAR *pNameRecord = (sfnt_NameRecord FAR *)((char FAR *) pNames + sizeof (sfnt_NamingTable));
; PCHAR                     pStringArea = (char FAR *) pNames + SWAPW (pNames->stringOffset);


gim_name_start:
        mov     bx, apTable          ;BX = apTable
        lds     si, dword ptr ss:[bx + NAMES_TABLE * 4] ;apTable [NAMES_TABLE];
        mov     ax, [si].sfnt_NamingTable.count
        xchg    ah, al               ;SWAPW (pNames->count)
        mov     cNames, ax
        mov     ax, [si].sfnt_NamingTable.stringOffset
        xchg    ah, al
        add     ax, si
        mov     pStringArea, ax
        add     si, size sfnt_NamingTable
        jmp     gim_name_test_loop

;    for (i = 0, pNameRecord2; i < (unsigned) SWAPW (pNames->count); i++, pNameRecord2++)
;      if (pNameRecord2->platformID == PlatformID
;              && pNameRecord2->specificID == SpecificID
;              && (unsigned) pNameRecord2->languageID == uLangageID
;                // Get the index
;              && (NameID = (pNameRecord2->nameID >> 8) - 1) < sizeof (apszFontNames) / sizeof (apszFontNames [0]))


;       DS:SI   pNameRecord
;       ES:SI   &PlatformID

gim_name_loop:
        lea     di, PlatformID
        mov     ax, si              ;save si
        mov     cx, 3               ;Look for the PlatformID, Specific and Lang
        repz    cmpsw
        mov     si, ax              ;restore it
        jnz     gim_name_test_loop_dec

        mov     bl, byte ptr [si+1].sfnt_NameRecord.nameID ; Look if we want this string
        xor     bh, bh              ;NameID
        dec     bx
        cmp     bx, 4
        jae     gim_name_test_loop_dec


;      {
;        int       Offset = (int) (uString - uOff);
;        unsigned  igi;
;        IFINAME   *pIfiName = apszFontNames [NameID];
;
;          // Zero terminated string
;        igi = pIfiName->Length = SWAPW (pNameRecord2->length);
;        pIfiName->Offset = (USHORT) uString;
;
;          // Mac -> double the size
;        if (PlatformID == 0x100)
;          pIfiName->Length *= 2;
;
;          // Increment uString to the next available space
;        uString += (pIfiName->Length += 2);
;        if (Offset >= 0 && cb > (unsigned) Offset + pIfiName->Length)
;          FillIFIName (PlatformID, igi, pStringArea + SWAPW (pNameRecord2->offset), (PGLYPH)(pfm + Offset));
;      }

        shl     bx, 1
        lea     di, aszFontName     ;&apszFontNames
        mov     bx, ss:[di+bx]      ;*pIfiName = apszFontNames [NameID];
        .errnz  size aszFontName - 2

;       BX      pIfiName
;       CX      Offset
;       DX      length
;       SI      igi

        cmp     word ptr ss:[bx].IFINAME.length_, 0 ;dont overwrite national
        jnz     gim_name_test_loop_dec              ;strings

        mov     cx, uString
        mov     word ptr ss:[bx].IFINAME.Offset_, cx;pIfiName->Offset = (USHORT) uString;
        sub     cx, uOff             ;Offset = (int) (uString - uOff);

        mov     dx, word ptr [si].sfnt_NameRecord.length_
        xchg    dh, dl
        mov     di, dx               ;
        mov     ax, PlatformID
        cmp     ax, 100h             ;  // Mac -> double the size
        jnz     gim_name_zero        ;if (PlatformID == 0x100)
        shl     dx, 1                ;  pIfiName->Length *= 2;

gim_name_zero:
        add     dx, 2                ;pIfiName->Length += 2
        mov     word ptr ss:[bx].IFINAME.Length_, dx
        add     uString, dx
        or      cx, cx               ; if (Offset >= 0
        js      gim_name_test_loop_dec

        mov     bx, cb               ;&& cb > (unsigned) Offset + pIfiName->Length)
        sub     bx, cx
        sub     bx, dx
        js      gim_name_test_loop_dec

; FillIFIName (PlatformID, igi, pStringArea + SWAPW (pNameRecord2->offset), (PGLYPH)(pfm + Offset));

        push    es
        push    ds
        mov     dx, di
        mov     bx, word ptr [si].sfnt_NameRecord.offset_
        xchg    bh, bl
        push    ds
        add     bx, word ptr [pStringArea]
        push    bx
        push    word ptr [pfm+2]
        add     cx, word ptr [pfm]
        push    cx
        mov     ds, ds_save
        call    @FillIFIName
        pop     ds
        pop     es

gim_name_test_loop_dec:
        add     si, size (sfnt_NameRecord)
gim_name_test_loop:
        dec     cNames
        jns     gim_name_loop

;   if (fNamesFound = (fm.Facename.Length != 0 && fm.Familyname.Length != 0))
;     break;
;   uLangageID = PlatformID == 0x300 ? 0x0904 : 0;

        cmp     fm.Facename.length_, 0
        jz      gim_name_test_alt
        mov     dx, fm.Familyname.length_
        or      dx, dx
        jnz     gim_fill_ifi

gim_name_test_alt:
        xor     ax, ax               ;uLangage = 0
        dec     fFirst
        jnz     gim_exit

        cmp     PlatformID, 300h     ;if (PlatformID == 0x300)
        jnz     gim_set_langage
        mov     ax, 904h             ;  uLangage = 0x0904

gim_set_langage:
        mov     uLangageID, ax
        jmp     gim_name_start       ;Start overwith the new langage

; if (uOff >= sizeof (fm))
;   return 1;

gim_fill_ifi:
        cmp     uOff, size IM
        jae     gim_exit_ok

        mov     bx, apTable
        lea     di, fm+2             ;es:di &fm.yMax
        mov     word ptr es:[di-2], size (IM) ;fm.cb = sizeof (fm);

        lds     si, dword ptr ss:[bx + FONTHEADER * 4]
        mov     dx, [si].FH.macStyle
        push    [si].FH.lowestRecPPEM ;Save the lowestRecPPEM
        push    [si].FH.unitsPerEm    ;Save the EM
        add     si, FH.yMax
        movsw
        add     si, FH.yMin - FH.yMax - 2
        movsw
        mov     ax, dx
        and     ax, 100h
        shl     ax, 1
        add     ax, 500h
        stosw


        add     si, FH.xMin - FH.yMin -2    ;Fill the font bounding box
        lodsw
        mov     es:[di+(IM.rcFontBox.left   - IM.usWeightClass - 2)],ax
        lodsw
        mov     es:[di+(IM.rcFontBox.bottom - IM.usWeightClass - 2)],ax
        lodsw
        mov     es:[di+(IM.rcFontBox.right  - IM.usWeightClass - 2)],ax
        lodsw
        mov     es:[di+(IM.rcFontBox.top    - IM.usWeightClass - 2)],ax

        lds     si, dword ptr ss:[bx + HZHEADER * 4]
        add     si, HH.advanceWidthMax
        movsw
        add     di, IM.giLastChar - IM.sMaxCharInc - 2
        mov     ax, 0ff00h
        stosw
        add     di, IM.fsSelection - IM.giLastChar - 2
        mov     ax, dx
        and     ax, 100h
        shl     ax, 5
        and     dx, 200h
        shr     dx, 1
        or      ax, dx
        jnz     gim_save_selection
        mov     ax, 4000h

gim_save_selection:
        stosw
        mov     ax, 1                ;fsType = 1
        stosw
        add     si, HH.horizontalCaretSlopeNumerator - HH.advanceWidthMax - 2
        movsw                        ;horizontalCaretSlopeNumerator
        movsw                        ;horizontalCaretSlopeDenominator
        pop     ax                   ;sEmSquare
        add     di, IM.sEmSquare - IM.sItalicAngle
        stosw                        ;sEmSquare
        add     si, HH.yAscender - HH.horizontalCaretSlopeDenominator - 2
        push    si
        mov     cx, 3
        rep     movsw

        shr     ax, 1
        stosw
        shr     ax, 1
        stosw
        add     di, IM.sMacAscender-IM.sXHeight-2
        pop     si
        mov     cx, 3
        rep     movsw
        pop     ax                   ;usMinimumPPEM
        stosw                        ;usMinimumPPEM

        mov     cx, word ptr ss:[bx + OS2_TABLE * 4 + 2]
        jcxz    gim_underline
        mov     si, word ptr ss:[bx + OS2_TABLE * 4]
        mov     ds, cx

;  SHORT   sUnderscorePosition; /*Underscore position                       N */
;  SHORT   sUnderscoreSize;     /*Underscore size                           N */
;  SHORT   sStrikeoutPosition;  /*Strikeout position                        N */
;  SHORT   sStrikeoutSize;      /*Strikeout size                            N */
;  SHORT   ptSubscriptSize[2];  /*Size in x-direction of subscript          N */
;  SHORT   ptSubscriptOffset[2];/*Offset in x-direction of subscript        N */
;  SHORT   ptSuperscriptSize[2];/*Size in x-direction of superscript        N */
;  SHORT   ptSuperscriptOffset[2];/*Offset in x-direction of superscript      N */

field macro field
        lodsw
        mov     es:[di].IM.&field&, ax
        endm


        sub     di, IM.ptSubscriptSize
        mov     dx, di
        add     si, 2                ;Skip the version
        field   sAveCharWidth
        field   usWeightClass
        add     si, 2
        field   fsType
        mov     cx, (sfnt_OS2.sFamilyClass - sfnt_OS2.ySubscriptXSize) / 2
        add     di, IM.ptSubscriptSize
        rep     movsw

        mov     di, dx
        add     si, sfnt_OS2.usSelection - sfnt_OS2.sFamilyClass
        field   fsSelection
        field   giFirstChar
        field   giLastChar

        ; get at the usTypoAscent, usTypoDescent, usTypoLineGap

        add     di, IM.sAscender
        movsw
        movsw
        movsw

        ; get at the WinAscent, WinDescent, etc

        add     di, IM.sYMax - IM.sCapEmHeight
        movsw                        ;sAscender
        mov     ax, word ptr [si]    ;sDescender
        xchg    ah, al
        neg     ax
        xchg    ah, al
        mov     word ptr es:[di], ax

;       Get the underline position and Thickness
;

;    // If PostTable, grab the Underline position and thickness
;  if (pPost)
;  {
;    fm.sUnderscorePosition = (short) SWAPW (pPost->underlinePosition);
;    fm.sUnderscoreSize = (short) SWAPW (pPost->underlineThickness);
;    fm.sItalicAngle = (long) SWAPW (pPost->italicAngle) * 10 ;
;    if (pPost->isFixedPitch)
;      fm.fsType |= IFIMETRICS_FIXED;
;  }

gim_underline:
        mov     cx, word ptr ss:[bx + POST_TABLE * 4 + 2]
        jcxz    gim_swap_ifi
        mov     ds, cx

        mov     si, word ptr ss:[bx + POST_TABLE * 4]

; Get the fixed pitchness

        mov     ax, word ptr [si+0].sfnt_PostScriptInfo.isFixedPitch
        or      ax, word ptr [si+2].sfnt_PostScriptInfo.isFixedPitch
        jz      gim_get_italic
        or      fm.fsType, IFIMETRICS_FIXED_SWAP

gim_get_italic:
        mov     ax, word ptr [si+0].sfnt_PostScriptInfo.italicAngle
        xchg    al, ah              ;Integernal part of the angle
        mov     cx, 360             ;need to adjust escapement to modulo
        cwd                         ;360 degrees
        idiv    cx
        mov     ax, dx              ;AX: Angle%360 degrees
        mov     cx, 10
        imul    cx
        mov     cx, ax              ;AX: integral Angle * 10 in degrees
        mov     ax, word ptr [si+2].sfnt_PostScriptInfo.italicAngle
        xchg    al, ah              ;Fractional part of the angle
        mov     dx, 10
        mul     dx                  ;unsigned mul 10 < dx <= 0
        add     dx, cx              ;integral + fract
        xchg    dh, dl
        mov     fm.sItalicAngle, dx ;Save it in motorola order

        add     si, sfnt_PostScriptInfo.underlinePosition
        lea     di, fm.sUnderscorePosition
        movsw
        movsw

        .errnz (sfnt_PostScriptInfo.underlineThickness - sfnt_PostScriptInfo.underlinePosition - 2)

;       Do the swapping
;

gim_swap_ifi:
        lea     di, fm.sYMax
        mov     cx, (IM.Familyname - IM.sYMax) / 2
        mov     si, di
        mov     ax, es
        mov     ds, ax
gim_swap:
        lodsw
        xchg    ah, al
        stosw
        loop    gim_swap

;  if (pOS2)
;    memcpy (&fm.Panose, &pOS2->Panose, sizeof (fm.Panose));

        mov     si, word ptr ss:[bx + OS2_TABLE * 4]
        mov     cx, word ptr ss:[bx + OS2_TABLE * 4 + 2]
        jcxz    gim_copy_fm
        push    ds
        mov     ds, cx
        add     si, sfnt_OS2.Panose
        lea     di, fm.Panose
        mov     cx, size sfnt_OS2.Panose / 2
        rep     movsw
        pop     ds

; memcpy ((PVOID) pfm, (PCHAR) &fm + uOff, min (cb, sizeof (fm) - uOff));

gim_copy_fm:
        lea     si, fm
        les     di, pfm
        mov     ax, uOff
        add     si, uOff

        mov     cx, size IM  ;sizeof (fm)
        sub     cx, ax               ;sizeof (fm) - uOff
        mov     ax, cb               ;
        sub     ax, cx               ;compute the min
        cwd
        and     ax, dx
        add     cx, ax               ;cx = min (cb, sizeof (fm) - uOff)
        shr     cx, 1
        rep     movsw

gim_exit_ok:
        mov     ax, 1
gim_exit:
        mov     ds, ds_save          ;restore ds
        ret

@GetIFIMetrics  endp
endif

;---------------------------Public-Routine------------------------------;
; @FillIFIName                                                          ;
;                                                                       ;
; Fill a string in the IFIMETRICS structure, strings are either         ;
; Unicode strings or Mac strings
;									;
; Entry:								;
;       AX      PlatformID                                              ;
;       DX      igi                                                     ;
;               pStringArea                                             ;
;               pgi                                                     ;
;									;
; Returns:								;
;       None                                                            ;
; Registers destroyed:							;
;       C convention                                                    ;
; History:								;
;  Tue 30-May-1991 -by-  Jean-Francois Peyroux [jeanp]                  ;
; Wrote it.								;
;-----------------------------------------------------------------------;
;---------------------------Pseudo code --------------------------------;
;{                                                                      ;
;  if (PlatformID == 0x300)                                             ;
;  {                                                                    ;
;      //Unicode font                                                   ;
;    memcpy (pgi, pStringArea, igi);                                    ;
;    igi >>= 1;       // Number of characters                           ;
;    pgi [igi] = 0;                                                     ;
;    while (igi--)                                                      ;
;      pgi [igi] = SWAPW (pgi [igi]);                                   ;
;  }                                                                    ;
;  else                                                                 ;
;  {                                                                    ;
;      //Mac font                                                       ;
;    pgi [igi] = 0;                                                     ;
;    while (igi--)                                                      ;
;      pgi [igi] = Unicode2Mac (pStringArea [igi]);                     ;
;  }                                                                    ;
;}                                                                      ;
;-----------------------------------------------------------------------;

        public @FillIFIName
        align   2

@FillIFIName proc _near

        push    bp
        mov     bp, sp
        push    di
        push    si

        or      dx, dx              ;Check that the string is not empty
        jz      fin_exit
        les     di, [bp+4]          ;pgi
        cmp     ax, 300h
        jnz     fin_Mac

;      //Unicode font                                                   ;
;    memcpy (pgi, pStringArea, igi);                                    ;
;    igi >>= 1;       // Number of characters                           ;
;    pgi [igi] = 0;                                                     ;
;    while (igi--)                                                      ;
;      pgi [igi] = SWAPW (pgi [igi]);                                   ;

        push    ds
        mov     cx, dx
        shr     cx, 1
        lds     si, [bp+8]          ;pStringArea

fin_Inner_Unicode:
        lodsw
        xchg    ah, al
        stosw
        loop    fin_Inner_Unicode
        pop     ds
        jmp     short fin_exit

;      //Mac font
;    pgi [igi] = 0;
;    while (igi--)
;      pgi [igi] = Unicode2Mac (pStringArea [igi]);

fin_Mac:
        mov     si, dx
fin_Inner_Mac:
        les     bx, [bp+8]          ;pStringArea
        inc     word ptr [bp+8]     ;pStringArea++
        mov     al, byte ptr es:[bx]
        xor     ah, ah
        call    @Unicode2Mac        ;Assume that ds is not used !!!
        mov     es, word ptr [bp+6] ; (_segment) pgi
        stosw
        dec     si
        jnz     short fin_Inner_Mac

fin_exit:
        mov     word ptr es:[di], 0 ;pgi [igi] = 0
        pop     si
        pop     di
        pop     bp
        ret     8

@FillIFIName endp

_FD_FNT ends

endif

        end
