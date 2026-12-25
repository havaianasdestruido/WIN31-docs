;/*     GDITYPE.INC


;       basic types used by gdi


MAXINT  equ     7fffh
MININT  equ     8000h



        if      0
*/

#define Byte    BYTE
#define Word    WORD

#define MAXINT  0x7fff
#define MININT  0x8000

/*
        endif



PTTYPE          struc                                                       ;*/
  xcoord        dw      0               ;x coordinate of point  : INTEGER;  ;*/
  ycoord        dw      0               ;y coordinate of point  : INTEGER;  ;*/
PTTYPE          ends                                                        ;*/
                                                                            ;*/
                                                                            ;*/
        if      0
*/
#define POINT   PTTYPE
/*
        endif



BOXTYPE         struc                                                       ;*/
  min           db      SIZE pttype dup (?)     ;x,y starting coord : PTTYPE;*/
  ext           db      SIZE pttype dup (?)     ;x,y extents        : PTTYPE;*/
BOXTYPE         ends                                                        ;*/


RECT            struc                                                       ;*/
  left          dw      0                                                   ;*/
  top           dw      0                                                   ;*/
  right         dw      0                                                   ;*/
  bottom        dw      0                                                   ;*/
RECT            ends                                                        ;*/
                                                                            ;*/
                                                                            ;*/

ilObjHead       struc                                                       ;*/
                dw      ?           ; pointer to next obj in chain          ;*/
  ilObjType     dw      ?           ; defines type of object                ;*/
  ilObjCount    dd      ?           ; the count of the object               ;*/
ilObjHead       ends                                                        ;*/



ipObjHead       struc                                                       ;*/
                dw      ?           ; pointer to next obj in chain          ;*/
ipObjHead       ends                                                        ;*/

;*/



;/*
;       Memory Manager Definitions


;sBegin  data
;
;	 externw LOCALMOVABLE
;	 externw GLOBALMOVABLE
;	 externw GLOBALMOVABLENONSHARED
;
;sEnd	 data



        if      0
*/

        extern  short LOCALMOVABLE;
        extern  short GLOBALMOVABLE;
        extern  short GLOBALMOVABLENONSHARED

/*
        endif

;*/

