#include <windows.h>

/*
** WEP()
**
** Handle DLL clean-up when DLL is removed from the system.
**
** Arguments:  fSystemExit - flag indicating whether or not the system is
**                           exiting
**
** Returns:    void
**
** Globals:    none
*/
void FAR PASCAL WEP(int fSystemExit)
{
   // There's nothing to clean up.
}

