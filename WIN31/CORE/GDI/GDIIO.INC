;/*     GDIIO.INC


OFSTRUCT                struc                                               ;*/typedef struct{                              /*
  cBytes        db      0                                                   ;*/    BYTE    cBytes;                          /*
  fFixedDisk    db      0                                                   ;*/    BYTE    fFixedDisk;                      /*
  nErrCode      dw      0                                                   ;*/    WORD    nErrCode;                        /*
  reserved      db      4 dup (?)                                           ;*/    BYTE    reserved[ 4 ];                   /*
  szPathName    db      128 dup (?)                                         ;*/    BYTE    szPathName[ 128 ];               /*
OFSTRUCT                ends                                                ;*/}OFSTRUCT;                                   /*
                                                                            ;*/typedef OFSTRUCT     *POFSTRUCT;             /*
                                                                            ;*/typedef OFSTRUCT FAR *LPOFSTRUCT;            /*
OF_REOPEN       equ     8000h
OF_EXIST        equ     4000h
OF_PROMPT       equ     2000h
OF_CREATE       equ     1000h
OF_CANCEL       equ     0800h
OF_VERIFY       equ     0400h
OF_DELETE       equ     0200h

        if      0
*/
WORD    FAR PASCAL OpenFile(LPSTR, LPOFSTRUCT, WORD);
BYTE    FAR PASCAL GetTempDrive(BYTE);

#define         OF_REOPEN       0x8000
#define         OF_EXIST        0x4000
#define         OF_PROMPT       0x2000
#define         OF_CREATE       0x1000
#define         OF_CANCEL       0x0800
#define         OF_VERIFY       0x0400
#define         OF_DELETE       0x0200

/*
        endif

;*/
