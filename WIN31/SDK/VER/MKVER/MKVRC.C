#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#define LIB
#include "ver.h"

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#endif

#define T_UNKNOWN 0
#define T_VERSION 1
#define T_DWORD 2
#define T_BEGIN 3
#define T_REQUIRED (1<<14)

typedef struct tagBLOCK
  {
    int nTotLen;
    int nKeyLen;
    int nValLen;
    char *pszKey;
    char *pszVal;
    struct tagBLOCK *pbFirstChild;
    struct tagBLOCK *pbNextSibling;
  } BLOCK ;

char szSig[] = "VS_VERSION_INFO";
BLOCK blTop =
  {
    ((4+sizeof(szSig)+3) & ~03) + sizeof(VS_FIXEDFILEINFO),
    sizeof(szSig),
    sizeof(VS_FIXEDFILEINFO),
    szSig,
    NULL,
    NULL,
    NULL
  } ;

char szVersionInfo[] = "VERSIONINFO";

char szHead[] = "1 16\nBEGIN\n";
char szTail[] = "END\n";

char buffer[4096];
int nLine = 0;
char *pszAppName;


char * GetNextLine(void)
{
  ++nLine;
  return(fgets(buffer, sizeof(buffer), stdin));
}


/* Make a copy of the string in a malloc'ed piece of memory and
 * return it
 */
char *MakeCopy(char *pszVal)
{
  char *pszCopy;

  if (!(pszCopy=malloc(strlen(pszVal)+1)))
    {
      fprintf(stderr, "%s [line %d]: Out of memory.\n", pszAppName, nLine);
      return(NULL);
    }
  strcpy(pszCopy, pszVal);
  return(pszCopy);
}


unsigned long GetQuotedString(char *pszLine)
{
  int nLen;
  char *pszStart;

  for (pszStart=pszLine, nLen=0; ; pszLine=AnsiNext(pszLine), ++nLen)
    {
      switch (*pszLine)
	{
	  case '"':
	    return((unsigned long)nLen |
		  ((unsigned long)(pszLine-pszStart)<<16L));

	  case '\0':
	    return(0xffffffffL);

	  case '\\':
	    switch (*++pszLine)
	      {
		case 'x':
#ifdef RCFIXED
		  for (i=0; i<2 && isxdigit(*(pszLine+1)); ++i)
		      ++pszLine;
#else
		  fprintf(stderr, "%s [line %d]: Don't use hex chars; they are broken.\n");
#endif
		  break;

		default:
#ifdef RCFIXED
                  if (isdigit(*pszLine) && *pszLine<'8')
		    {
		      for (i=0; isdigit(*++pszLine) && *pszLine<'8' && i<2; ++i)
#else
                  if (isdigit(*pszLine))
		    {
		      while (isdigit(*++pszLine))
#endif
			  /* go just past the last digit */ ;
		      --pszLine;
		    }
		  break;

		  break;
	      }
	}
    }
}


int GetKeyAndVal(char *pszLine, BLOCK *pBlock)
{
  unsigned long dwLen;
  char *pszStart;

  if ((dwLen=GetQuotedString(++pszLine))==0xffffffffL || !(int)dwLen)
    {
      fprintf(stderr, "%s [line %d]: A key word is required.\n",
	    pszAppName, nLine);
      return(0);
    }
  pszLine[dwLen>>16] = '\0';
  if (!(pBlock->pszKey=MakeCopy(pszLine)))
    {
OutOfMem:
      fprintf(stderr, "%s [line %d]: Out of memory.\n", pszAppName, nLine);
      return(0);
    }
  pBlock->nKeyLen = (int)dwLen+1;
  pBlock->nTotLen = (4+pBlock->nKeyLen+3) & ~03;

  pszLine += (int)(dwLen >> 16) + 1;
  pszStart = strtok(pszLine, "\n");
  pBlock->nValLen = 0;
  while (pszLine = strchr(pszLine, ','))
    {
      ++pszLine;

      while (isspace(*pszLine))
	  ++pszLine;

      if (*pszLine == '"')
	{
	  if((dwLen=GetQuotedString(++pszLine)) == 0xffffffffL)
	    {
	      fprintf(stderr, "%s [line %d]: Invalid string.\n",
		    pszAppName, nLine);
	      return(0);
	    }
	  pBlock->nValLen += (int)dwLen;
	  pszLine += (int)(dwLen >> 16) + 1;
	}
      else
	{
	  pBlock->nValLen += 2;
	}
    }

  if (pBlock->nValLen)
    {
      if (!(pBlock->pszVal=MakeCopy(strchr(pszStart, ',')+1)))
	  goto OutOfMem;
    }
  else
      pBlock->pszVal = NULL;
  pBlock->nTotLen += pBlock->nValLen;

  return(1);
}


int BlockFileInfo(BLOCK *pbFirstSibling)
{
  static struct tagKeys
    {
      char *pszKey;
      int (*pfnRead)(BLOCK *);
    } pKeys[] =
    {
      "BEGIN",         BlockFileInfo,
      "END",           NULL,
      NULL,            NULL
    } ;

  BLOCK blTemp;
  BLOCK *pBlock = NULL, *pbNext;
  int i, nTotLen = 0, nTemp;
  char *pszKey;

  pbFirstSibling->pbNextSibling = NULL;

  while (GetNextLine())
    {
      if (pszKey=strchr(buffer, '"'))
	{
	  if (!(pBlock=malloc(sizeof(BLOCK))))
	    {
	      fprintf(stderr, "%s [line %d]: Out of memory.\n",
		    pszAppName, nLine);
	      return(-1);
	    }

	  if (!GetKeyAndVal(strchr(pszKey, '"'), pBlock))
	      return(-1);

	  /* Insert the new block in sorted order (this should probably become
	   * a binary search if there get to be a lot of blocks)
	   */
	  for (pbNext=pbFirstSibling; pbNext->pbNextSibling;
		pbNext=pbNext->pbNextSibling)
	      if (strcmp(pBlock->pszKey, pbNext->pbNextSibling->pszKey) < 0)
		  break;
	  pBlock->pbNextSibling = pbNext->pbNextSibling;
	  pbNext->pbNextSibling = pBlock;
	  pBlock->pbFirstChild = NULL;
	  nTotLen += (pBlock->nTotLen+3) & ~03;
	}
      else
	{
	  /* Get the first word and see if it matches any of our keywords
	   */
	  if (!(pszKey=strtok(buffer, " \t\n")) || !*pszKey)
	      continue;

	  for (i=0; pKeys[i].pszKey; ++i)
	    {
	      if (!strcmp(pszKey, pKeys[i].pszKey))
		{
		  if (pKeys[i].pfnRead)
		    {
		      if (!pBlock)
			{
			  fprintf(stderr, "%s [line %d]: A BEGIN requires a preceding BLOCK statement.\n", pszAppName, nLine);
			  return(-1);
			}

		      if ((nTemp=pKeys[i].pfnRead(&blTemp)) < 0)
			  return(-1);
		      nTotLen += nTemp;
		      pBlock->nTotLen += nTemp;
		      pBlock->pbFirstChild = blTemp.pbNextSibling;
		    }
		  else
		      return(nTotLen);

		  break;
		}
	    }
	}
    }
}


char *GetWords(char *pszVal, char *pszWord[], int nNum)
{
  char *pszNewVal;
  int i;

  if (!(pszNewVal=malloc(strlen(pszVal)+2*nNum)))
    {
      fprintf(stderr, "%s [line %d]: Out of memory.\n",
	    pszAppName, nLine);
      return(0);
    }

  pszWord[0] = strtok(pszVal, ",");
  for (i=1; i<nNum; ++i)
      if (!(pszWord[i]=strtok(NULL, ",")))
	  pszWord[i] = "0";

  return(pszNewVal);
}


void PrintBlocks(BLOCK *pBlock)
{
  if (!pBlock)
      return;

  do
    {
      printf("0x%04x, 0x%04x,\"%s\\0", pBlock->nTotLen, pBlock->nValLen,
	    pBlock->pszKey);
      for ( ; pBlock->nKeyLen&03; ++pBlock->nKeyLen)
	  printf("\\0");
      if (pBlock->nValLen)
	  printf("\",%s,", pBlock->pszVal);
      else
	  printf("\",");
      if (pBlock->nValLen&03)
	{
	  printf("\"");
	  for ( ; pBlock->nValLen&03; ++pBlock->nValLen)
	      printf("\\0");
	  printf("\",");
	}
      printf("\n");

      PrintBlocks(pBlock->pbFirstChild);
    } while (pBlock=pBlock->pbNextSibling) ;
}


main(int argc, char *argv[])
{
  static struct tagTempVersionInfo
    {
      char *pszKey;
      int nType;
      char *pszVal;
    } pKeys[] =
    {
      "",                  T_UNKNOWN,              "0x04bd,0xfeef,",
      "",                  T_DWORD,                "42,0,",
      "FILEVERSION",       T_REQUIRED | T_VERSION, NULL,
      "PRODUCTVERSION",    T_REQUIRED | T_VERSION, NULL,
      "FILEFLAGSMASK",     T_DWORD,                "0x003f,0,",
      "FILEFLAGS",         T_REQUIRED | T_DWORD,   NULL,
      "FILEOS",            T_DWORD,                "1,0,",
      "FILETYPE",          T_REQUIRED | T_DWORD,   NULL,
      "FILESUBTYPE",       T_REQUIRED | T_DWORD,   NULL,
      "FILEDATEMS",        T_DWORD,                "0,0,",
      "FILEDATELS",        T_DWORD,                "0,0,",
      "BEGIN",             T_BEGIN,                NULL,
      NULL,                0,                      NULL
    } ;

  char szTemp[100];
  char *pszTemp, *pszVal, *pszKey;
  char *pszWord[4];
  int i, nLen, nPszLen;

  pszAppName = argv[0];

  fprintf(stderr, "%s\nThis tool will attempt to calculate the lengths of strings and other data,\n", pszAppName);
  fprintf(stderr, "but it has no preprocessor for #define's.  It assumes anything with a '\"' is a\nstring, and everything else is a word.  If this is not true, then preprocess\nthe source file (with \"cl /EP\") before using this tool.\n");

  while (1)
    {
      /* Search for VERSIONINFO; pass through any non-matching lines
       */
      if (!GetNextLine())
	  return(1);

      /* Check for VERSIONINFO being the first word on the line
       */
      strncpy(szTemp, buffer, sizeof(szTemp));
      if ((pszTemp=strtok(szTemp, " \t\n")) && !strcmp(pszTemp, szVersionInfo))
	  break;

      fputs(buffer, stdout);
    }

  while (GetNextLine())
    {
      if (!(pszKey=strtok(buffer, " \t\n")) || !(*pszKey))
	  continue;

      for (i=0; ; ++i)
	{
	  if (!pKeys[i].pszKey)
	    {
	      fprintf(stderr, "%s [line %d]: Unrecognized keyword: %s.\n",
		    pszAppName, nLine, pszKey);
	      return(0);
	    }

	  if (strcmp(pszKey, pKeys[i].pszKey))
	      continue;

	  pszVal = strtok(NULL, "\n");

	  switch (pKeys[i].nType & ~T_REQUIRED)
	    {
	      case T_VERSION:
		  if (!(pKeys[i].pszVal=GetWords(pszVal, pszWord, 4)))
		      return(0);
		  sprintf(pKeys[i].pszVal, "%s,%s,%s,%s,",
			pszWord[1], pszWord[0], pszWord[3], pszWord[2]);
		  break;

	      case T_DWORD:
		  strcat(pszVal, ",");
		  if (!(pKeys[i].pszVal=MakeCopy(pszVal)))
		      return(0);
		  break;

	      case T_BEGIN:
		  goto VerifyFields;
	    }

	  break;
	}
    }

  fprintf(stderr, "%s [line %d]: Unexpected end of file.\n", pszAppName, nLine);
  return(0);

VerifyFields:
  for (i=0, nPszLen=1; pKeys[i].pszKey; ++i)
    {
      if (!(pKeys[i].pszVal))
	{
	  if (pKeys[i].nType&T_REQUIRED)
	    {
	      fprintf(stderr, "%s [line %d]: %s is a required keyword.\n",
		    pszAppName, nLine, pKeys[i].pszKey);
	      return(0);
	    }
	}
      else
	nPszLen += strlen(pKeys[i].pszVal);
    }

  if ((nLen=BlockFileInfo(&blTop)) < 0)
      return(0);
  blTop.nTotLen += nLen;
  blTop.pbFirstChild = blTop.pbNextSibling;
  blTop.pbNextSibling = NULL;

  if (!(blTop.pszVal=malloc(nPszLen)))
    {
      fprintf(stderr, "%s [line %d]: Out of memory.\n");
      return(0);
    }
  for (i=0, *blTop.pszVal='\0'; pKeys[i].nType!=T_BEGIN; ++i)
    {
      strcat(blTop.pszVal, pKeys[i].pszVal);
    }
  blTop.pszVal[strlen(blTop.pszVal)-1] = '\0';

  printf("%s", szHead);
  PrintBlocks(&blTop);
  printf("%s", szTail);

  while (GetNextLine())
      fputs(buffer, stdout);
  return(1);
}

