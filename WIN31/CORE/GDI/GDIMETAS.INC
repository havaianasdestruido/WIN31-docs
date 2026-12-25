;/*     GDIMETAS.INC


METAHEADER              struc                                               ;*/typedef struct{                              /*
  mtType                dw      0                                           ;*/    WORD            mtType;                  /*
  mtHeaderSize          dw      0                                           ;*/    WORD            mtHeaderSize;            /*
  mtVersion             dw      0                                           ;*/    WORD            mtVersion;               /*
  mtSize                dd      0                                           ;*/    DWORD           mtSize;                  /*
  mtNoObjects           dw      0                                           ;*/    WORD            mtNoObjects;             /*
  mtMaxRecord           dd      0                                           ;*/    DWORD           mtMaxRecord;             /*
  mtNoParameters        dw      0                                           ;*/    WORD            mtNoParameters;          /*
METAHEADER              ends                                                ;*/}METAHEADER;                                 /*
                                                                            ;*/typedef METAHEADER       *PMETAHEADER;       /*
                                                                            ;*/typedef METAHEADER   FAR *LPMETAHEADER;      /*
                                                                            ;*/                                             /*
METADATA                struc                                               ;*/typedef struct{                              /*
  dataHeader            db      (SIZE METAHEADER) dup (?)                   ;*/    METAHEADER      dataHeader;              /*
  metaDataStuff         dw      DATASIZE          dup (?)                   ;*/    WORD            metaDataStuff[DATASIZE]; /*
METADATA                ends                                                ;*/}METADATA;                                   /*
                                                                            ;*/typedef METADATA       *PMETADATA;           /*
                                                                            ;*/typedef METADATA   FAR *LPMETADATA;          /*

                                                                            ;*/typedef HANDLE  HMETADATA;                   /*
OBJECTTABLE             struc                                               ;*/typedef struct{                              /*
  objectIndex           dd      0                                           ;*/    DWORD     objectIndex;                   /*
  objectCurHandle       dw      0                                           ;*/    HANDLE    objectCurHandle;               /*
  objectFlags           dw      0                                           ;*/    HANDLE    objectFlags;                   /*
OBJECTTABLE             ends                                                ;*/}OBJECTTABLE;                                /*
                                                                            ;*/typedef OBJECTTABLE     *POBJECTTABLE;       /*
                                                                            ;*/typedef OBJECTTABLE FAR *LPOBJECTTABLE;      /*

HANDLETABLE             struc                                               ;*/typedef struct{                              /*
  objectHandle          dw      0                                           ;*/    HANDLE  objectHandle[1];                 /*
HANDLETABLE             ends                                                ;*/}HANDLETABLE;                                /*
                                                                            ;*/typedef HANDLETABLE     *PHANDLETABLE;       /*
                                                                            ;*/typedef HANDLETABLE FAR *LPHANDLETABLE;      /*

METARECORDER            struc                                               ;*/typedef struct{                              /*
  metaDCHeader          db      (SIZE ilObjHead) dup (?)                    ;*/    ILOBJHEAD       metaDCHeader;            /*
  recordHeader          db      (SIZE METAHEADER) dup (?)                   ;*/    METAHEADER      recordHeader;            /*
  recFilePosition       dd      0                                           ;*/    DWORD           recFilePosition;         /*
  recFileBuffer         db      (SIZE OFSTRUCT) dup (?)                     ;*/    OFSTRUCT        recFileBuffer;           /*
  sizeBuffer            dd      0                                           ;*/    DWORD           sizeBuffer;              /*
  recFileNumber         dw      0                                           ;*/    WORD            recFileNumber;           /*
  recFlags              dw      0                                           ;*/    WORD            recFlags;                /*
  hMetaData             dw      0                                           ;*/    HMETADATA       hMetaData;               /*
  hObjectTable          dw      0                                           ;*/    HANDLE          hObjectTable;            /*
  recCurObjects         dw      6     ; 6 different objects to be selected  ;*/    HANDLE          recCurObjects[6];        /*
METARECORDER            ends                                                ;*/}METARECORDER;                               /*
                                                                            ;*/typedef METARECORDER        *PMETARECORDER;  /*
                                                                            ;*/typedef METARECORDER    FAR *LPMETARECORDER; /*
.errnz OBJ_PEN-MIN_OBJ
.errnz OBJ_BRUSH-OBJ_PEN-1
.errnz OBJ_FONT-OBJ_BRUSH-1
.errnz OBJ_PALETTE-OBJ_FONT-1
.errnz OBJ_BITMAP-OBJ_PALETTE-1
.errnz OBJ_RGN-OBJ_BITMAP-1


METARECORD              struc                                               ;*/typedef struct{                              /*
  rdSize                dd      0                                           ;*/    DWORD        rdSize;                     /*
  rdFunction            dw      0                                           ;*/    WORD         rdFunction;                 /*
  rdParm                dw      0                                           ;*/    WORD         rdParm[1];                  /*
METARECORD              ends                                                ;*/}METARECORD;                                 /*
                                                                            ;*/typedef METARECORD        *PMETARECORD;      /*
                                                                            ;*/typedef METARECORD    FAR *LPMETARECORD;     /*

METAFILE                struc                                               ;*/typedef struct{                              /*
  MetaFileHeader        db      (SIZE METAHEADER) dup (?)                   ;*/    METAHEADER  MetaFileHeader;              /*
  MetaFileNumber        dw      0                                           ;*/    WORD        MetaFileNumber;              /*
  MetaFilePosition      dd      0                                           ;*/    DWORD       MetaFilePosition;            /*
  MetaFileBuffer        db      (SIZE OFSTRUCT) dup (?)                     ;*/    OFSTRUCT    MetaFileBuffer;              /*
  MetaFileRecordHandle  dw      0                                           ;*/    WORD        MetaFileRecordHandle;        /*
METAFILE                ends                                                ;*/}METAFILE;                                   /*
                                                                            ;*/typedef METAFILE        *PMETAFILE;          /*
                                                                            ;*/typedef METAFILE    FAR *LPMETAFILE;         /*

EXTTEXTDATA             struc                                               ;*/typedef struct{                              /*
  xPos                  dw      0                                           ;*/    INTEGER     xPos;                        /*
  yPos                  dw      0                                           ;*/    INTEGER     yPos;                        /*
  cch                   dw      0                                           ;*/    WORD        cch;                         /*
  rcClip                db      (SIZE RECT) dup (?)                         ;*/    RECT        rcClip;                      /*
  lpString              dd      0                                           ;*/    LPSTR       lpString;                    /*
  lpWidths              dd      0                                           ;*/    WORD FAR *  lpWidths;                    /*
EXTTEXTDATA             ends                                                ;*/}EXTTEXTDATA;                                /*
                                                                            ;*/typedef EXTTEXTDATA      *PEXTTEXTDATA;      /*
                                                                            ;*/typedef EXTTEXTDATA  FAR *LPEXTTEXTDATA;     /*

METACACHE		struc						    ;*/typedef struct {				    /*
  hCache		dw	0					    ;*/    HANDLE      hCache;                      /*
  _hMF			dw	0					    ;*/    HANDLE      hMF;                         /*
  wCacheSize		dw	0					    ;*/    WORD        wCacheSize;                  /*
  wCachePos		dw	0					    ;*/    WORD        wCachePos;                   /*
METACACHE		ends						    ;*/    } METACACHE;                             /*

;!!! in win2, METACREATEREGION records contained an entire region object, 
;!!! including the full header.  this header changed in win3.  
;!!!
;!!! to remain compatible, the region records will be saved with the
;!!! win2 header.  here it is.
Win2ObjHead       struc                                                     ;*/ typedef     struct {           /*
                dw      ?           ; pointer to next obj in chain          ;*/ unsigned short int nextinchain;/*
  w2ObjType     dw      ?           ; defines type of object                ;*/ short int w2ObjType;           /*
  w2ObjCount    dd      ?           ; the count of the object               ;*/ long  int w2ObjCount;          /*
Win2ObjHead       ends                                                      ;*/ } WIN2OBJHEAD;                 /*


HEADERSIZE      equ     size METAHEADER / 2
OBJECT_PREDELETE equ	1

        if      0

*/
#define HEADERSIZE      (sizeof(METAHEADER)/sizeof(WORD))

#define RECHDRSIZE	(sizeof(WORD) + sizeof(DWORD))
#define OBJECT_PREDELETE	1

/*
    for extended text  lpIndata points to this structure
*/

typedef struct {
    short               nSize;
    LPSTR               lpInData;
    LPSTR               lpFont;
    LPSTR               lpXForm;
    LPSTR               lpDrawMode;
}EXTTEXTESCDATA;


/*
        endif
;*/
