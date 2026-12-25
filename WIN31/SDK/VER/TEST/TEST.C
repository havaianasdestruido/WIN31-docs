/***************************************************************************
 *  TEST.C
 *
 *		Tests the .LIB version of the Version Stamping API
 *
 ***************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIB /* Don't forget this for DOS .LIB versions!!! */

#include "..\ver.h"

/*  main
 *		Tests the Version Stamping API.
 */

int main(
	int argc,
	char **argv)
{
	char *pFilename;
	DWORD dwResLen;
	DWORD dwResOffset;
	VS_VERSION *pVersion;
	BOOL bRetValue;
	char *pstr;
	char szBase37[8];
	BASE37 b37;

	/* Get the filename */
	if (argc > 1)
		pFilename = argv[1];
	else
		pFilename = "VERTEST.VER";

	/* Get the resource length */
	dwResLen = GetFileResourceSize(pFilename, VS_FILE_INFO, VS_VERSION_INFO,
		&dwResOffset);

	/* Allocate some memory for this structure */
	pVersion = malloc(LOWORD(dwResLen));

	/* Now read the resource */
	bRetValue = GetFileResource(pFilename, VS_FILE_INFO, VS_VERSION_INFO,
		dwResOffset, dwResLen, (LPSTR)pVersion);

	/* Now display the information */
	printf("Return value = %d\n", bRetValue);
	if (!bRetValue)
		return -1;
	printf("Base37 version = %08lX, Secondary = %08lX\n",
		pVersion->b37Version, pVersion->b37SecondaryVersion);
	printf("File flags = %08lX\n", pVersion->dwFileFlags);
	printf("File type  = %08lX\n", pVersion->dwFileType);
	printf("Product Name = %s\n", pVersion->sz);
	pstr = pVersion->sz + strlen(pVersion->sz) + 1;
	printf("Company Name = %s\n", pstr);
	pstr += strlen(pstr) + 1;
	printf("Original Filename = %s\n", pstr);
	Base37ToString(szBase37, pVersion->b37Version, B37_PADDED);
	printf("String version = %s\n", szBase37);
	Base37ToString(szBase37, pVersion->b37SecondaryVersion, B37_PADDED);
	printf("String secondary version = %s\n", szBase37);

	/* Test the Base37 stuff */
	for (;;)
	{
		/* Get a string */
		printf("Enter 7 chars or less:  [ENTER] to quit:  ");
		gets(szBase37);

		/* Check for exit */
		if (!*szBase37)
			return 0;

		/* Output the Base37 and reconverted string output */
		b37 = Base37FromString(szBase37);
		Base37ToString(szBase37, b37, B37_PADDED);
		printf("Base37 = %08lX  Reconverted = %s\n", b37, szBase37);
	}

	return 0;
}

