/*****************************************************************************
*                                                                            *
*  FCPRIV.H                                                                  *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent: Include file for sharing private typedefs and prototypes   *
*                 in the full-context manager.                               *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner: Robert Bunney                                              *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

_subsystem(FCMANAGE);


/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

typedef struct {
   ULONG      lcbFc;                    /* Size in bytes of Full Context    */
   VA         vaPrev;                   /* Offset in TP of prev FC          */
   VA         vaCurr;                   /* Offset to current FCP            */
   VA         vaNext;                   /* Offset in TP of next FC          */
   ULONG      ichText;                  /* Offset with FCP to text          */
   ULONG      lcbText;                  /* Size of the text portion of FCP  */
   ULONG      lcbDisk;                  /* Size of the text portion of FCP  */
   COBJRG     cobjrgP;
   HHF        hhf;                      /* Topic Identifier                 */
   GH         hphr;                     /* Handle to phrase table           */
   } FCINFO;

typedef FCINFO FAR  *  QFCINFO;
typedef FCINFO      *   PFCINFO;
typedef FCINFO NEAR *  NPFCINFO;

typedef struct
  {
  VA      vaPrevFC;
  VA      vaNextFC;
  VA      vaText;
  ULONG   lcbUncompressed;
  BYTE    bObjType;
  }  EFCP, FAR *QEFCP;                  /* Expanded FCP;                    */

#define cbBUF_SIZE 6144                 /* Size of the read buffer          */
typedef struct
 {
  HHF         hhf;
  VA          vaBase;                   /* Position in file of block      */
  ULONG       lcbSize;                  /* Count of the valid characters  */
  char _near *pchBuffer;                /* Text buffer                    */
  LH          lhBuffer;                 /* Memory for text buffer.        */
 } RBUFF;                               /* R ead B uffer                  */

typedef RBUFF FAR  *  QRBUFF;
typedef RBUFF      *  PRBUFF;
typedef RBUFF NEAR *  NPRBUFF;

// This special value indicates a position outside of the topic:
#define vaBEYOND_TOPIC ((DWORD)-2)




/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

HFC  PASCAL HfcCreate     (QDE, VA, HPHR, QW);
WORD PASCAL WGetIOError   (void);
GH   PASCAL GhFillBuf(QDE, ULONG, QUL, QW);
void PASCAL ReleaseBuf( SZ szDummy );

#define ValidateF(x)
