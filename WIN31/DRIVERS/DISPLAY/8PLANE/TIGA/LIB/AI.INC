;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: AI.INC                                                          ;
;                                                                        ;
;  This module contains includes for Windows AI                          ;
;------------------------------------------------------------------------;
; 01/15/90                                                               ;
; 05/21/91  Added support for get_isr                           MAD      ;
; 05/21/91  Added support for hook_set_pal                      MAD      ;
;------------------------------------------------------------------------;

DOS_GET_VECTOR	equ	035H

CODE_ACCESS	equ	0
DATA_ACCESS	equ	1

RESERVED        equ  0
DMCMD           equ  4
DMPSND          equ  8
DMPRET          equ  12
DMPGET          equ  16
DMPCMD          equ  20
DMRET           equ  24
DMPSTR          equ  28
DMPALT          equ  32
DMPTRX          equ  36
DMPOLY          equ  40
CPCMD           equ  44
CPRET           equ  48
CPALT           equ  52
CPCMD_A         equ  56
CPRET_A         equ  60
CPALT_A         equ  64
H2G             equ  68
G2H             equ  72                 
FIELD_INSERT    equ  76                 
FIELD_EXTRACT   equ  80                 
SYNCH           equ  84                    
INSTALL_USER    equ  88                   
SETTIMEOUT      equ  92                    
SETCURSXY       equ  96                    
HANDSHAKE       equ  100                   
INSTALLSTDERROR equ  104                   
SETVIDEOMODE    equ  108                   
GETVIDEOMODE    equ  112                   
SETCONFIG       equ  116                   
GETMODEINFO     equ  120                   
H2GXY           equ  124                   
G2HXY           equ  128                   
GMALIVE         equ  132                   
GSPEXECUTE      equ  136
INSTALL_PRIMS   equ  140
CREATE_ALM      equ  144
INSTALL_RLM     equ  148
CREATE_ESYM     equ  152
FLUSH_ESYM      equ  156
INSTALL_ALM     equ  160
LOAD_COFF       equ  164
SETCURSSHAPE    equ  168
MAKENAME        equ  172
GETMEMSEG       equ  176
GETMSG          equ  180
GETVECTOR       equ  184
GETXSTATE       equ  188
RSTRCOMMSTATE   equ  192
SAVECOMMSTATE   equ  196
SETMEMSEG       equ  200
SETMSG          equ  204
SETVECTOR       equ  208
SETXSTATE       equ  212
OEMINIT         equ  216
READHSTCTL      equ  220
WRITEHSTCTL     equ  224
READHSTADRL     equ  228
WRITEHSTADRL    equ  232
READHSTADRH     equ  236
WRITEHSTADRH    equ  240
READHSTADDR     equ  244
WRITEHSTADDR    equ  248
READHSTDATA     equ  252
WRITEHSTDATA    equ  256
DMIPOLY         equ  260
GET_SEGTABLE    equ  264
AUX_COMMAND     equ  268
OEMRWMEMINIT    equ  272 
GET_ISR         equ  276
INSTALLHOSTCOM  equ  280
HOOKINITPAL     equ  284
HOOKGETNEAR     equ  288
HOOKGETPAL      equ  292
HOOKSETPAL      equ  296
HOOKGETPALE     equ  300
HOOKSETPALE     equ  304
SETAIREV        equ  308
TOTAL_BYTES     equ  312
