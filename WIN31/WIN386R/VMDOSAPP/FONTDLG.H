/***************************************************************************
 *  FONTDLG.H
 *
 *      Header file for the font selection dialog
 *
 *      Include after WINDOWS.H
 *
 ***************************************************************************/

#ifndef FONTDLG_H
#define FONTDLG_H

/* ----- Resource section ----- */

#include "dialogs.h"

#ifndef RC_INVOKED

/* ----- Prototypes ----- */

    void FAR PASCAL FontDlgInit(
        HANDLE hPrevInstance);

    void FAR PASCAL FontDlgCleanup(
        BOOL fAbortedRun);

    void FAR PASCAL FontDlgShow(void);

    WORD FAR PASCAL GetINIData(
        LPSTR lpFileName,
        int nCmdShow);

    void FAR PASCAL SaveINIData(void);

    LONG FAR PASCAL ComputeINIMax(
        LPPOINT lpPoint);

    void FAR PASCAL RestoreOldMaximizedState(void);

#endif /* #ifndef RC_INVOKED */

#endif /* #ifndef FONTDLG_H */
