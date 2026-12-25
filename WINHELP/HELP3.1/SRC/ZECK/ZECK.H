
typedef LONG  TFA, FAR *QTFA;	    	// topic file seek address = 18 bits
                                    // disk block, 11 bits offset to flag
                                    // byte, 3 bits unit number

typedef LONG  STA, FAR *QSTA;      // disk block plus offset "Steve" address

typedef struct nd {
    struct nd FAR  *qndRight;          // left and right node
    struct nd FAR  *qndLeft;
    struct nd FAR  *qndPar;            // parent node
    QB             qbRingBuf;         // pointer to ring buff location
} ND, FAR *QND;


#define  cbBufMax   4096            /* size of ring buffer */
#define  cbIndex      2             /* encode string into position and length */
#define  cbStrMax   (16 + cbIndex)  /* upper limit for match_length */
#define  cbCodeMax   17             /* max bytes in rgbCodeBuf */   

#define  fNoCompressNow  ((LONG)1<<(cbStrMax-1))  // flag compare for NoCompress

/* possible flags sent to ZeckWriteBlock */
#define  fForceTogether    1
#define  fForceNoCompress  2

  /***** EXTERNS *****/
extern  UINT  iMatchCur;      // as globals
extern  UINT  cbMatchCur;

extern  BYTE  fMask;	         // must remain between iterations
extern  LONG  fNoCompressFlags;
extern  BOOL  fFirstCall = fTrue;
extern  UINT  ibCharCur;
extern  UINT  ibStringCur;
extern  BYTE  rgbCodeBuf[cbCodeMax];
extern  UINT  ibCodeBuf;
extern  BYTE  rgbStartBuf[cbStrMax];
extern  UINT  ibStartBuf;


extern  GH    ghRoots;
extern  GH    ghNodes;		 // 64K!
extern  GH    ghRingBuf;

extern  QND   qndRoots;
extern  QND   qndNodes;
extern  ND    ndNil;

extern  QB    qbRingBuf;



  /***** EXTERN FUNCTIONS *****/
extern  void    ZeckInit( HF, QB, UINT );
extern  void    ZeckWriteTopic( QB, UINT, BOOL );
extern  void    ZeckReadBlock( HF, ULONG, QB );
extern  void    ZeckEnd();

extern  void    Compress();

extern  void    CbDecompress();

extern  void    Patch();
extern  BOOL    FNoCompress();
extern  UINT    CbNoCompressAdjust();
extern  void    MarkNoCompress( LONG, UINT, BYTE );
extern  void    SetNoCompress( BOOL );

extern  BOOL    FNearEndOfBlock( UINT );
extern  BOOL    FAtEndOfBlock();
extern  void    SetReadBuf( QB, UINT );
extern  BOOL    FReadByte( PB );
extern  void    SetWriteByte( HF, QB, UINT );
extern  BOOL    FWriteByte( BYTE );
extern  UINT    CWriteByteStraight( BYTE, UINT );
extern  void    SetPutBuf( QB );
extern  void    PutByte( BYTE );
extern  BOOL    FAllocateGlobals( BOOL );
extern  void    FreeGlobals();


/* what to do about errors??? */
#define rcOutOfMemory  (LONG) -2
