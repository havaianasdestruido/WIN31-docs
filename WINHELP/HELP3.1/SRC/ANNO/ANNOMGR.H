/*****************************************************************************
*
*  annomgr.h
*
*  Copyright (C) Microsoft Corporation 1990.
*  All Rights reserved.
*
******************************************************************************
*
* Annotation Manager API functions
*
******************************************************************************
*
*  Revision History:
* 03-Dec-1990 LeoN      PDB changes
*
*****************************************************************************/

/*****************************************************************************
*
*                               Prototypes
*
*****************************************************************************/
extern HADS FAR PASCAL HadsCreateAnnoDoc(QDE, QRC);
extern HADS FAR PASCAL HadsOpenAnnoDoc(PDB, QRC);
extern BOOL FAR PASCAL FCloseAnnoDoc(HADS);
extern BOOL FAR PASCAL FGetPrevNextAnno(HADS, QMLA, QMLA, QMLA);
extern RC   FAR PASCAL RcReadAnnoData( HADS, QMLA, QCH, WORD, WORD FAR *);
extern RC   FAR PASCAL RcWriteAnnoData( HADS, QMLA, QCH, WORD);
extern RC   FAR PASCAL RcDeleteAnno( HADS, QMLA);
extern WORD FAR PASCAL WGetAnnoVersion( HADS );
extern BOOL FAR PASCAL FRemoveAnnoDoc( HADS );
extern BOOL FAR PASCAL FUpdateAnnoDoc( HADS );
