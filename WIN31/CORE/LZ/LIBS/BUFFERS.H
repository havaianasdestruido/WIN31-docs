/*
** buffers.h - Function prototypes and global variables used to manipulate
** buffers used in I/O and expansion.
**
** Author:  DavidDi
*/


// Constants
/////////////

// N.b., rgbyteInBuf[] allocated with one extra byte for UnreadByte().
#define MAX_IN_BUF_SIZE    32768U   // maximum size of input buffer
#define MAX_OUT_BUF_SIZE   32768U   // maximum size of output buffer

#define IN_BUF_STEP        1024U    // decrement sizes used in I/O buffer
#define OUT_BUF_STEP       1024U    // allocation in InitBuffers()

#define FLUSH_BYTE         ((BYTE) 'F')   // dummy character used to flush
                                          // rgbyteOutBuf[] to output file

#define END_OF_INPUT       500      // ReadInBuf() EOF flag for input file

// DOS file handle flag indicating that the compression savings should be
// computed, but no output file written.
#define NO_DOSH            (-2)

#define READ_IT            TRUE     // GetIOHandle() bRead flag values
#define WRITE_IT           FALSE


// Globals
///////////

extern BYTE FAR *rgbyteInBuf;      // input buffer for reads
extern BYTE FAR *pbyteInBufEnd;    // pointer past end of rgbyteInBuf[]
extern BYTE FAR *pbyteInBuf;       // pointer to next byte to read from
                                       // rgbyteInBuf[]

extern BYTE FAR *rgbyteOutBuf;     // output buffer for writes
extern BYTE FAR *pbyteOutBufEnd;   // pointer past end of rgbyteOutBuf[]
extern BYTE FAR *pbyteOutBuf;      // pointer past last byte to write from
                                       // rgbyteOutBuf[]

extern BYTE FAR *rgbyteRingBuf;    // ring buffer for expansion

extern int cbMaxMatchLen;              // longest match length for current
                                       // algorithm

// Flag indicating whether or not rgbyteInBuf[0], which holds the last byte
// from the previous input buffer, should be read as the next input byte.
// (Only used so that at least one unReadUChar() can be done at all input
// buffer positions.)
extern BOOL bLastUsed;

extern long cblInSize,                 // size in bytes of input file
            cblOutSize;                // size in bytes of output file

extern unsigned ucbInBufLen,           // length of input buffer
                ucbOutBufLen;          // length of output buffer


// Macros
//////////

// Read a byte (buffered) from input file.  Stores byte read in argument.
// Returns TRUE if successful, or one of ReadInBuf()'s error codes if
// unsuccessful.
#define ReadByte(byte)        ((pbyteInBuf < pbyteInBufEnd) ? \
                               ((byte = *pbyteInBuf++), TRUE) : \
                               ReadInBuf((BYTE ARG_PTR *)&byte, doshSource))

// Put at most one byte back into the buffered input.  N.b., may be used at
// most (pbyteInBuf - &rgbyteInBuf[1]) times.  E.g., may be used only once at
// beginning of buffer.  Return value is always TRUE.
#define UnreadByte()          ((pbyteInBuf == &rgbyteInBuf[1]) ? \
                               (bLastUsed = TRUE) : \
                               (--pbyteInBuf, TRUE))

// Write a byte (buffered) to output file.  Returns TRUE if successful, or
// one of WriteOutBuf()'s error codes if unsuccessful.  ALWAYS increments
// cblOutSize.
#define WriteByte(byte)       ((pbyteOutBuf < pbyteOutBufEnd) ? \
                               ((*pbyteOutBuf++ = byte), cblOutSize++, TRUE) : \
                               (cblOutSize++, WriteOutBuf(byte, doshDest)))

// Flush output buffer.  DOES NOT increment cblOutSize.  N.b., you cannot
// perform a valid UnreadByte() immediately after FlushOutputBuffer() because
// the byte kept will be the bogus FLUSH_BYTE.
#define FlushOutputBuffer(dosh)  WriteOutBuf(FLUSH_BYTE, dosh)

// Reset buffer pointers to empty buffer state.
#define ResetBuffers()        {  pbyteInBufEnd = &rgbyteInBuf[1] + ucbInBufLen; \
                                 pbyteInBuf = &rgbyteInBuf[1] + ucbInBufLen; \
                                 bLastUsed = FALSE; \
                                 pbyteOutBufEnd = rgbyteOutBuf + ucbOutBufLen; \
                                 pbyteOutBuf = rgbyteOutBuf; \
                                 cblOutSize = 0L; \
                              }


// Prototypes
//////////////

// buffers.c
extern int ReadInBuf(BYTE ARG_PTR *pbyte, int doshSource);
extern int WriteOutBuf(BYTE byteNext, int doshDest);

// init.c
extern BOOL InitGlobalBuffers(void);
extern void FreeGlobalBuffers(void);
extern int GetIOHandle(char ARG_PTR *pszFileName, BOOL bRead,
                       int ARG_PTR *pdosh);


