;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  This module contains routines associated with bitmap swizzling.       ;
;  The following routines are defined here:                              ;
;                                                                        ;
;                                                                        ;
;------------------------------------------------------------------------;
;  11/22/86   Original Version Written                    J.G.Littleton  ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _clipflag, _reset_wend
                
;  Global Definitions
        .globl  _swiz1tbl

;------------------------------------------------------------------------;
;  Swizzle lookup table                                                  ;
;------------------------------------------------------------------------;
_swiz1tbl:
        .byte 000h,080h,040h,0C0h,020h,0A0h,060h,0E0h,010h
        .byte 090h,050h,0D0h,030h,0B0h,070h,0F0h,008h,088h
        .byte 048h,0C8h,028h,0A8h,068h,0E8h,018h,098h,058h
        .byte 0D8h,038h,0B8h,078h,0F8h,004h,084h,044h,0C4h
        .byte 024h,0A4h,064h,0E4h,014h,094h,054h,0D4h,034h
        .byte 0B4h,074h,0F4h,00Ch,08Ch,04Ch,0CCh,02Ch,0ACh
        .byte 06Ch,0ECh,01Ch,09Ch,05Ch,0DCh,03Ch,0BCh,07Ch
        .byte 0FCh,002h,082h,042h,0C2h,022h,0A2h,062h,0E2h
        .byte 012h,092h,052h,0D2h,032h,0B2h,072h,0F2h,00Ah
        .byte 08Ah,04Ah,0CAh,02Ah,0AAh,06Ah,0EAh,01Ah,09Ah
        .byte 05Ah,0DAh,03Ah,0BAh,07Ah,0FAh,006h,086h,046h
        .byte 0C6h,026h,0A6h,066h,0E6h,016h,096h,056h,0D6h
        .byte 036h,0B6h,076h,0F6h,00Eh,08Eh,04Eh,0CEh,02Eh
        .byte 0AEh,06Eh,0EEh,01Eh,09Eh,05Eh,0DEh,03Eh,0BEh
        .byte 07Eh,0FEh,001h,081h,041h,0C1h,021h,0A1h,061h
        .byte 0E1h,011h,091h,051h,0D1h,031h,0B1h,071h,0F1h
        .byte 009h,089h,049h,0C9h,029h,0A9h,069h,0E9h,019h
        .byte 099h,059h,0D9h,039h,0B9h,079h,0F9h,005h,085h
        .byte 045h,0C5h,025h,0A5h,065h,0E5h,015h,095h,055h
        .byte 0D5h,035h,0B5h,075h,0F5h,00Dh,08Dh,04Dh,0CDh
        .byte 02Dh,0ADh,06Dh,0EDh,01Dh,09Dh,05Dh,0DDh,03Dh
        .byte 0BDh,07Dh,0FDh,003h,083h,043h,0C3h,023h,0A3h
        .byte 063h,0E3h,013h,093h,053h,0D3h,033h,0B3h,073h
        .byte 0F3h,00Bh,08Bh,04Bh,0CBh,02Bh,0ABh,06Bh,0EBh
        .byte 01Bh,09Bh,05Bh,0DBh,03Bh,0BBh,07Bh,0FBh,007h
        .byte 087h,047h,0C7h,027h,0A7h,067h,0E7h,017h,097h
        .byte 057h,0D7h,037h,0B7h,077h,0F7h,00Fh,08Fh,04Fh
        .byte 0CFh,02Fh,0AFh,06Fh,0EFh,01Fh,09Fh,05Fh,0DFh
        .byte 03Fh,0BFh,07Fh,0FFh
        .end
