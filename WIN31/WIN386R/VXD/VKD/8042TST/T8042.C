/*******************************************************************************
*
*   Title:      T8042 - test 8042 type
*
*   Module:     T8042.C - main module
*
*   Version:    x.xx
*
*   Date:       April 15, 1988
*
*   Author:     Steve Preston
*
********************************************************************************
*
*   Change Log:
*
* Date       Revision   Description
* --------   --------   --------------------------------------------------------
* 04/15/88              original
*
********************************************************************************
*
*   Functional Description:
*       This routine calls an assembly language routine to test for the
*       presence of a PS/2 compatible 8042.
*
********************************************************************************
*
*   General Structure:
*
*******************************************************************************/

#define TRUE    1
#define FALSE   0

#include "kp.h"
#include "8042.h"

/*******************************************************************************
*       EXTERNALS
*******************************************************************************/
extern int      test_8042_type();
extern int      IsAT8042();
extern int      ex_send_8042_command_get_data();
extern void     send_8042_command_data();

void main(argc,argv)
char argc;                              /* # of command line arguments  */
char *argv[];                           /* arguments                    */
{

    printf(" The 8042 in this machine is %s compatible.\n",
                ( IsAT8042() ? "AT" : "PS/2" ) );

}

/* IsAT8042
 *   returns TRUE if AT 8042, FALSE if PS/2 8042
 */
int IsAT8042() {

    int    type;
    int    tmpCmdByte;
    int    initialCmdByte;

    /* determine the initial 'state' of the 8042 - used at termination
     * Interrupts are disabled during this event.
     */
    if ( (initialCmdByte = ex_send_8042_command_get_data(READ_CMD_BYTE)) < 0 )
        return( TRUE );         /* keyboard is locked -> assume AT 8042 */

        /* turn off KBD & AUX interrupt enable bits of the 8042 command byte.
         */
    tmpCmdByte = initialCmdByte & 0x0FC;

        /* turn on Disable KBD & AUX device bits of the 8042 command byte.
         */
    tmpCmdByte |= 0x0030;
    send_8042_command_data( WRITE_CMD_BYTE, tmpCmdByte );

        /* Determine whether this is a AT 8042
         */
    switch ( test_8042_type() )
    {
    case INV_ENV_EXIT:          /* AT 8042 */
        type = TRUE;
        break;
    case ALR_LKD_EXIT:          /* Keyboard is locked */
        type = TRUE;            /* assume AT style */
        break;
    default:
        type = FALSE;           /* PS/2 8042 */
        break;
    }

    send_8042_command_data( WRITE_CMD_BYTE, initialCmdByte );

    return( type );
}
