/* register.c - Handles the Win 3.1 registration library.
 *
 * Created by Microsoft Corporation.
 */
 /* 
     WARNING!!
     The Mail Group is currently writing code that depends on the
     structures and constants used by the Packager. Please refrain
     from making unecessary changes to the structure of Package Objects,
     and coordinate any changes with the Mail Group. A future release
     of the Packager will incorporate the OLE "object handler" code being
     written by the Mail Group.
  */
#include <windows.h>
#include <shellapi.h>
#include "register.h"
#include "packager.h"           /* Needed for hInst */
#include "olerc.h"          /* Needed for string resource id */

char    szAppClassName[] = "Package";   /* Not NLS specific */

/* RegInit() - Prepare the registration database for calls.
 */
void FAR RegInit(HANDLE hInst) {
    char    sz[CBMESSAGEMAX];
    char    szVerb[CBMESSAGEMAX];   
    DWORD   dwBytes = (DWORD)CBMESSAGEMAX;

    /* If the server is not in the registration database, add it */
    if (RegQueryValue(HKEY_CLASSES_ROOT, szAppClassName, sz, &dwBytes)) {
        HKEY    hkey;
        
        if (RegOpenKey (HKEY_CLASSES_ROOT, NULL, &hkey))
            return;
        
        /* Add the server name string */
        LoadString(hInst, IDS_FILTER, sz, CBMESSAGEMAX);
        RegSetValue(HKEY_CLASSES_ROOT, szAppClassName, REG_SZ, sz, 
            lstrlen(sz) + 1);

        /* Add the server execute string */
        lstrcpy(sz, szAppClassName);
        lstrcat(sz, "\\protocol\\StdFileEditing\\server");
        RegSetValue(HKEY_CLASSES_ROOT, sz, REG_SZ, (LPSTR)"packager.exe", 13);

        /* Primary verb */
        lstrcpy(sz, szAppClassName);
        lstrcat(sz, "\\protocol\\StdFileEditing\\verb\\0");
        LoadString(hInst, IDS_PRIMARY_VERB, szVerb, CBMESSAGEMAX);      
        RegSetValue(HKEY_CLASSES_ROOT, sz, REG_SZ, szVerb, sizeof(szVerb));
        
        /* Secondary verb */
        lstrcpy(sz, szAppClassName);
        lstrcat(sz, "\\protocol\\StdFileEditing\\verb\\1");
        LoadString(hInst, IDS_SECONDARY_VERB, szVerb, CBMESSAGEMAX);        
        RegSetValue(HKEY_CLASSES_ROOT, sz, REG_SZ, szVerb, sizeof(szVerb));
        RegCloseKey(hkey);
    }
}

/* RegTerm() - Clean up and terminate the registration library.
 */
void FAR RegTerm(void) {
}

/* RegGetClassId() - Retrieves the string name of a class.
 *
 * Note:  Classes are guaranteed to be in ASCII, but should
 *        not be used directly as a rule because they might
 *        be meaningless if running non-English Windows.
 */
void FAR RegGetClassId(LPSTR lpstrName, LPSTR lpstrClass) {
    DWORD dwSize = KEYNAMESIZE;
    char szName[KEYNAMESIZE];

    if (HKEY_CLASSES_ROOT
     && !RegQueryValue(HKEY_CLASSES_ROOT, lpstrClass, (LPSTR)szName, &dwSize))
    lstrcpy(lpstrName, (LPSTR)szName);
    else
    lstrcpy(lpstrName, lpstrClass);
}

/* RegMakeFilterSpec() - Retrieves class-associated default extensions.
 *
 * This function returns a filter spec, to be used in the "Change Link"
 * standard dialog box, which contains all the default extensions which
 * are associated with the given class name.  Again, the class names are
 * guaranteed to be in ASCII.
 *
 * Returns:  The index nFilterIndex stating which filter item matches the
 *           extension, or 0 if none is found.
 */
int FAR RegMakeFilterSpec(LPSTR lpstrClass, LPSTR lpstrExt, LPSTR lpstrFilterSpec) {
    DWORD dwSize;
    char szClass[KEYNAMESIZE];
    char szName[KEYNAMESIZE];
    char szString[KEYNAMESIZE];
    unsigned int i;
    int  idWhich = 0;
    int  idFilterIndex = 0;

    if (HKEY_CLASSES_ROOT) {
    for (i = 0; !RegEnumKey(HKEY_CLASSES_ROOT, i++, szName, KEYNAMESIZE); ) {
            if (*szName == '.'              /* Default Extension... */

            /* ... so, get the class name */
             && (dwSize = KEYNAMESIZE)
             && !RegQueryValue(HKEY_CLASSES_ROOT, szName, szClass, &dwSize)

        /* ... and if the class name matches (null class is wildcard) */
         && (!lpstrClass || !lstrcmpi(lpstrClass, szClass))

            /* ... get the class name string */
             && (dwSize = KEYNAMESIZE)
             && !RegQueryValue(HKEY_CLASSES_ROOT, szClass, szString, &dwSize)) {

        idWhich++;      /* Which item of the combo box is it? */

        /* If the extension matches, save the filter index */
        if (lpstrExt && !lstrcmpi(lpstrExt, szName))
            idFilterIndex = idWhich;

                /* Copy over "<Class Name String> (*<Default Extension>)"
                 * e.g. "Server Picture (*.PIC)"
                 */
                lstrcpy(lpstrFilterSpec, szString);
                lstrcat(lpstrFilterSpec, " (*");
                lstrcat(lpstrFilterSpec, szName);
                lstrcat(lpstrFilterSpec, ")");
                lpstrFilterSpec += lstrlen(lpstrFilterSpec) + 1;

                /* Copy over "*<Default Extension>" (e.g. "*.PIC") */
                lstrcpy(lpstrFilterSpec, "*");
                lstrcat(lpstrFilterSpec, szName);
                lpstrFilterSpec += lstrlen(lpstrFilterSpec) + 1;
            }
        }
    } else {
        /* Default Handling */
        LoadString(hInst, IDS_ALLFILTER, lpstrFilterSpec, CBMESSAGEMAX);
        lpstrFilterSpec += lstrlen(lpstrFilterSpec) + 1;
        lstrcpy(lpstrFilterSpec, "*.*");
        lpstrFilterSpec += lstrlen(lpstrFilterSpec) + 1;
    }

    /* Add another NULL at the end of the spec */
    *lpstrFilterSpec = 0;

    return idFilterIndex;
}

/* RegCopyClassName() - Returns the ASCII class id from the listbox.
 */
BOOL FAR RegCopyClassName(HWND hwndList, LPSTR lpstrClassName) {
    BOOL    fSuccess = FALSE;
    DWORD   dwSize = 0L;
    HKEY    hkeyTemp;
    char    szClass[KEYNAMESIZE];
    char    szExec[KEYNAMESIZE];
    char    szKey[KEYNAMESIZE];
    char    szName[KEYNAMESIZE];
    int     i;
    int     iWhich;

    if (HKEY_CLASSES_ROOT) {
        iWhich = (int)SendMessage(hwndList, LB_GETCURSEL, 0, 0L);
        SendMessage(hwndList, LB_GETTEXT, iWhich, (DWORD)(LPSTR)szKey);

        for (i = 0; !fSuccess && !RegEnumKey(HKEY_CLASSES_ROOT, i++, szClass, KEYNAMESIZE); )
            if (*szClass != '.') {          /* Not default extension... */

                /* See if this class really refers to a server */
                dwSize = 0;
                hkeyTemp = NULL;
                lstrcpy(szExec, szClass);
                lstrcat(szExec, "\\protocol\\StdFileEditing\\server");

                if (!RegOpenKey(HKEY_CLASSES_ROOT, szExec, &hkeyTemp)) {
                    /* ... get the class name string */
                    dwSize = KEYNAMESIZE;
                    if (!RegQueryValue(HKEY_CLASSES_ROOT, szClass, szName, &dwSize)
                     && !lstrcmp(szName, szKey))
                        fSuccess = TRUE;

                    RegCloseKey(hkeyTemp);
                }
            }
    }

    if (fSuccess)
        lstrcpy(lpstrClassName, szClass);

    return fSuccess;
}

/* RegGetClassNames() - Fills the list box with possible server names.
 */
BOOL FAR RegGetClassNames(HWND hwndList) {
    BOOL    fSuccess = FALSE;
    DWORD   dwSize = 0L;
    HKEY    hkeyTemp;
    char    szClass[KEYNAMESIZE];
    char    szExec[KEYNAMESIZE];
    char    szName[KEYNAMESIZE];
    int     i;

    SendMessage(hwndList, LB_RESETCONTENT, 0, 0L);

    if (HKEY_CLASSES_ROOT) {
        for (i = 0; !RegEnumKey(HKEY_CLASSES_ROOT, i++, szClass, KEYNAMESIZE); )
            if (*szClass != '.') {          /* Not default extension... */

                /* See if this class really refers to a server */
                dwSize = 0;
                hkeyTemp = NULL;
                lstrcpy(szExec, szClass);
                lstrcat(szExec, "\\protocol\\StdFileEditing\\server");

                if (!RegOpenKey(HKEY_CLASSES_ROOT, szExec, &hkeyTemp)) {
                    /* ... get the class name string */
                    dwSize = KEYNAMESIZE;
                    if (!RegQueryValue(HKEY_CLASSES_ROOT, szClass, szName, &dwSize)) {
                        SendMessage(hwndList, LB_ADDSTRING, 0, (DWORD)(LPSTR)szName);
                        fSuccess = TRUE;
                    }
                    RegCloseKey(hkeyTemp);
                }
            }
    }

    return fSuccess;
}

void FAR RegGetExeName(LPSTR lpstrExe, LPSTR lpstrClass, DWORD dwBytes) {
    char szServer[KEYNAMESIZE];

    /* Add the server execute string */
    lstrcpy(szServer, lpstrClass);
    lstrcat(szServer, "\\protocol\\StdFileEditing\\server");
    RegQueryValue(HKEY_CLASSES_ROOT, szServer, lpstrExe, &dwBytes);
}
