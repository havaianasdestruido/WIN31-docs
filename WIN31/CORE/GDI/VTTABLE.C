/*************************Begin*Module*Header***************************\
* Module Name: vttable.c
*
* Brief Description: writes a table of sines to include for GDI vector test.
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* A general description of how the module is used goes here.
*
* Additional information such as restrictions, limitations, or special
* algorithms used if they are externally visible or effect proper use
* of the module.
/*************************End*Module*Header*****************************/

#include "stdio.h"
#include "math.h"
#ifndef DEBUG
#include "igdi.inc"
#endif

#define	VTTABLE
#define PASCAL
#define NEAR
#define FAR
#define BOOL
#define DWORD
#define INTEGER
#include "vecttext.h"


#ifdef	INTERPOLATEDANGLES
#define FACTOR	1
#else
#define FACTOR	10
#endif

/*************************Begin*Proc*Header*****************************\
* main
*
* short description of the procedure.
*
* Linkage:
*
* Arguments:
*
* Returns:
*
* Error Returns:
*
* Side Effects:
*
* Calls:
*
* History:
/*************************End*Proc*Header*******************************/

main(argc, argv)
int	argc;
char	*argv[];
{
	FILE		 * fp;
	short int	Angle;
	double	PI = 3.1415926536;
	short int	Sine;


/* Create the output file. */
	printf("The output file is vttable.inc\n");
	if (!(fp = fopen("vttable.inc", "w"))) 
	{
		printf("Error creating vttable.inc for output.\n");
		exit(1);
	}


	fprintf(fp, ";/*\n");

	fprintf(fp, "; Include file of the table of sines for the vector text trigonometry.\n\n");

	fprintf(fp, "vttable     label   word\n");

	for (Angle = 0; Angle <= 90 * FACTOR; Angle++) 
	{
		Sine = (sin((((double)Angle) * PI) / (180.0 * FACTOR)) * 10000.0 + 0.5);
		fprintf(fp, "    dw    %5d\n", Sine);
	}

	fprintf(fp, "\n    if  0\n");
	fprintf(fp, ";*/\n\n");

	fprintf(fp, "short int   vttable[] = {");

	for (Angle = 0; Angle <= 90 * FACTOR; Angle++)
	{
		if (!(Angle % 10)) 
			fprintf(fp, "\n    ");
		Sine = (sin((((double)Angle) * PI) / (180.0 * FACTOR)) * 10000.0 + 0.5);
		fprintf(fp, "%5d", Sine);
		if (Angle != 90 * FACTOR) 
			fprintf(fp, ", ");
	}

	fprintf(fp, "};\n\n");

	fprintf(fp, ";/*\n");
	fprintf(fp, "    endif\n");
	fprintf(fp, ";*/\n");

/* Close. */
	fclose(fp);
}


