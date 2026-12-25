/*
** lzpriv.h - Private information for LZEXPAND.DLL.
**
** Author:  DavidDi
*/


// Constants
/////////////

#define IN_BUF_LEN         (1 + 1024)  // size of input buffer
#define EXP_BUF_LEN        1024     // size of expanded data buffer
#define RING_BUF_LEN       4096     // size of ring buffer data area
#define MAX_RING_BUF_LEN   4224     // total size of ring buffer
#define MAX_CHAR_CODES     400      // maximum number of character codes

#define MAX_LZFILES        16       // maximum number of LZFile structs

#define LZ_TABLE_BIAS      1024     // offset of first LZFile entry in table of
                                    // handles, should be > 255
                                    //  (255 == largest possible DOS file handle)

#define STYLE_MASK         0xff0f   // wStyle mask used to determine whether
                                    // or not to set up an LZFile information
                                    // struct in LZOpenFile()
                                    // (used to ignore SHARE bits)

// Decoding bit flags used in LZFile.DecodeState.wFlags:

#define LZF_INITIALIZED     0x00000001 // 1 ==> buffers have been initialized
                                       // 0 ==> not initialized yet

// DOS Extended Error Codes

#define DEE_FILENOTFOUND   0x02     // File not found.  Awww...


// Types
/////////

typedef struct tagLZFile
{
   int dosh;                        /* DOS file handle of compressed file */

   BYTE byteAlgorithm;              /* compression algorithm */

   WORD wFlags;                     /* bit flags */

   unsigned long cbulUncompSize;    /* uncompressed file size */
   unsigned long cbulCompSize;      /* compressed file size */

   long lCurSeekPos;                /* expanded file pointer position */

   BYTE rgbyteInBuf[IN_BUF_LEN + 1];      /* input file buffer */

   BYTE rgbyteRingBuf[MAX_RING_BUF_LEN];  /* decoding ring buffer */

   BYTE rgbyteExpBuf[EXP_BUF_LEN];        /* expanded file data buffer */

   struct tagDecodeState            /* snapshot of decoding state */
   {
      struct tagLZState             /* snapshot of LZ decoding state */
      {
         unsigned uFlags;           /* high order description byte */
         int iRingBufPos;           /* current ring buffer offset */
      } LZState;

      struct tagBufState            /* snapshot of buffer states */
      {
         int iInBufPos;             /* index of next open input buffer entry */
         int iInBufEnd;             /* index past end of input file data */
         BOOL bLastUsed;            /* flag for returning an input byte to the input stream */

         int iExpBufPos;            /* index of next open expanded data buffer entry */
         int iExpBufEnd;            /* index past end of expanded data */

         long lExpBufStart;         /* expanded file offset of start of expanded data buffer */
      } BufState;
   } DecodeState;
} LZFile;


// Globals
///////////

#ifdef LZA_DLL
extern HANDLE      rghLZFileTable[MAX_LZFILES];
#else
extern LZFile FAR *rglpLZFileTable[MAX_LZFILES];
#endif


// Prototypes
//////////////

// state.c
void SetGlobalBuffers(LZFile FAR *pLZFile);
void SaveDecodingState(LZFile FAR *pLZFile);
void RestoreDecodingState(LZFile FAR *pLZFile);

