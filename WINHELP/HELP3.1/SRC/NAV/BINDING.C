/*****************************************************************************
*                                                                            *
*  BINDING.C                                                                 *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent: Binds string versions of Macro calls to actual calls.      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner: Robert Bunney                                              *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created by GShaw
*
*  07/16/90  RobertBu   Integrated new BINDING logic into application
*  07/19/90  RobertBu   Added the table rgmpWMErrWErrs and associaged code
*                       to map errors that come back from macros to WinHelp
*                       string errors.
*  07/25/90             I added the logic to treat both ':' and ';' as the
*                       separator character.
*  07/30/90             Combined wERRS_CLOSEBRACE and wERRS_TOOMANY since
*                       they both had the same error message.
*  08/21/90             Added code to correctly "skip over" hex numbers
*  10/04/90  LeoN       hwndTopic => hwndTopicCur; hwndHelp => hwndHelpCur
*  10/29/90  RobertBu   Added hfs as a var, now uses MSG_GETINFO to get
*                       global data for vars.
*  11/01/90  LeoN       remove Warning
*  12/06/90  RobertBu   Added code to prevent pushing parameter and calling
*                       of the function if it is DoNothing() (so that the
*                       stack would not be trashed in OS2 and SHED!)
*  12/13/90  LeoN       Execute change to generate error messages rather than
*                       call error directly. This avoids problems in error
*                       boxes on top of glossaries.
*  12/14/90  LeoN       Fix that fix for shed and hc.
*  02/04/91  RobertBu   Made the "hfs" variable a long for 32 Windows support
*  02/07/91  RobertBu   Removed unreferenced macros
*  02/15/91  RobertBu   Added the coBackground and coForeground macro
*                       variables (bug #905).
*  02/22/91  RobertBu   Fixed bug #931
*  02/27/91  RobertBu   Hack so we do not have a bogus HDS on return from a
*                       macro call (bug #920).
*  03/05/91  RobertBu   Added #pragma optimize() so that the above fix would
*                       "take" in non-debugging builds (bug #920).
*  04/09/91  RobertBu   made qchPath a fwFARSTRING (#1025)
*  04/29/91  LarryPo    Added FHexnum() macro, removed '-' from FDigit(),
*                       added PchSkipIntegerPch() function.
* 18-Dec-1991 RussPJ    3.1 #1285 - checking for macros in process
* 27-Jan-1992 RussPJ    3.1 #1412 - null-terminating macro variable names.
*
*****************************************************************************/

#define H_NAV
#define H_DE
#define H_STR
#define H_ASSERT
#if defined (WIN) && !defined (SHED)
#define H_GENMSG
#endif

#include <help.h>

#include "routines.h"
#include "macros.h"
#include "push.h"

_subsystem(BINDING);

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

                                        /* These prototypes are used to cast*/
                                        /*   function calls to get rid of   */
                                        /*   the warnings.                  */
typedef VOID (FAR PASCAL *INTPROC)(INT);
typedef VOID (FAR PASCAL *UINTPROC)(UINT);
typedef VOID (FAR PASCAL *ULONGPROC)(ULONG);
typedef VOID (FAR PASCAL *LONGPROC)(LONG);
typedef VOID (FAR PASCAL *WORDPROC)(WORD);
typedef VOID (FAR PASCAL *DWORDPROC)(DWORD);
typedef VOID (FAR PASCAL *QCHPROC)(QCH);
typedef VOID (FAR PASCAL *PCHPROC)(PCH);
typedef LONG (FAR PASCAL *VOIDPROC)(VOID);


typedef UINT    *PUI;
typedef ULONG   *PUL;

typedef struct
  {
  LONG lMacroReturn;                    /* Contains the return from macro.  */
  PCH  pchMacro;                        /* Points to the start of the macro */
                                        /*   to be executed.                */
  ME me;                                /* Contains an error structure      */
                                        /*  which is passed to the current  */
                                        /*  macro if needed.  This can then */
                                        /*  be used to look up any error if */
                                        /*  an external macro error occurs. */
  char    chPath[cbName];
  }     MI, NEAR * PMI;

typedef VOID (NEAR PASCAL *PFNVAR)(PMI pmi);
typedef LONG (NEAR PASCAL *LPFNVAR)(PMI pmi);

                                        /* The Internal Variable            */
                                        /*  structure is used to contain    */
                                        /*  the list of internal variables  */
                                        /*  available, their types, and     */
                                        /*  the functions associated with   */
typedef struct                          /*  retrieving their current        */
  {                                     /*  value.                          */
  PCH    pchName;                       /* Points to the variable name      */
  WORD   wReturn;                       /* Contains the vairable type       */
  PFNVAR pfnVar;                        /* Contains a pointer to the func   */
                                        /*   that return the current value  */
                                        /*   of the variable.               */
  } IV, NEAR * PIV;


/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define PUBLIC  extern          /* Public label.                */
#define EXPORT  FAR             /* Export function.             */

/*
**      The following constants are used to parse a macro expression and
**      its proto-type.
*/
#define chOpenBrace     '('
#define chCloseBrace    ')'
#define chSeparator1    ':'
#define chSeparator2    ';'
#define chStartQuote    '`'
#define chEndQuote      '\''
#define chQuote         '"'
#define chEscape        '\\'
#define chParamSep      ','
#define chReturnSep     '='
#define chShortSigned   'i'
#define chShortUnsigned 'u'
#define chNearString    's'
#define chLongSigned    'I'
#define chLongUnsigned  'U'
#define chFarString     'S'
#define chVoid          'v'

/*
**      The following are used as flags words when determining what type of
**      return a macro proto-type specifies.
*/

#define fwANY           0               /* any return.                  */
#define fwSHORTNUM      1               /* short int or unsigned.       */
#define fwLONGNUM       2               /* long int or unsigned.        */
#define fwNEARSTRING    3               /* near pointer.                */
#define fwFARSTRING     4               /* far pointer.                 */
#define fwVOID          5               /* void return.                 */

/*****************************************************************************
*                                                                            *
*                                Macros                                      *
*                                                                            *
*****************************************************************************/

#define FAlpha(ch) ((((ch) >= 'A') && ((ch) <= 'Z')) || (((ch) >= 'a') && ((ch) <= 'z')))
#define FDigit(ch) (((ch) >= '0' && (ch) <= '9'))
#define FHexnum(ch)  (FDigit(ch) || ((ch) >= 'A' && (ch) <= 'F') || \
                                    ((ch) >= 'a' && (ch) <= 'f'))
#define FCIdent(ch) (FAlpha(ch) || FDigit(ch) || (ch == '_'))
#define FNumParam(ch) ( ((ch) == chShortSigned)  || ((ch) == chShortUnsigned) \
                     || ((ch) == chLongUnsigned) || ((ch) == chLongSigned))
/*
*      These functions should maybe be replaced with internal WinHelp
**      functions.
*/

PMI  pmi;
UINT wReturn;

/*
**      The following are expected to be found globally.  Note that
**      HdeGetEnv() is currently not accessable outside of WinApp.
*/

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

PRIVATE PCH   NEAR PASCAL pchSkip              (PCH);
PRIVATE PCH   NEAR PASCAL PchSkipIntegerPch    (PCH);
PRIVATE UINT  NEAR PASCAL WExecuteMacro        (PMI, WORD);
PRIVATE BOOL  NEAR PASCAL FFindEndQuote        (PMI, char);
PRIVATE PCH   NEAR PASCAL PExtractTokenName    (PCH);
PRIVATE LONG  NEAR PASCAL LIntegerParameter    (PMI, PUI, UINT);
PRIVATE ULONG NEAR PASCAL UlUnsignedParameter  (PMI, PUI, UINT);
PRIVATE QCH   NEAR PASCAL QchStringParameter   (PMI, PUI, UINT);
PRIVATE WORD  NEAR PASCAL WCheckParam          (char, char);

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

PMI   pmi;
PUI   pwMacroError;
UINT  wReturn;

WORD rgmpWMErrWErrs[] =
 {
 0,                                     /* wMERR_NONE                       */
 wERRS_OOM,                             /* wMERR_MEMORY                     */
 wERRS_MACROPROB,                       /* wMERR_PARAM                      */
 wERRS_BADFILE,                         /* wMERR_FILE                       */
 wERRS_MACROPROB,                       /* wMERR_ERROR                      */
 wERRS_MACROMSG                         /* wMERR_MESSAGE                    */
 };

/* #########################################################################*/

/***************************************************************************
 *
 -  Name:      LCurrentWindow
 -
 *  Purpose:   This function is called in order to retrieve the window handle
 *             variable.
 *
 *  Arguments: pmi - pointer to macro information
 *
 *  Returns:   Returns a window handle.
 *
 ***************************************************************************/

PRIVATE LONG NEAR PASCAL LCurrentWindow(pmi)
PMI pmi;
  {
#if defined (WIN) && !defined (SHED)
  return GenerateMessage(MSG_GETINFO, GI_CURRHWND, NULL);
#else
  return 3L;
#endif
  }

/***************************************************************************
 *
 -  Name:      LAppWindow
 -
 *  Purpose:   This function is called in order to retrieve the window handle
 *             of the application.
 *
 *  Arguments: pmi - pointer to macro information
 *
 *  Returns:   Returns a window handle.
 *
 ***************************************************************************/

PRIVATE LONG NEAR PASCAL LAppWindow(pmi)
PMI pmi;
  {
#if defined (WIN) && !defined (SHED)
  return GenerateMessage(MSG_GETINFO, GI_MAINHWND, NULL);
#else
  return 660L;
#endif
  }


/***************************************************************************
 *
 -  Name:      QchSetCurrentPath
 -
 *  Purpose:   This function is called in order to set the current path in
 *             the internal path variable.
 *
 *  Arguments: pmi - pointer to macro information
 *
 *  Returns:   Returns a pointer to the internal variable containing
 *             the current path.
 *
 ***************************************************************************/

PRIVATE QCH NEAR PASCAL QchSetCurrentPath(pmi)
PMI pmi;
  {
#if defined (WIN) && !defined (SHED)
  HANDLE h;
  QCH    qch;

  h = (HANDLE)GenerateMessage(MSG_GETINFO, GI_HPATH, NULL);

  if (h != NULL)
    {
    qch = (QCH)GlobalLock(h);
    SzCopy(pmi->chPath, qch);
    }

  GlobalUnlock(h);
  GlobalFree(h);

  return (QCH)pmi->chPath;
#else
  return 0L;
#endif
  }

/***************************************************************************
 *
 -  Name:      HfsGet
 -
 *  Purpose:   Gets the handle to the file system for the current window.
 *
 *  Arguments: pmi - pointer to macro information
 *
 *  Returns:   Returns the handle to the file system -- ghNil returned in
 *               case of an error.
 *
 ***************************************************************************/

PRIVATE LONG NEAR PASCAL HfsGet(pmi)
PMI pmi;
  {
#if defined (WIN) && !defined (SHED)
  return GenerateMessage(MSG_GETINFO, (LONG)GI_HFS, (LONG)NULL);
#else
  return 0L;
#endif
  }

/***************************************************************************
 *
 -  Name:      LCoForeground
 -
 *  Purpose:   Get the foreground color for the current window.
 *
 *  Arguments: pmi - pointer to macro information
 *
 *  Returns:   Returns the foreground color obtained from MSG_GETINFO
 *
 ***************************************************************************/

PRIVATE LONG NEAR PASCAL LCoForeground(pmi)
PMI pmi;
  {
#if defined (WIN) && !defined (SHED)
  return GenerateMessage(MSG_GETINFO, (LONG)GI_FGCOLOR, (LONG)NULL);
#else
  return 0L;
#endif
  }

/***************************************************************************
 *
 -  Name:      LCoBackground
 -
 *  Purpose:   Gets the background color for the current window.
 *
 *  Arguments: pmi - pointer to macro information
 *
 *  Returns:   Returns the background color obtained from MSG_GETINFO.
 *
 ***************************************************************************/

PRIVATE LONG NEAR PASCAL LCoBackground(pmi)
PMI pmi;
  {
#if defined (WIN) && !defined (SHED)
  return GenerateMessage(MSG_GETINFO, (LONG)GI_BKCOLOR, (LONG)NULL);
#else
  return 0L;
#endif
  }

/***************************************************************************
 *
 -  Name:      LError
 -
 *  Purpose:   This function is called in order to return a pointer to the
 *             error structure.
 *
 *  Arguments: pmi - pointer to macro information
 *
 *  Returns:   Returns an error structure pointer.
 *
 *
 ***************************************************************************/

PRIVATE LONG NEAR PASCAL LError(pmi)
PMI pmi;
  {
  return (LONG)(QME)&pmi->me;
  }


/***************************************************************************
 *
 -  Name:      LTopicNo
 -
 *  Purpose:   Returns topic number of the current topic.
 *
 *  Arguments: pmi - pointer to macro information
 *
 *  Returns:   success: lTopicNo; failure: -1L
 *
 ***************************************************************************/

PRIVATE LONG NEAR PASCAL LTopicNo(pmi)
PMI pmi;
  {
#if defined (WIN) && !defined (SHED)
  return GenerateMessage(MSG_GETINFO, GI_TOPICNO, NULL);
#else
  return -1L;
#endif
  }


/*
**      This contains the list of internal variables available.  As with
**      macro names, comparison is case insensitive.
*/

IV iv[] =
  {
  "hwndContext",  fwLONGNUM,      LCurrentWindow,
  "hwndApp",      fwLONGNUM,      LAppWindow,
  "qchPath",      fwFARSTRING,    QchSetCurrentPath,
  "qError",       fwFARSTRING,    LError,
  "lTopicNo",     fwLONGNUM,      LTopicNo,
  "hfs",          fwLONGNUM,      HfsGet,
  "coForeground", fwLONGNUM,      LCoForeground,
  "coBackground", fwLONGNUM,      LCoBackground,
  pNil,           0,              pNil,
  };


/***************************************************************************
 *
 -  Name:      pchSkip
 -
 *  Purpose:   This function scans the given string, skipping
 *             characters that are considered whitespace, until either
 *             the end of the string or a non- white-space character is
 *             found.
 *
 *  Arguments: pchMacro - near pointer into a macro string.
 *
 *  Returns:   Returns a pointer to either the end of the string, or the
 *             first non-whitespace character.
 *
 ***************************************************************************/

PRIVATE PCH NEAR PASCAL pchSkip(pchMacro)
PCH pchMacro;
  {
  for (;;pchMacro++)
    {
    switch (*pchMacro)
      {
      case ' ':
      case '\t':
      case '\n':
      case '\r':
      case '\f':
      case '\v':
        break;
      default:
        return pchMacro;
      }
    }
  }

/***************************************************************************
 *
 -  Name:      PchSkipIntegerPch
 -
 *  Purpose:   This function scans the given string, skipping
 *             characters that are considered part of an unsigned
 *             integer, as scanned by the function ULFromQch()
 *             in adt\strcnv.c.
 *
 *  Arguments: pchInteger
 *
 *  Returns:   Returns a pointer to either the end of the string, or the
 *             first character that is not part of the integer.
 *
 ***************************************************************************/

PRIVATE PCH NEAR PASCAL PchSkipIntegerPch(pchInteger)
PCH pchInteger;
  {
  /* Check for "0x", indicating hexadecimal: */
  if ( pchInteger[0] == '0' && (pchInteger[1] == 'x' || pchInteger[1] == 'X' ) )
    {
    pchInteger += 2;
    while (FHexnum(*pchInteger)) pchInteger++;
    }
  else
    while (FDigit(*pchInteger)) pchInteger++;

  return pchInteger;
  }


/***************************************************************************
 *
 -  Name:     PExtractTokenName
 -
 *  Purpose:  This function extracts a valid token name from the given
 *            string.  A token name must begin with either an alpha
 *            character, or "_", and contain only alpha-numeric or "_"
 *            characters.
 *
 *  Arguments: pchMacro - near pointer into a macro string.
 *
 *  Returns:   Returns a pointer to the first character beyond the end
 *             of the token name found, or pNil if a token name could
 *             not be extracted from the string.
 *
 ***************************************************************************/

PRIVATE PCH NEAR PASCAL PExtractTokenName(pchMacro)
PCH pchMacro;
  {
  if (!FAlpha(*pchMacro) && (*pchMacro != '_'))
    return pNil;
  for (pchMacro++; FCIdent(*pchMacro); pchMacro++);
  return pchMacro;
  }


/***************************************************************************
 *
 -  Name:      LIntegerParameter
 -
 *  Purpose:   This function extracts a valid integer from the given string,
 *             advancing the current pointer to beyond the end of the number
 *             extracted.
 *
 *             A valid integer optionally begins with "-", followed by either
 *             a numeric sequence, or a macro.  If a macro is called, the
 *             return value of the macro is returned.
 *
 *  Arguments: pmi          - points to the current macro information block.
 *             pwMacroError - points to a buffer to contain any possible
 *                            macro error.
 *             wReturn      - Contains the type of return expected.  This is
 *                            used as the return type parameter to any macro
 *                            call made.
 *
 *  Returns:   Returns the number extracted or the number returned from any
 *             macro call.
 *
 ***************************************************************************/

PRIVATE LONG NEAR NEAR PASCAL LIntegerParameter(pmi, pwMacroError, wReturn)
PMI   pmi;
PUI   pwMacroError;
UINT  wReturn;
  {
  LONG    lReturn;
  BOOL    fPositive;


  pmi->pchMacro = pchSkip(pmi->pchMacro);
  if (*pmi->pchMacro == '-')
    {
    pmi->pchMacro++;
    fPositive = fFalse;
    }
   else
     fPositive = fTrue;
  if ((*pmi->pchMacro < '0') || (*pmi->pchMacro > '9'))
    {
    *pwMacroError = WExecuteMacro(pmi, wReturn);
    lReturn = pmi->lMacroReturn;
    }
  else
    {
    lReturn = (LONG)ULFromQch(pmi->pchMacro);
    pmi->pchMacro = PchSkipIntegerPch(pmi->pchMacro);
    }
  return fPositive ? lReturn : -lReturn;
  }


/***************************************************************************
 *
 -  Name:      UlUnsignedParameter
 -
 *  Purpose:   This function extracts a valid positive number from the
 *             given string, advancing the current pointer to beyond the
 *             end of the number extracted.
 *
 *             A valid positive number is specified either by a numeric
 *             sequence, or a macro.  If a macro is called, the return
 *             value of the macro is returned.
 *
 *  Arguments: pmi     - points to the current macro information block.
 *             wReturn - Contains the type of return expected.  This is
 *                       used as the return type parameter to any macro
 *                        call made.
 *
 *  Returns:   Returns the number extracted or the number returned from
 *             any macro call.
 *
 ***************************************************************************/

PRIVATE ULONG NEAR NEAR PASCAL UlUnsignedParameter(pmi, pwMacroError, wReturn)
PMI pmi;
PUI         pwMacroError;
UINT        wReturn;
  {
  ULONG   ulReturn;

  pmi->pchMacro = pchSkip(pmi->pchMacro);
  if ((*pmi->pchMacro < '0') || (*pmi->pchMacro > '9'))
    {
    *pwMacroError = WExecuteMacro(pmi, wReturn);
    return (ULONG)pmi->lMacroReturn;
    }

  ulReturn = ULFromQch(pmi->pchMacro);
  pmi->pchMacro = PchSkipIntegerPch(pmi->pchMacro);

  return ulReturn;
  }


/***************************************************************************
 *
 -  Name:      FFindEndQuote
 -
 *  Purpose:   This function locates a sub-string by looking for the
 *             specified end quotation character, and advancing the
 *             current pointer to that character.
 *
 *  Arguments: pmi   - Points to the current macro information block.
 *             chEnd - Contains the end quotation character being used
 *                     for this sub-string.
 *
 *  Returns:   TRUE if the end quotation character was found, else FALSE if
 *             a (char)0 character was encountered.
 *
 ***************************************************************************/

PRIVATE BOOL NEAR PASCAL FFindEndQuote(pmi, chEnd)
PMI  pmi;
char chEnd;
  {
  for (; *pmi->pchMacro != chEnd; pmi->pchMacro++)
  switch (*pmi->pchMacro)
    {
    case (char)0:
      return fFalse;
    case chEscape:
      SzCopy(pmi->pchMacro, pmi->pchMacro + 1);
      break;
    case chQuote:
      pmi->pchMacro++;
      if (!FFindEndQuote(pmi, chQuote))
        return fFalse;
      break;
    case chStartQuote:
      pmi->pchMacro++;
      if (!FFindEndQuote(pmi, chEndQuote))
        return fFalse;
      break;
    }
  return fTrue;
  }


/***************************************************************************
 *
 -  Name:      QStringParameter
 -
 *  Purpose:   A quoted string may use either the double quoted pair
 *             (""), or the single left and right quote pair (`') to
 *             signify the start and ending of a string.  When within
 *             the string itself, the bsol (\) may be used to
 *             specifically ignore the meaning of the following quoted
 *             character.  Also, pairs of embedded quotation marks may
 *             occur, as long as they do not interfere with the
 *             character pair used to signify the start and end of the
 *             string itself.
 *
 *  Arguments: pmi          - Points to the current macro information block.
 *             pwMacroError - Points to a buffer to contain any possible
 *                            macro error.
 *             wReturn      - Contains the type of return expected.  This
 *                            is used as the return type parameter to any
 *                            macro call made.
 *
 *  Returns:   Returns a pointer to the start of the string extracted or
 *             the pointer returned from any macro call.
 *
 ***************************************************************************/

PRIVATE QCH NEAR PASCAL QchStringParameter(pmi, pwMacroError, wReturn)
PMI  pmi;
PUI  pwMacroError;
UINT wReturn;
  {
  PCH     pchReturn;
  char    chEnd;

  pmi->pchMacro = pchSkip(pmi->pchMacro);
  switch (*pmi->pchMacro)
    {
    case chQuote:
      chEnd = chQuote;
      break;
    case chStartQuote:
      chEnd = chEndQuote;
      break;
    default:
      *pwMacroError = WExecuteMacro(pmi, wReturn);
      return (QCH)pmi->lMacroReturn;
    }
  pchReturn = ++pmi->pchMacro;
  if (!FFindEndQuote(pmi, chEnd))
    *pwMacroError = wERRS_UNCLOSED;
  else
   *(pmi->pchMacro++) = (char)0;
  return (QCH)pchReturn;
  }

/***************************************************************************
 *
 -  Name:      WCheckParam
 -
 *  Purpose:   This function makes a few error checks on the parameters to
 *             give better reporting information.
 *
 *  Arguments: chType     - the parameter type
 *             chNextChar - the first character of the next token.
 *
 *  Returns:   Returns an error value with wERRS_NONE indicating there
 *             is no error.
 *
 ***************************************************************************/

PRIVATE WORD NEAR PASCAL WCheckParam(chType, chNextChar)
char chType;
char chNextChar;
  {
  if (FNumParam(chType))
    {                                 /* Numbers cannot begin with quotes */
    if ((chNextChar == chQuote) || (chNextChar == chStartQuote))
      return wERRS_BADPARAM;
                                        /* Unsigns cannot begin with '-'    */
    if (   ((chType == chShortUnsigned) || (chType == chLongUnsigned))
        && (chNextChar == '-'))
      return wERRS_BADPARAM;

    if (!FCIdent(chNextChar) && (chNextChar != '-'))
      return wERRS_SYNTAX;
    }
  else                                /* Numbers or a minus sign mean     */
    {                                 /*  type mismatch for a string      */
    if ((chNextChar == '-') || FDigit(chNextChar))
      return wERRS_BADPARAM;
                                      /* A string parameter must begin    */
                                      /*   with a letter, an underscore   */
    if (   !FAlpha(chNextChar)        /*   a double quote or a start quote*/
        && (chNextChar != '-')
        && (chNextChar != chQuote)
        && (chNextChar != chStartQuote)
       )
      return wERRS_SYNTAX;
    }

  return wERRS_NONE;
  }

                                        /* Turn off aliasing so that ugly   */
                                        /*   hack will take.                */
#pragma optimize("a", off)

/***************************************************************************
 *
 -  Name:      WExecuteMacro
 -
 *  Purpose:   This function is called to execute the specified macro
 *             name.  A macro at the minimum contains a name followed
 *             by start and end parameter delimiters: "name()".
 *
 *             In order to make life a little easier for the caller, a
 *             NULL function (zero length) call is permissible, and
 *             returns wERRS_NONE.
 *
 *             The function expects to be able to first extract a
 *             valid function name and proto-type for that name, then
 *             push the parameters for that name onto the stack before
 *             calling the macro.  The act of resolving macro
 *             paramters may entail recursively calling this function
 *             for an embedded macro used as a macro parameter, and
 *             resolving variables.
 *
 *  Arguments: pmi     - Points to the current macro information block.
 *             wReturn - Contains the type of return expected.
 *                       This is used to compare against the actual
 *                       return type of the macro.  This can be set
 *                       to fwANY, in which case any return type is
 *                       acceptable.
 *
 *  Returns:  Returns a either wERRS_NONE if no error occurred, or an
 *            internal or external error number.
 *
 *
 ***************************************************************************/

PRIVATE UINT NEAR PASCAL WExecuteMacro(pmi, wReturn)
PMI   pmi;
UINT  wReturn;
  {
  PCH     pch;
  FARPROC lpfn;
  UINT    wMacroError;
  PCH     pchProto;
  char    chPrototype[cchMAXPROTO + 1];
  UINT    wReturnType;
  WORD    wStackUsed = 0;

#if defined (WIN) && !defined (SHED)
  /*------------------------------------------------------------*\
  | We need to check the safety of processing this macro
  \*------------------------------------------------------------*/
  if (FTestMacroFlag() ||
      GenerateMessage( MSG_GETINFO, GI_MACROSAFE, NULL ) == 0)
    {
    return wERRS_MACROREENTER;
    }
#endif
                                        /* Skip white space starting macro  */
  pmi->pchMacro = pchSkip(pmi->pchMacro);
                                        /* Found end of macro string -- no  */
  if (!*pmi->pchMacro)                  /*   execution or error             */
    return wERRS_NONE;
                                        /* Get macro name or other token.   */
  if ((pchProto = PExtractTokenName(pmi->pchMacro)) == pNil)
    return wERRS_BADNAME;

  pch = pchSkip(pchProto);
  if (*pch != chOpenBrace)              /* If we do not find an open brace  */
    {                                   /*   here then check for a variable.*/
    PIV piv;
    char    ch;

    ch = *pch;
    *pch = (char)0;
    {
    /*------------------------------------------------------------*\
    | Get rid of blanks in the macro.
    \*------------------------------------------------------------*/
    char *pchEnd = pch - 1;

    while (*pchEnd == ' ')
      --pchEnd;
    *(pchEnd + 1) = '\0';
    }
                                        /* Look through local variable table*/
    for (piv = iv; piv->pchName != pNil; piv++)
      {
      if (!WCmpiSz(piv->pchName, pmi->pchMacro))
        {
        *pch = ch;
                                        /* Check for return type match      */
        if ((wReturn != fwANY) && (wReturn != piv->wReturn))
          return wERRS_MISMATCHTYPE;
        pmi->pchMacro = pch;
        pmi->lMacroReturn = ((LPFNVAR)(piv->pfnVar))(pmi);
        return wERRS_NONE;
        }
      }
    return wERRS_UNDEFINEDVAR;
    }
  pch++;
                                        /* Null terminate function and find */
  *pchProto = (char)0;                  /*   its prototype.                 */
  if ((lpfn = QprocFindLocalRoutine(pmi->pchMacro, chPrototype)) == qNil)
    {
    if ((lpfn = QprocFindGlobalRoutine(pmi->pchMacro, chPrototype)) == qNil)
      return wERRS_NOROUTINE;           /* Routine not found, return error  */
    }
  pmi->pchMacro = pch;                  /* Skip past macro name             */
  pchProto = chPrototype;
                                        /* Get return type if it exists     */
  if (*pchProto && *(pchProto + 1) == chReturnSep)
    {
    switch (*(pchProto++))
      {
      case chShortSigned:
      case chShortUnsigned:
        wReturnType = fwSHORTNUM;
        break;
      case chNearString:
        wReturnType = fwNEARSTRING;
        break;
      case chLongSigned:
      case chLongUnsigned:
        wReturnType = fwLONGNUM;
        break;
      case chFarString:
        wReturnType = fwFARSTRING;
        break;
      case chVoid:
        wReturnType = fwVOID;
        break;
      default:
        return wERRS_RETURNTYPE;
      }
    pchProto++;
    }
  else
    wReturnType = fwVOID;

  if ((wReturn != fwANY) && (wReturn != wReturnType))
    return wERRS_MISMATCHTYPE;

  wMacroError = wERRS_NONE;

  for (; *pchProto;)
    {
    LONG    lParam;
    WORD    wSize;

    pmi->pchMacro = pchSkip(pmi->pchMacro);

    if ((*pmi->pchMacro) == chCloseBrace)
      {
      wMacroError = wERRS_TOOFEW;
      break;
      }

    if ((wMacroError = WCheckParam(*pchProto, *pmi->pchMacro)) != wERRS_NONE)
      break;

    switch (*(pchProto++))
      {
      case chShortSigned:
        lParam = LIntegerParameter(pmi, &wMacroError, fwSHORTNUM);
        wSize = sizeof(INT);
        break;
      case chLongSigned:
        lParam = LIntegerParameter(pmi, &wMacroError, fwLONGNUM);
        wSize = sizeof(LONG);
        break;
      case chShortUnsigned:
        lParam = (LONG)UlUnsignedParameter(pmi, &wMacroError, fwSHORTNUM);
        wSize = sizeof(UINT);
        break;
      case chLongUnsigned:
        lParam = UlUnsignedParameter(pmi, &wMacroError, fwLONGNUM);
        wSize = sizeof(ULONG);
        break;
      case chNearString:
        lParam = (LONG)QchStringParameter(pmi, &wMacroError, fwNEARSTRING);
        wSize = sizeof(PCH);
        break;
      case chFarString:
        lParam = (LONG)QchStringParameter(pmi, &wMacroError, fwFARSTRING);
        wSize = sizeof(QCH);
        break;
      default:
        wMacroError = wERRS_BADPROTO;
        break;
      }
    if (wMacroError != wERRS_NONE)
      break;
    else
      {                                 /* Push parameter on stack          */
      AssertF((wSize == 2) || (wSize == 4));
      if (wSize == 2)
        {
#if defined(OS2) || defined(SHED)
        if (lpfn != DoNothing)
#endif
          {
          ((UINTPROC)PushArg)((UINT)lParam);
          wStackUsed += 2;
          }

        }
      else
        {
#if defined(OS2) || defined(SHED)
        if (lpfn != DoNothing)
#endif

          {
          ((ULONGPROC)PushArg)((ULONG)lParam);
          wStackUsed += 4;
          }
        }
                                        /* Move to next parameter           */
      pmi->pchMacro = pchSkip(pmi->pchMacro);
                                        /* If ',' not there, then not enough*/
                                        /*   parameters                     */
      if (*pchProto && (*(pmi->pchMacro++) != chParamSep))
        wMacroError = wERRS_TOOFEW;
      }
    if (wMacroError != wERRS_NONE)
      break;
    }

  if (wMacroError != wERRS_NONE)
    {
    PopArgs(wStackUsed);
    return wMacroError;
    }

  pmi->pchMacro = pchSkip(pmi->pchMacro);

  if (*pmi->pchMacro == chCloseBrace)   /* We found the end of the macro    */
    {
    WORD wReturnSize;

    switch (wReturnType)
      {
      case fwVOID:
        wReturnSize = 0;
        break;
      case fwSHORTNUM:
      case fwNEARSTRING:
        wReturnSize = sizeof(WORD);
        break;
      case fwLONGNUM:
      case fwFARSTRING:
        wReturnSize = sizeof(DWORD);
        break;
      }

    pmi->pchMacro++;
    pmi->me.fwFlags = fwMERR_ABORT;
    pmi->me.wError = wMERR_NONE;
    *pmi->me.rgchError = (char)0;


#if defined(OS2) || defined(SHED)
    if (lpfn != DoNothing)
      pmi->lMacroReturn = ((VOIDPROC)lpfn)();
#else                                  /* Actually make the macro call     */


/*
   UGLY HACK ALERT!!!

   The following code is a VERY big (short term) hack.  What is going on is
   that other windows may bring up a message box or otherwise cause
   cause our messages to be processed for us.  Given the current state of
   of how we handle the HDS, it is possible to reenter the navigator and
   and overwrite the current HDS before our macro call returns.  To solve
   this problem in the short term, we are saving the HDS across the call.
   this fix depends on the fact that LGetInfo() will return the correct HDE
   that is in use by this function.

   A longer term solution (but a somewhat risky one for fixing at this late
   date), is to post all Execute commands so that we do not run from within
   a navigator call (and therefore do not have our "guts" open).

   Special note:  aliasing must be turned off for this code to work
                  correctly since the compiler will throw away the
                  hds assignment back to qde->hds if aliasing is on.
*/
      {
      HDE hde = (HDE)GenerateMessage(MSG_GETINFO, GI_HDE, NULL);
      HDS hds;
      QDE qde;

      if (hde)
        {
        qde = QdeLockHde(hde);
        hds = qde->hds;
        pmi->lMacroReturn = ((VOIDPROC)lpfn)();
        qde->hds = hds;
        UnlockHde(hde);
        }
      else
        pmi->lMacroReturn = ((VOIDPROC)lpfn)();

      }
#endif
    }
  else
    {
    wMacroError = wERRS_CLOSEBRACE;
    PopArgs(wStackUsed);
    }
  return wMacroError;
  }

#pragma optimize("", on)

/***************************************************************************
 *
 -  Name:       Execute
 -
 *  Purpose:    This function is called to execute a string containing a
 *              list of zero or more macro calls, separated by ":".
 *
 *
 *  Arguments:  qch - Points to the macro list to execute.
 *
 *  Returns:    Returns error code from the first macro that fails
 *              (or 0 for success).
 *
 *  Notes:      Syntax of the string is as follows:
 *              list            ::= NULL OR [macrolist]
 *              macrolist       ::= [macro] OR ([macro] ":" [macrolist])
 *              macro           ::= [name] "(" [paramlist] ")"
 *              name            ::= (ALPHA OR "_") [namechars]
 *              namechars       ::= NULL OR ALPHANUM OR "_"
 *              paramlist       ::= NULL OR [params]
 *              params          ::= [param] OR ([param] "," [params])
 *              param           ::= [posint] OR [int] OR [string] OR [macro] OR [var
 *              posint          ::= "0"..."9"
 *              int             ::= ("-" ([posint] OR [macro])) OR [posint]
 *              string          ::= (""" CHARS """) OR ("`" CHARS "'")
 *              var             ::= "hwndContext" OR "qchPath" OR "qError"
 *
 *              Example:        call1(5, "string", -call2()):call3("string")
 *                              call1(call1(call1(0))):call2()
 *
 *              Syntax of the proto-type is as follows:
 *              proto           ::= [return] [parmlist]
 *              return          ::= NULL OR ([rettype] "=")
 *              parmlist        ::= NULL OR [params]
 *              params          ::= [param] OR ([param] [params])
 *              param           ::= "i" OR "u" OR "s" OR "I" OR "U" OR "S"
 *              rettype         ::= [param] OR "v"
 *
 *                      Example:        "u=uSiS"
 *                                      "v="
 *                                      ""
 *                                      "S=uSs"
 *
 ***************************************************************************/

PUBLIC  WORD FAR PASCAL Execute(qch)
QCH qch;
  {
  MI    mi;                             /* Macro information structure      */
  UINT  wMacroError;                    /* Error from executing macro       */
  char rgchBuffer[cchMAXBINDING];       /* Local copy of binding (parsing   */
                                        /*   alters the string              */

  mi.pchMacro = rgchBuffer;
  if (CbLenSz(qch) >= cchMAXBINDING)
    {
#if defined (WIN) && !defined (SHED)
    GenerateMessage(MSG_ERROR, (LONG) wERRS_TOOLONG, (LONG) wERRA_RETURN);
#else
    Error(wERRS_TOOLONG, wERRA_RETURN);
#endif
    return wERRS_TOOLONG;
    }

  SzCopy(mi.pchMacro, qch);

  for (wMacroError = wERRS_NONE; *mi.pchMacro;)
    {                                 /* Execute first macro              */
    wMacroError = WExecuteMacro(&mi, fwANY);
    if (wMacroError != wERRS_NONE)    /* Stop executing if an error found */
      break;

    if (mi.me.wError != wMERR_NONE)
      {
      wMacroError = rgmpWMErrWErrs[mi.me.wError];
      break;
      }

    mi.pchMacro = pchSkip(mi.pchMacro);
                                      /* ':' or ';' expected here since   */
                                      /*   we are done executing the macro*/
    if (*mi.pchMacro)
      {
      if ((*(mi.pchMacro) != chSeparator1) && (*(mi.pchMacro) != chSeparator2))
        {
        wMacroError = wERRS_SEPARATOR;
          break;
        }
      else
        mi.pchMacro++;
      }
    }

  if (wMacroError != wERRS_NONE)
    {                                   /* The DLL sent the error string    */
    if (wMacroError == wERRS_MACROMSG)   /*   Note International issues!!!   */
      ErrorQch(mi.me.rgchError);
    else
#if defined (WIN) && !defined (SHED)
      GenerateMessage(MSG_ERROR, (LONG) wMacroError, (LONG) wERRA_RETURN);
#else
      Error(wMacroError, wERRA_RETURN);
#endif
    }
  return wMacroError;
  }



/*############################################################################
##############################################################################
##############################################################################
The following code is for the local stack concept.  The idea is to not use
the execution stack but to create a local stack and then to copy the data
to the real stack just before execution.  This concept allows is to retry
a macro that fails.  Currently this is #ifdefed out and for future work.
##############################################################################
##############################################################################
############################################################################*/

#ifdef LOCALSTACK

#define wSTACK_ALLOC    32

typedef struct
  {
  LH      lhStack;
  WORD    wSize;
  WORD    wTop;
  } LS, NEAR * PLS;

PRIVATE BOOL  NEAR PASCAL FLocalStackPush      (PLS, LONG, WORD);
PRIVATE VOID  NEAR PASCAL VLocalStackTerminate (PLS);
PRIVATE BOOL  NEAR PASCAL FLocalStackInit      (PLS);

extern LONG PASCAL LLocalStackCall(PUI, WORD, FARPROC, WORD);


LONG PASCAL LLocalStackCall(pui, wTop, farproc, cbReturn)
PUI     pui;
WORD    wTop;
FARPROC farproc;
WORD    cbReturn;
{
return 0L;
}

PRIVATE BOOL NEAR PASCAL FLocalStackInit(pls)
PLS pls;
  {
  pls->wSize = wSTACK_ALLOC;
  pls->wTop = 0;
  pls->lhStack = LhAlloc(LMEM_MOVEABLE, sizeof(LS) + wSTACK_ALLOC);
  return pls->lhStack != NULL;
  }

PRIVATE BOOL NEAR PASCAL FLocalStackPush(pls, lParam, wSize)
PLS  pls;
LONG lParam;
WORD wSize;
  {
/*   PUI     pui; */
  PUI     puiStack;

  if (pls->wTop + wSize > pls->wSize)
    {
    LH      lhStack;

    lhStack = LhResize(pls->lhStack, 0, pls->wSize + wSize + wSTACK_ALLOC);
    if (lhStack == NULL)
      return fFalse;
    pls->lhStack = lhStack;
    pls->wSize += wSize + wSTACK_ALLOC;
    }
  puiStack = (PUI)((PCH)PLockLh(pls->lhStack) + pls->wTop);
  pls->wTop += wSize;
  if (wSize == sizeof(DWORD))
    *(puiStack++) = (WORD)((lParam >> 16) & 0xFFFF);
  *puiStack = (WORD)lParam;
  UnlockLh(pls->lhStack);
  return fTrue;
  }

PRIVATE VOID NEAR PASCAL VLocalStackTerminate(pls)
PLS pls;
  {
  FreeLh(pls->lhStack);
  }

#endif
