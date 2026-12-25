/*
 *        File:   transtbl.h
 *
 * Description:   Defines and prototype for Translation Table routine.
 *
 *   $Revision$
 *
 *       $Date$
 *
 *     $Author$
 *
 *    $Logfile$
 *
 *        $Log$
 */

#define TRANS_MIN (0x80)

HANDLE FAR PASCAL GetTransTable(HANDLE, LPSTR FAR *, SYMBOLSET);

