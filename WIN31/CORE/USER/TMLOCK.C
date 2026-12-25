/****************************************************************************/
/*									    */
/*  TMLOCK.C								    */
/*									    */
/*	Task Locking/Unlocking Routines 				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  LockMyTask() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This function locks/unlocks the current task. */

void API LockMyTask(fLock)

register BOOL fLock;

{
    if (hTaskLockInput)
	/* We don't want any other task to be locked (or unlocked) if we have
	 * called the debugging routine LockInput.
	 */
	return;

    LockCurrentTask(fLock);

    fTaskIsLocked = fLock;

    if (fLock)
    {
	/* Unlock the system queue */
	idSysLock = 0;
	hqSysLock = NULL;
    }
}
