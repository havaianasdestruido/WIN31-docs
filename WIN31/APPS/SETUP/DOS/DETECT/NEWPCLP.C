
/*************************************************************************
 
 NEWPCLP.C

 Created 12/19/91 w-johny

 This file contain the modification on dsudnet.c (one level up from this)
 that will allow the detection of version number of the running PCLP.
 Currently there is no detection code in setup for the version detection
 for PCLP. The modification has not been added into the setup because
 the Windows setup for all version of PCLP are the same. Furthermore, this
 code was written after the beta 3.

 To added PCLP version detection function

 1. add the function "GetVersionfrom_Networkmsg" into the file dsudnet.c

 2. Replace the function "DetectPC_LAN_Program" in the file dsudnet.c by
    the appropriate lines from the "DetectPC_LAN_Program" in this file.

 Testing: This modifications has only been tested on a PCLP 1.34 and 1.31
	  on both enhacned and basic configuration.

 *************************************************************************/

/**********************************************************************
 *
 * Determine the version number of PCLP by hacking on the network.msg
 * under lanroot
 *
 * INPUT : fullpath of the network.msg file under lanroot
 *
 * OUTPUT: return version of PCLP if it can be found, return 0 if 
 *	   it is not found
 *
 * DEPENDENCY: C function Bcd
 *
 **********************************************************************/
unsigned long GetVersionfrom_Networkmsg( szNetworkMsg )
char *szNetworkMsg;
{
    int  hFile;
    int  iCount=0x2435;
    char npcbuffer[10];
    unsigned long uMajor;
    unsigned long uMinor;

    if ( -1 == (hFile = open(szNetworkMsg, O_BINARY|O_RDONLY)) )
	return 0L;

    if (-1L == lseek(hFile, (long)iCount, SEEK_SET) )
    {
	close(hFile);
	return 0L;
    }

    if (-1 == read(hFile, npcbuffer, 4))
    {
	close(hFile);
	return 0L;
    }

    if (!isdigit(npcbuffer[0]) || !isdigit(npcbuffer[2]) || !isdigit(npcbuffer[3]) )
    {
	close(hFile);
	return 0L;
    }

    npcbuffer[4] = '\0';

    uMajor = (int)npcbuffer[0] - (int)'0';
    uMinor = atol( npcbuffer+2 );

    close(hFile);
    return ((Bcd(uMajor) << 16) | (Bcd(uMinor) << 8) );

} /* GetVersionfrom_Networkmsg */

unsigned long DetectPC_LAN_Program () 
{
  	union    REGS inregs, outregs;
	char     szRedirifs[MAX_PATH_LEN];
	
	/* installation check of the IBM PCLP redirifs.exe */
	inregs.x.ax = 0xBF00;
	int86( 0x2F, &inregs, &outregs );

	if (0xFF == outregs.h.al)  /* AL == FF if installed */
		return (0L);
	else
	{
		if ( IsIBMLan() )
			_searchenv( "redirifs.exe", "PATH", szRedirifs );
			if  ( szRedirifs[0] )
			{
			    char *szNetworkMsg, *pTemp;
			    pTemp = strstr(szRedirifs, "redirifs");
			    *pTemp = '\0';
			    szNetworkMsg = strcat(szRedirifs, "\\network.msg");
			    return (GetVersionfrom_Networkmsg(szNetworkMsg));
			}
		}
	}

	return (-1L);

} /* end DetectPC_LAN_Program */
