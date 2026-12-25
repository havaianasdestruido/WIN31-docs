/*
 *      File:   getint.c
 *
 *              Returns number found between current buffer position and
 *              next separator char or end of string; if no number was
 *              found then returns zero.
 *
 * $Revision:   1.0  $
 *
 *     $Date:   18 Feb 1989 18:11:06  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   P:/deskjet/src/vcs/getint.c_v  $
 *
 *      $Log:   P:/deskjet/src/vcs/getint.c_v  $
 * 
 *    Rev 1.0   18 Feb 1989 18:11:06   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */


static int GetInt(LPSTR FAR *, char);
static int GetInt(bptr, sepchar)
	LPSTR FAR *bptr;
	char sepchar;
	{	
	int	tempint=0;
	while ((**bptr) && (**bptr != sepchar))
		{
		if (**bptr>= '0' && **bptr <= '9')
			{
			tempint = (tempint * 10) + (**bptr - '0');
			}
		(*bptr)++;
		}
	return tempint;
	}

