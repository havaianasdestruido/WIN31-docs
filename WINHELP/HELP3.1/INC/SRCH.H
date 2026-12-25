/***************************************************************************\
*
*  SRCH.H
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
****************************************************************************
*
*  Program Description: Search type definitions and function prototypes
*
*****************************************************************************
*
*  Revision History: Created June 12, 1989 by kevynct
*
\***************************************************************************/

/* REVIEW: The following information is duplicated in src\hc\hcbtree.h: */
/*----------------------------------------------------------------------*/
#define KWBTREENAME "|KWBTREE"   /* Btree file name for keywords */
#define QHFKWDATA   "|KWDATA"    /* file name conatining keyword occurences */
                                 /* each entry will be a offset to the topic */
                                  
typedef struct
  {
  INT iCount;                     /* no. of occurences of the keyword */
  long lOffset;                   /* offset to the occurence data     */
  } RECKW;   /* KeyWord B-TREE record */

#define TTLBTREENAME  "|TTLBTREE"   /* Title b-tree file name */
                                    /* key is the offset the topic */
/*----------------------------------------------------------------------*/
/* Are there similar defines for the HC? */
#define MAXKEYLEN    256
#define MAPNAME       "|KWMAP"

/*
 * SSREC : One for each search hit.  In Help 3.0, this is an FCL.
 * In Help 3.5, this is a physical address.  Both are LONG
 * REVIEW: This is rather gross.  We want to hide the actual on-disk
 * size somehow.
 */
typedef LONG SSREC;
typedef SSREC FAR *QSSREC;

/*
 * SS --  The "hit list" : a find count followed by a bunch of SSRECs
 */
typedef INT    ISS;     /*  The find count */
typedef struct
  {
  ISS cSSREC;
  SSREC   ssrecFirst;
  } SS, FAR *QSS;


/*
 * Search layer functions
 */
extern HSS     PASCAL HssGetHde(HDE);
extern HSS     PASCAL HssSearchHde(HDE, HBT, QCH, char);
extern ISS     PASCAL IssGetSizeHss(HSS);
extern RC      PASCAL RcGetLAFromHss(HSS, HDE, ISS, QLA);
extern RC      PASCAL RcGetTitleTextHss(HSS, HBT, ISS, QCH);
extern HBT     PASCAL HbtKeywordOpenHde(HDE, char);

/* The error variable: set within Search layer to help callers decide
 * what might have gone wrong.
 */
extern RC      PASCAL rcSearchError;
#define RcGetSearchError() rcSearchError
#define SetSearchErrorRc(rc) (rcSearchError = (rc))

/*
 * The search code saves the keyword used in the previous search (if any)
 */
extern char szSavedKeyword[];
#define SetSearchKeyword( sz )  SzCopy( szSavedKeyword, sz )
#define szDEFAULT_KEYWORD1 "defaulttopic"
#define szDEFAULT_KEYWORD2 "default"
#define chBtreePrefixDefault    'K'
