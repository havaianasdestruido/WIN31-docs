/*****************************************************************************
*                                                                            *
*  STACK.H                                                                   *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*   Stack module interface.                                                  *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner: johnsc                                                     *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

typedef GH HSTACK;

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

RC   FAR PASCAL RcInitStack(    HSTACK FAR *, WORD, WORD, void (FAR PASCAL *)( QV ) );
RC   FAR PASCAL RcFiniStack(    HSTACK );

BOOL FAR PASCAL FEmptyStack(    HSTACK );
WORD FAR PASCAL CElementsStack( HSTACK );

RC   FAR PASCAL RcPushStack(    HSTACK, QV );
RC   FAR PASCAL RcPopStack(     HSTACK );
RC   FAR PASCAL RcTopStack(     HSTACK, QV );

RC   FAR PASCAL RcGetIthStack(  HSTACK, WORD, QV ); // Not really stack ops,
RC   FAR PASCAL RcSetIthStack(  HSTACK, WORD, QV ); // but I need 'em.

/* EOF */
