/****************************************************************************/
/*									    */
/*  WINMGR.H -								    */
/*									    */
/*	Window Management Defines and Structures			    */
/*									    */
/****************************************************************************/

/* NOTE: USER.H must be included before this file. */

#define GWL_STATE (GWL_STYLE - 2)

/* Property list checkpoint int */
#define PROP_CHECKPOINT     MAKEINTATOM(atomCheckpointProp)

/* Define the move/size commands. These are defined in this way on purpose!
 * This way sides added together always get a unique value less than eight.
 * That way we get a unique command value for each moveable part of the rect.
 *
 *       4           5
 *        \ ___3___ /
 *         |       |
 *         1       2
 *         |_______|
 *        /    6    \
 *       7           8
 */
#define MVKEYSIZE     0
#define MVLEFT        1
#define MVRIGHT       2
#define MVTOP         3
#define MVTOPLEFT     4
#define MVTOPRIGHT    5
#define MVBOTTOM      6
#define MVBOTTOMLEFT  7
#define MVBOTTOMRIGHT 8
#define MVMOVE        9
#define MVKEYMOVE     10
#define MVSIZEFIRST   MVLEFT

#ifdef OLDCODE

/* Space between icon slots. */
#define PARKDXEXTRA     3
#define PARKDYEXTRA     1

/* ParkIcon() flags */
#define PI_LEAVE        0   /* leave parking slot */
#define PI_INORDER      1   /* park in orderly fashion */
#define PI_ATSPOT       2   /* park in this spot, if possible */
#define PI_ISEMPTY      3   /* is this spot empty? */
#define PI_BOGUS	-99 /* initial x,y coord for minimized checkpoint */

#endif

#define AW_USE       1
#define AW_SKIP      3

#define SW_MDIRESTORE	0xCC	/* special MinMaximize() command for MDI */

CHECKPOINT * FAR PASCAL CkptRestore(HWND hwnd, RECT rcWindow);
HWND NEAR PASCAL CreateIconTitle(HWND);
