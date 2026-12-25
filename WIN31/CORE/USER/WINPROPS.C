#include "user.h"

typedef struct tagPROP
{
    ATOM   atom;
    HANDLE value;
} PROP;

typedef struct tagPROPTABLE
{
    int  cprop;
    PROP rgprop[1];
} PROPTABLE;

#define foreachprop(pprop, cprop, pprptab) \
    for ((pprop) = (pproptab)->rgprop, (cprop) = (pproptab)->cprop; --(cprop) >= 0; (pprop)++)

#define IsIntAtom(atom)     ((WORD)(atom) < 0xc000)

#define AtomFromKey(key)    (HIWORD(key) ? GlobalFindAtom(key) : (ATOM)LOWORD(key))

//==========================================================================

// Globals used during EnumProps so that
// deletion of properties works properly.
//
PROPTABLE* pproptabEnum = NULL;
PROP*	   ppropEnum = NULL;

// Internal atoms

ATOM atomCheckpointProp = NULL;
ATOM atomBwlProp = NULL;

//==========================================================================

BOOL API ISetProp(HWND hwnd, LPCSTR key, HANDLE value)
{
    ATOM atom;
    PROPTABLE* pproptab;
    int cprop;
    PROP* pprop;

    if (!CheckHwnd(hwnd))
        return(FALSE);

    atom = AtomFromKey(key);

    pproptab = (PROPTABLE*)hwnd->pproptab;

    if (!pproptab)
    {
	if (!(pproptab = (PROPTABLE*)AllocP(ST_PROP, sizeof(PROPTABLE))))
	    return FALSE;

	pproptab->cprop = 1;

	hwnd->pproptab = pproptab;
    }
    else
    {
	// If an atom was passed in, see if it already exists.
	//
	if (atom != NULL)
	{
	    foreachprop(pprop, cprop, pproptab)
	    {
		// If the property already exists, just replace the value.
		//
		if (pprop->atom == atom)
		{
		    pprop->value = value;
		    return TRUE;
		}
	    }
	}

	pproptab = (PROPTABLE*)LocalReAlloc((HLOCAL)pproptab,
		((pproptab->cprop + 1) * sizeof(PROP)) +
		sizeof(PROPTABLE) - sizeof(PROP),
		LMEM_MOVEABLE);

	if (!pproptab)
	    return FALSE;

	hwnd->pproptab = pproptab;
	pproptab->cprop++;
    }

    pprop = &pproptab->rgprop[pproptab->cprop - 1];

    // If a string pointer was passed in, add the atom again.
    // Otherwise, assume the caller is doing the atom management.
    //
    if (HIWORD(key))
	atom = GlobalAddAtom(key);

    pprop->atom  = atom;
    pprop->value = value;

    return TRUE;
}

#ifdef DISABLE
//
// NOTE: GetProp() implementation coded in assembly, in WINMISC2.ASM
//
HANDLE API IGetProp(HWND hwnd, LPCSTR key)
{
    ATOM atom;
    PROPTABLE* pproptab;
    int cprop;
    PROP* pprop;

    if (!(pproptab = (PROPTABLE*)hwnd->pproptab))
        return NULL;

    atom = AtomFromKey(key);
    if (atom == NULL)
        return NULL

    foreachprop(pprop, cprop, pproptab)
    {
	if (pprop->atom == atom)
	    return pprop->value;
    }
    return NULL;
}
#endif

HANDLE API IRemoveProp(HWND hwnd, LPCSTR key)
{
    ATOM       atom;
    PROPTABLE* pproptab;
    int        cprop;
    PROP*      pprop;
    BOOL       fInEnumProp;

    if (!(pproptab = (PROPTABLE*)hwnd->pproptab))
	return NULL;

    atom = AtomFromKey(key);
    fInEnumProp = (pproptab == pproptabEnum);

    foreachprop(pprop, cprop, pproptab)
    {
	if (pprop->atom == atom)
	{
	    HANDLE value = pprop->value;

	    // If we're deleting a property at or below ppropEnum,
	    // adjust it to reflect the fact that something was removed.
	    //
	    if (fInEnumProp && pprop <= ppropEnum)
		ppropEnum--;


	    if (--pproptab->cprop == 0)
	    {
		LocalFree((HLOCAL)pproptab);
		hwnd->pproptab = NULL;
	    }
	    else
	    {
		LCopyStruct(pprop + 1, pprop,
			((pproptab->cprop - (pprop - pproptab->rgprop)) * sizeof(PROP)) );

                if (!fInEnumProp)
		{
                    /* Don't do the ReAlloc if we are enumerating props since
		     * we will invalidate some pointers we hold during the
		     * enum. Since we're shrinking, the LocalReAlloc should
                     * succeed.
		     */
                    pproptab = 
		       (PROPTABLE*)LocalReAlloc((HLOCAL)pproptab,
		                     (pproptab->cprop * sizeof(PROP)) +
		                     sizeof(PROPTABLE) - sizeof(PROP),
		                     LMEM_MOVEABLE);
		}
	    }

	    // Delete the atom ONLY if it was passed in as a string.
	    //
	    if (HIWORD(key))
		GlobalDeleteAtom(atom);

	    return value;
	}
    }

    return NULL;
}

int API IEnumProps(HWND hwnd, PROPENUMPROC pfn)
{
    PROPTABLE* pproptab;
    int cprop;
    register PROP* pprop;
    register int result;
    BOOL fContinue;
    HANDLE value;

    pproptab = (PROPTABLE*)hwnd->pproptab;

    result = -1;
    if (!pproptab)
	return result;

    /* Set enum global so we know we can handle RemoveProps correctly. 
     */
    pproptabEnum = pproptab;

    foreachprop(pprop, cprop, pproptab)
    {
	LPCSTR lpch;
	char  rgch[256];

	// Don't enumerate the internal properties...
	//
	if (pprop->atom == atomCheckpointProp || pprop->atom == atomBwlProp)
	    continue;

	ppropEnum = pprop;

	if (!IsIntAtom(pprop->atom))
	{
	    GlobalGetAtomName(pprop->atom, rgch, sizeof(rgch));
	    lpch = rgch;
	}
	else
	{
	    lpch = MAKEINTATOM(pprop->atom);
	}

	// We're going to call the function: result 0.
	//
	result = 0;

	// Make a stack copy before we trash DS.
	//
	value = pprop->value;

	// Zap the segment registers so callee can't diddle USER's DS
	//
	_asm
	{
	    push    ds
	    mov     ax,ss
	    mov     es,ax
	    mov     ds,ax
	}

	fContinue = (*(PROPENUMPROC)pfn)(hwnd, lpch, value);

	_asm
	{
	    pop     ds
	}

	if (!fContinue)
	{
	    result = 1;
	    break;
	}

	// If some properties were deleted while we were
	// in the callback function, adjust pprop and cprop
	//
	if (ppropEnum != pprop)
          {
#ifdef DEBUG
            if (ppropEnum + 1 != pprop)
                DebugErr(DBF_WARNING, "Multiple properties removed during enumerate");
#endif
            pprop--;
          }
    }

    pproptabEnum = NULL;
    return result;
}

void FAR DeleteProperties(HWND hwnd)
{
    PROPTABLE* pproptab;
    int cprop;
    PROP* pprop;

    pproptab = (PROPTABLE*)hwnd->pproptab;

    if (!pproptab)
	return;

    foreachprop(pprop, cprop, pproptab)
    {
	if (pprop->atom == atomCheckpointProp)
	{
	    // Value is a CHECKPOINT*: free it.
	    //
	    LocalFree(pprop->value);
	}
	else if (pprop->atom == atomBwlProp)
	{
	    // Value is a PBWL: free it.
	    //
	    FreeHwndList((PBWL)pprop->value);
	}
	else
	{
	    // Inform user that a property was not removed
	    //
            DebugErr(DBF_WARNING, "DestroyWindow: Unremoved window property");
	    if (!IsIntAtom(pprop->atom))
		GlobalDeleteAtom(pprop->atom);
	}
    }

    LocalFree((HLOCAL)pproptab);
    hwnd->pproptab = NULL;
}
