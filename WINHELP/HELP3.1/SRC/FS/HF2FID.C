#define H_FS
#define H_BTREE
#define H_ASSERT
#define H_MEM
#define H_LLFILE

#include  <help.h>

#include  "fspriv.h"

RC FAR PASCAL RcConvertHfToFid( HF, FID FAR *, QL, QL );


/***************************************************************************\
*
* Function:     RcConvertHfToFid( hf, qfid, qlifBase, qlcbFile )
*
* Purpose:      Convert an HF into fid, base, and size
*
* Method:       Make sure the file isn't dirty.  If it is, we don't
*               consider it safe to give the FD to someone else.
*               Open the FD from QFSHR.  We can't pass or even dup()
*               the FID, because we don't want to share file pointers.
*
* ASSUMES
*
*   args IN:    hf - HF to convert to a fid
*
* PROMISES
*
*   returns:    rcSuccess       - it worked
*               rcNoPermission  - file was dirty or sharing violation(?)
*               rcBadArg        - ?
*               rcNoExists      - internal error (probably cd & relative FD)
*               rcNoFileHandles - out of file handles
*               rcFailure       - other error (?)
*
*   args OUT:   
*               qfid      - gets a fid (opened readonly)
*               qlifBase  - gets seek offset of base of file data
*               qlcbFile  - gets size of "file" in bytes
*
* Notes:        
*
\***************************************************************************/
RC FAR PASCAL
RcConvertHfToFid( hf, qfid, qlifBase, qlcbFile )
HF hf;
FID FAR *qfid;
QL qlifBase, qlcbFile;
{
  QRWFO qrwfo;
  QFSHR qfshr;


  AssertF( hf != hNil );
  AssertF( qfid != qNil );
  AssertF( qlifBase != qNil );
  AssertF( qlcbFile != qNil );

  qrwfo = QLockGh( hf );

  if ( qrwfo->bFlags & fFSDirty )
    {
    /* we don't give fids of temp files:  too dangerous */
    FreeGh( hf );
    return rcNoPermission;
    }

  qfshr = QLockGh( qrwfo->hfs );

  /* REVIEW: qfshr->fd must still be valid (drive + rooted path) */

  if ( fidNil != ( *qfid = FidOpenFm( qfshr->fm, wRead | wShareAll ) ) )
    {
    *qlifBase = qrwfo->lifBase + LSizeOf( FH );
    *qlcbFile = qrwfo->lcbFile;
    }

  UnlockGh( qrwfo->hfs );
  UnlockGh( hf );

  return RcGetIOError();
}

/* EOF */
