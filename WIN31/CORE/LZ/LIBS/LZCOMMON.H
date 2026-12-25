/*
** lzcommon.h - Shared information for LZ modules.
**
** Author:  DavidDi
*/


// Constants
/////////////

#define RING_BUF_LEN       4096        // size of ring buffer
#define MAX_RING_BUF_LEN   4224        // size of ring buffer - from LZFile
                                       // struct declaration in lzexpand.h

#define NIL                RING_BUF_LEN   // flag index used in binary search
                                          // trees

#define BUF_CLEAR_BYTE     ((BYTE) ' ')   // rgbyteRingBuf[] initializer

#define MAX_LITERAL_LEN    2           // encode string into position and
                                       // length if match length greater than
                                       // this value (== # of bytes required
                                       // to encode position and length)

#define FIRST_MAX_MATCH_LEN   0x10     // ALG_FIRST used this length
#define LZ_MAX_MATCH_LEN      (0x10 + MAX_LITERAL_LEN)
#define LZA_MAX_MATCH_LEN     64
                                       // upper limit for match length
                                       // (n.b., assume length field implies
                                       // length += 3)

// Maximum number of bytes LZDecode() and LZADecode() will expand beyond
// position requested.
#define MAX_OVERRUN        ((long)cbMaxMatchLen)


// Globals
///////////

extern int iCurMatch,      // index of longest match (set by LZInsertNode())
           cbCurMatch;     // length of longest match (set by LZInsertNode())

extern unsigned uFlags;    // LZ decoding description byte

extern int iCurRingBufPos; // ring buffer offset

// Prototypes
//////////////

// lzcommon.c
extern void LZInitTree(void);
extern void LZInsertNode(int nodeToInsert, BOOL bDoArithmeticInsert);
extern void LZDeleteNode(int nodeToDelete);

// lzcomp.c
extern int LZEncode(int doshSource, int doshDest);

// lzexp.c
extern int LZDecode(int doshSource, int doshDest, long cblExpandedLength,
                    BOOL bRestartDecoding, BOOL bFirstAlg);

