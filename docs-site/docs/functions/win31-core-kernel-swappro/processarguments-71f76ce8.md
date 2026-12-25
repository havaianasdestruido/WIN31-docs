---
title: "ProcessArguments (SWAPPRO)"
description: "returns pointer to swap data file name, NULL if none given Signature, definition, callers and call sites for ProcessArguments in the documented Windows 3.1…"
keywords:
  - "ProcessArguments"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel-swappro/processarguments-71f76ce8"
sidebar_label: "ProcessArguments"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"returns pointer to swap data file name, NULL if none given Signature, definition, callers and call sites for ProcessArguments in the documented Windows 3.1\\u2026\",\"headline\":\"ProcessArguments (SWAPPRO)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ProcessArguments, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel-swappro/processarguments-71f76ce8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel-swappro\",\"name\":\"WIN31/CORE/KERNEL/SWAPPRO\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel-swappro/processarguments-71f76ce8\",\"name\":\"ProcessArguments\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ProcessArguments\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ProcessArguments

returns pointer to swap data file name, NULL if none given

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SWAPPRO/SWAP.C#L298) |
| Lines | 298-463 |
| Module | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | heuristic |

## Signature

```c
char *ProcessArguments(argc, argv)
```
## Full definition

```c
char *ProcessArguments(argc, argv)
int argc;
char *argv[];
{
	PMODSEG pms;
	int i,j;
	int nArgSep = 0;
	int n = 0;
	char *filepath = NULL;
	char *curpath;
	char ch;
	char *opt;
   char module_buffer[132];
   char *curmodule;

   #define MAX_MODULES 20
   char *module_table[MAX_MODULES];


	nNumArgs = (int) min(argc,MAX_ARGS);

	if (nNumArgs < 2)	/* No arguments */
		return(filepath);

	for (i = 1; i < argc; i++)
	{
		if ((*argv[i] == '-' || *argv[i] == '/'))
		{
			ch = tolower(argv[i][1]);

			switch (ch) {

				case 'f':
					/* create swap data file spec */
					filepath = &argv[i][2];  /* first char past flag */
					if (!*filepath) 	 /* skip white space */
					{
						i++;	      /* adjust command line variables */
						nNumArgs--;
						filepath = argv[i]; /* get file name from next arg */
					}

					nNumArgs--;
					break;

				case 'i':
               bSymPath = TRUE;

               /* place the current directory at the head of the symbol
                  table path */
               getcwd(curpath_buffer, 132);
               path_table[num_paths++] = curpath_buffer;

					/* create symbol file spec */
					strcpy(path_buffer, &argv[i][2]);

					if (!*path_buffer)
					{
						/* space after flag, so increment index */
						i++;

						/* adjust command line arg count */
						nNumArgs--;

						/* get all symbol file path names from next arg */
						strcpy (path_buffer, argv[i]);
					}

	   		   strcat(path_buffer, ";");

	      		curpath = strtok(path_buffer, ";");

	       		do {
	         		 path_table[num_paths++] = curpath;
	      	 		 } while (curpath = strtok(NULL, ";"));

	       		break;


            case 'm':

               /* create module and/or module:_segment file spec */

               bModule = TRUE;

               strcpy(module_buffer, &argv[i][2]);

               if (!*module_buffer)
               {
                  i++;
                  nNumArgs--;
                  strcpy(module_buffer, argv[i]);

               }

	   		   strcat(module_buffer, ";");

               /* fill module table with mod names */
	      		curmodule = strtok(module_buffer, ";");

	       		do {
	         		 module_table[num_mods++] = curmodule;
	      	 		 } while (curmodule = strtok(NULL, ";"));


               /* for each module, assign segno if applicable */
               for (j = 0; j < num_mods; j++)
               {
            		if (!(pms = (PMODSEG) malloc(sizeof(MODSEG))))
                  {
                     printf ("MEMORY ALLOCATION FAILED!!!!");
                     exit (1);
                  }

                  /* determine whether a segment has been specified
                     (i.e., GDI:_FONTRES), look for a ':' */

              		nArgSep = strcspn(module_table[j], ":");
                  strncpy(pms->szModule, module_table[j], nArgSep);

   		         pms->szModule[nArgSep] = '\0';

		            /* Get segment number */

   	   		   /* First case: no segment specified; e.g. format of
   			         arg would be "user" */
            		if (nArgSep == strlen(module_table[j]) ||
                           module_table[j][nArgSep+1] == '\0')
            			pms->segno = -1;

      	   		/* Second case: decimal segment number supplied; e.g.
   			         "user:10" */
         		   else if (isdigit(module_table[j][nArgSep+1]))
         			   pms->segno = atoi(module_table[j]+nArgSep+1);

         			/* Third case: the segment name is "resource" */
            		else if (strcmpi(module_table[j]+nArgSep+1, "RESOURCE") == 0)
            			pms->segno = 0xFF;

            		/* Fourth case: a segment name is supplied; get
                     it's number */
         	   	else
                  {
         		   	pms->segno = GetSegNum(pms->szModule,
                                          module_table[j]+nArgSep+1);

                  }

            		ModSegTab[n++] = (char *) pms;

               }
               break;

            default:

               /* Display cmd line args and quit */
            	fprintf(stderr, usage);
               exit(1);
			}

		}

	}

	return(filepath);
}
```
## Description

- Source comment: returns pointer to swap data file name, NULL if none given
- **Inferred from the code:** the definition spans lines 298-463 (166 lines) and contains 19 branch keywords and 6 loop constructs.
- Calls, with the line numbers where the call appears: strcpy (line 352), strcpy (line 363), strcpy (line 383), strcpy (line 389), strlen (line 424), strcmpi (line 434), GetSegNum (line 441).
- Writes global state: bModule, bSymPath, nNumArgs.
- Reads global state: curpath_buffer, num_mods, num_paths, path_buffer.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `argc` | `int` | **Inferred:** used 3 times in the body. |
| `argv` | `char *` | **Inferred:** used 10 times in the body; written through (output parameter); forwarded to strcpy(). |

### Returns

Return statements observed (**Inferred**): `(filepath)`.

### Side effects

- Modifies global variables: bModule, bSymPath, nNumArgs.
- Performs 21 assignment expressions, some of which may write through pointers or into structures.
- Requests memory through malloc.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

Allocates memory with malloc. **Inferred:** the caller owns the returned handle, because the definition never frees it.

### Thread and interrupt safety

**Inferred:** not re-entrant, because it writes shared globals and no critical-section or semaphore call appears in the body.

### Complexity

**Inferred:** 19 branch keywords and 6 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 181 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 181
   printf("Copyright (C) Microsoft Corp 1990.  All rights reserved.\n\n");

	filepath = ProcessArguments(argc, argv);
	if (filepath == NULL)
		filepath = "swappro.dat";
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 352 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 363 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 383 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 389 | call | confirmed |
| [strlen](/functions/win31-core-kernel/strlen-a4115b89) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 424 | call | confirmed |
| [strcmpi](/functions/win31-core-kernel/strcmpi-db9baa93) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 434 | call | confirmed |
| [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 441 | call | confirmed |

## Related functions

- [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [FModuleMatch](/functions/win31-core-kernel-swappro/fmodulematch-755fdca3) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C
- [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) — WIN31/CORE/KERNEL/SWAPPRO/SWAP.C

Back to the [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) module or the [A to Z function index](/index/functions).
