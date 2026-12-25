/* makephr.h
 *
 *   Contains the single entry point to MakePhr library.
 */



/* Name:          RcMakePhr
 *
 * Purpose:       This routine generates a list of phrases to suppress
 *                during text compression.
 *
 * Arguments:     szInput -- name of input file containing ascii text.
 *                szOutput -- name of output file to contain the phrases.
 *                csz -- number of phrases to generate.  Use -1 for
 *                  default.
 *
 * Return value:  rcSuccess if successful, reason for failure if not
 *                (Currently, code from RcMegasortSz).
 */
RC PASCAL RcMakePhr( char *, char *, int );
