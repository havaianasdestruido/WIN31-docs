#define RAWHIDE
/*****************************************************************************
*                                                                            *
*  FC.H                                                                      *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  Exports the FC manager function calls.                                    *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  KevynCT                                                   *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:                                                  *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created by RobertBu
*
*  10/29/90  RobertBu  Added hEntryMacro to the TOP structure
*  11/04/90  Tomsn     Use new VA address type (enabling zeck compression).
*  02/04/91  Maha       changed ints to INT
*
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

typedef HANDLE HFC;           /* Handle to a full context         */

typedef HANDLE HHF;           /* Help file handle                 */

typedef struct
  {
  LONG cbTopic;               /* Length of the topic.  This field
                               * will be -1 until the first call to
                               * CbTopicQde() (where it is initialized).
                               */

  BOOL fITO;                  /* fTrue if next and prev are given by ITO,    */
                              /* fFalse if they are PAs (temporary: FCLs)    */

  MTOP mtop;                  /* MTOP structure, containing next and prev    */
                              /* values, as well as the unique ID.           */

  GH   hTitle;                /* Handle to title data                       */
  LONG cbTitle;               /* Size of title                              */
  GH   hEntryMacro;           /* Macro to execute on entry to topic         */
  VA   vaCurr;                /* The VA which was asked for when this TOP
                               * struct was filled with HfcNear.  We use this
                               * value to determine which layout sub-region
                               * we are in (NSR or SR) when printing or
                               * doing anything where looking at the DE type
                               * will not tell us what sub-region we are in.
                               */
  } TOP, FAR *QTOP;


/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define FC_CLEAR
#define FC_MIDDLE   0
#define FC_FIRST    1
#define FC_LAST     2
#define FC_UNDEF    4
#define FC_ERROR    8

#define FCNULL 0L

#define  hhfNil (HANDLE)0              /* Nil help file handle              */
#define  tnNil (TN)0

#define HfcNear(qde, vaPos, qtop, hphr, qwErr) \
  HfcFindPrevFc(qde, vaPos, qtop, hphr, qwErr)
#define HfcNextHfc(hfc, qwErr, qde, vaMarkTop, vaMarkBottom)  \
 HfcNextPrevHfc(hfc, fTrue, qde, qwErr, vaMarkTop, vaMarkBottom)
#define HfcPrevHfc(hfc, qwErr, qde, vaMarkTop, vaMarkBottom)  \
 HfcNextPrevHfc(hfc, fFalse, qde, qwErr, vaMarkTop, vaMarkBottom)


/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

VA   FAR PASCAL VaFromHfc      (HFC);
HFC  FAR PASCAL HfcFindPrevFc  (QDE, VA, QTOP, GH, QW);
HFC  FAR PASCAL HfcNextPrevHfc (HFC, BOOL, QDE, QW, VA, VA);
QB   FAR PASCAL QobjLockHfc    (HFC);
VOID FAR PASCAL UnlockHfc      (HFC);
VOID FAR PASCAL FreeHfc        (HFC);
VOID FAR PASCAL CloseHhf       (HHF);
LONG FAR PASCAL TnNextHhf      (HFC, INT);
LONG FAR PASCAL CbDiskHfc      (HFC);
LONG FAR PASCAL CbTextHfc      (HFC);
VOID FAR PASCAL FlushCache     (VOID);
#ifdef RAWHIDE
VA   FAR PASCAL LdTextHfc      (HFC);
COBJRG PASCAL CobjrgFromHfc(HFC);
#endif
