/****************************************************************************/
/*									    */
/*  WMCLASS.C - 							    */
/*									    */
/*	Window Class Management Routines				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"

#define GetExePtr(hInstance)	GetModuleHandle(MAKEINTATOM(hInstance))

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetClassPtr() -							    */
/*									    */
/*  Note: This returns a "pointer-to-PCLS" and not "PCLS". 		    */
/*        								    */
/*  If fUserModule is FALSE, then the given class name is searched among the*/
/*  classes registered by the module with hInstance alone.		    */
/*  If fUserModule is TRUE, then the given class name is searched among the */
/*  classed registered by USER module also in addition to the classes 	    */
/*  registered with hInstance.						    */
/*									    */
/*  Note: This can return a NULL if the classname is not found;	            */
/*        This can return a ptr to NULL if the class is not found;	    */
/*--------------------------------------------------------------------------*/

PPCLS FAR GetClassPtr(LPCSTR lpszClassName, HINSTANCE hInstance, BOOL fUserModule)
{
    ATOM atom;
    PPCLS ppcls;
    HANDLE hModule;

    PPCLS GetClassPtrASM();

    atom = LOWORD(lpszClassName);
    if (SELECTOROF(lpszClassName))
	atom = FindAtom(lpszClassName);

    if (atom == NULL)
	return NULL;

    hModule = hInstance;
    if (!fMessageBox)
	/* Map instance handle to module handle. */
	hModule = GetExePtr(hInstance);

    /* First, look up class using current module handle. */
    if (fMessageBox ||
	((*(ppcls = GetClassPtrASM(atom, hModule, FALSE)) == NULL) &&
	 fUserModule))
    {
	// If that fails, look for classes defined with CS_GLOBALCLASS
	//
	ppcls = GetClassPtrASM(atom, hModule, TRUE);

	// If that fails, look for those registers by USER
	//
	if (*ppcls == NULL)
	    ppcls = GetClassPtrASM(atom, hModuleWin, FALSE);
    }
    return(ppcls);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetClassName() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IGetClassName(HWND hwnd, LPSTR lpch, int cchMax)
{
  if (CheckHwnd(hwnd))
      return(GetAtomName(hwnd->pcls->atomClassName, lpch, cchMax));

  return(FALSE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RegisterClass() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

ATOM API IRegisterClass(CONST WNDCLASS FAR* lpwndcls)
{
    register PCLS pcls;
    register char *sz;
    LPSTR	  lpsz;
    PPCLS	  ppcls;
    BOOL	  fGlobal;
    WORD          winVer;

    /* Return FALSE if class already exists. */
    if ((ppcls = GetClassPtr(lpwndcls->lpszClassName, lpwndcls->hInstance, FALSE)) &&
	(*ppcls))
      {
        UserLogError(DBF_WARNING, ERR_REGISTERCLASS, "RegisterClass failed: class already exists");
        return(FALSE);
      }

    fGlobal = ((lpwndcls->style & CS_GLOBALCLASS) ? TRUE : FALSE);


    winVer = LOWORD(GetExpWinVer(lpwndcls->hInstance));

    /* All 2.x apps register classes as global for compatability reasons. */
    if (winVer < VER30)
	fGlobal = TRUE;

    /* Check if the class to be registered is a global class  */
    if (fGlobal)
    {
	/* Check if a global class already exists with this name */
	if (((ppcls = GetClassPtrASM(FindAtom(lpwndcls->lpszClassName),
	    GetExePtr(lpwndcls->hInstance), TRUE)) != NULL) && (*ppcls))
  	{
            DebugErr(DBF_ERROR, "RegisterClass failed: global class already exists");
	    return(FALSE);
	}
    }

    /* Alloc space for the class. */
    if (!(pcls = (PCLS)UserLocalAlloc(ST_CLASS, LPTR, sizeof(CLS) + lpwndcls->cbClsExtra)))
	return(FALSE);

    /* Copy over the shared part of the class structure. */
    LCopyStruct(lpwndcls, (LPSTR)&pcls->style, sizeof(WNDCLASS));

   if (pcls->hIcon == hIconSample)
     {
       /* If app uses generic icon, use the new windows generic icon.
	*/
       pcls->hIcon = hIconWindows;
     }
    /* If global, ensure that the bit is set. */
    if (fGlobal)
	pcls->style |= CS_GLOBALCLASS;

    /* Add the Class name to the atom table. */
    if ((pcls->atomClassName = AddAtom(pcls->lpszClassName)) == NULL)
	goto MemError;

    /* Zero out the class name. */
    pcls->lpszClassName = NULL;

    /* Make local copy of menu name. */
    lpsz = pcls->lpszMenuName;

    if (SELECTOROF(lpsz))
    {
	/* If string is empty, then they muffed it and we need to
	 * correct their brain damaged mistake.
	 */
	int cch = lstrlen(lpsz);

	if (cch == 0)
	{
	    pcls->lpszMenuName = (LPSTR)NULL;
	}
	else
	{
	    /* Alloc space for the Menu Name. */
	    if ((sz = (char *)UserLocalAlloc(ST_CLASS, LPTR, cch + 1)) == NULL)
	    {
		DeleteAtom(pcls->atomClassName);
MemError:
                DebugErr(DBF_ERROR, "RegisterClass failed: out of memory");
		LocalFree((HANDLE)pcls);
		return(FALSE);
	    }

	    lstrcpy((LPSTR)sz, lpsz);
	    pcls->lpszMenuName = (LPSTR)sz;
	}
    }

    if (pcls->hbrBackground >= (HBRUSH)(COLOR_ENDCOLORS + 1))
        /* Make class background brush private if it exists. 
	 */
        MakeObjectPrivate(pcls->hbrBackground, TRUE);

    /* Map instance handle to module handle. */
    pcls->hModule = GetExePtr(pcls->hModule);

    /* Stick window class identifier in there for IsWindow().  Hmmmm......
     * Whose Initials could these be?
     */
    pcls->clsMagic = ('N' | ('K' << 8));

    // Add this structure to the class list
    //
    pcls->pclsNext = pclsList;
    pclsList = pcls;

    /* Because Memory is allocated with ZEROINIT, pcls -> cWndReferenceCount
     * field is automatically initialised to zero.
     */

    /* Return the atom associated with this class.
     */
    if (winVer > VER30)
        return(pcls->atomClassName);
    else
        /* Stupid hosebag slackers who don't know their behind from a bool. 
	 */
        return(1);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*   UnregisterClass(lpszClassName, hInstance)				    */
/*									    */
/*    This API function is used to unregister a window class previously	    */
/*    registered by the Application.					    */
/*									    */
/*    Returns:								    */
/*            TRUE  if successful.					    */
/*	      FALSE  otherwise.						    */
/*									    */
/* NOTE:								    */
/*  1.The class name must have been registered earlier thro RegisterClass() */
/*  2.The class name should not be one of the predefined controll-classes   */
/*  3.All windows created with this class must be destroyed before calling  */
/*    this function.							    */
/*--------------------------------------------------------------------------*/

BOOL API IUnregisterClass(LPCSTR lpszClassName, HINSTANCE hInstance)
{
     register   PPCLS    ppcls;

     /* Check whether the given ClassName is already registered by the
     ** Application with the given handle.
     ** Return error, if either the Class does not exist or it does not
     ** belong to the given hInstance.
     */

     if (((ppcls = GetClassPtr(lpszClassName, hInstance, FALSE)) == NULL) ||
         (*ppcls == NULL))
       {
         if (*ppcls)
           {
             DebugErr(DBF_ERROR, "UnregisterClass failed: called from wrong app");
           }
         else
           {
             DebugErr(DBF_ERROR, "UnregisterClass failed: class doesn't exist");
           }
         return(FALSE);  
       }

     /* Check whether any windows created with this class still exist or not */
     /* If so, return error */

     if ((*ppcls)->cWndReferenceCount != 0)
       {
         DebugErr(DBF_ERROR, "UnregisterClass failed: class windows still exist");
	 return(FALSE);
       }

     /*   Release the Window Class and related information  */
     DelWinClass(ppcls);

     return(TRUE);  /* Successful */
}


/*----------------------------------------------------------------------*/
/*									*/
/*  GetClassInfo(hInstance, lpszClassName, lpWndCls)			*/
/*									*/
/*        This function Checks if the given class name is registered    */
/*  already by the given module identified by hInstance. If the class   */
/*  is not found, it returns FALSE;  If the class is found, then        */
/*  all the relevant information from the CLS structure is copied into  */
/*  the WNDCLASS structure pointed to by lpWndCls passed as the 	*/
/*  Parameter. If successful, it returns TRUE.				*/
/*  									*/
/*									*/
/*	If hInstance is NULL, then the user wants a pre-defined control */
/*  Class.								*/
/*									*/
/*----------------------------------------------------------------------*/

BOOL API IGetClassInfo(HINSTANCE hInstance, LPCSTR lpszClassName, WNDCLASS FAR* lpWndCls)
{
    PCLS  pcls;
    PPCLS ppcls;

    /* Check if the user wants only pre-defined controls */
    if (!hInstance)
	hInstance = hInstanceWin;

    /* Check if the given class is already registered or not */
    /* Parameter FALSE indicates that we don't want Global classes or 
     * predefined control-classes */

    if (((ppcls = GetClassPtr(lpszClassName, hInstance, FALSE)) == NULL) ||
        ((pcls = *ppcls) == NULL))
      {
	/* Check if any Global classes exist with this name */
	if(((ppcls = GetClassPtrASM(FindAtom(lpszClassName),
                                   GetExePtr(hInstance),
				   TRUE)) == NULL) || ((pcls = *ppcls) == NULL))
	    return(FALSE);
      }

    /* Copy all the fields common to CLS and WNDCLASS structures */
    LCopyStruct((LPSTR)&pcls -> style, lpWndCls, sizeof(WNDCLASS));

    /* The hInstance field of pcls contains module handle only and 
    ** not the instance handle; So, take the instance handle from 
    ** the incoming parameter itself;
    */

    lpWndCls->hInstance = hInstance;

    /* The lpszClassName field of pcls is null; So, use the parameter itself */

    lpWndCls->lpszClassName = lpszClassName;

    return((*ppcls)->atomClassName);  /* Successful */
}
