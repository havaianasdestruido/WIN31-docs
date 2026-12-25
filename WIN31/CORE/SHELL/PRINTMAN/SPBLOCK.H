/*
**  Copyright (c) 1991 Microsoft Corporation
*/
//===========================================================================
// FILE                         spblock.h
//
// MODULE                       Queue Processor Blocks stuff
//
// PURPOSE                      Defines block structure used by drivers
//                              to pass data to the Print Manager/QPs
//
// DESCRIBED IN                 Jumbo Queue Processor Interface Spec
//
// EXTERNAL INTERFACES          n/a
//
// INTERNAL INTERFACES          n/a
//
// MNEMONICS                    n/a
//
// HISTORY  ??/??/91 v-benb     (Mike DeLaurentis, ElseWare) created
//          01/16/92 steveflu   various changes, reformatted
//
//===========================================================================

#define QPBLOCKSIGNATURE "PM Blocks v1.0"
typedef struct _tagBLOCKHEAD
{
    char szNotice[32];        /* id string that flags blocked file     */
    char szQPPath[80];        /* name of queue processor to use        */
    WORD wLenDevData;         /* length of device data that follows    */
} BLOCKHEAD, *PBLOCKHEAD;



