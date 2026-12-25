/******************************************************************************
 *   KP.H - KP Equates
 *****************************************************************************/

/* Exit Return Codes
 */
#define OK_EXIT                 0       /* Successful operation               */ 
#define ESC_EXIT                1       /* User exited entry with <ESC>       */
#define ALR_LKD_EXIT            2       /* Keyboard already locked upon entry */
#define KBD_ERR_EXIT            3       /* Error conversing with the keyboard */
#define INV_ENV_EXIT            4       /* Operating in invalid HW or SW env. */

#define SEND_C_TO               -1      /* send command time out        */
#define SEND_D_TO               -2      /* send data time out           */
#define GET_C_TO                -3      /* get command time out         */
#define GET_D_TO                -4      /* get data time out            */
