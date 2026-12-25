#include "stdio.h"
#include "ctype.h"

#define ichMaxWrap 55

int fWin = 1;

main(cszArg, rgszArg)
int cszArg;
char *rgszArg[];
{
  int cch, cchT;
  char rgch[ichMaxWrap+ichMaxWrap], *pch, chEol = '+';
  
  for ( ; cszArg > 1; cszArg--)
    {
    rgszArg++;
    if (**rgszArg != '-')
      Usage();
    switch (*(*rgszArg+1))
      {
    case 'Q':
      break;
    case 'm':
      switch (*(*rgszArg+2))
        {
      case 'M':
        fWin = 0;
        break;
      case 'W':
        fWin = 1;
        break;
      default:
        Usage();
        }
      break;
    case 'c':
      chEol = *(*rgszArg+2);
      break;

    default:
      Usage();
      }
    }
  for (pch = rgch; ; )
    {
    pch += (cch = CchNextWord(pch));
    if (pch - rgch > ichMaxWrap || !fWin || cch == 0)
      {
      if (pch - rgch > 0)
        {
        *pch = '\0';
        if (fWin)
          {
          if (cch == 0)
            printf("%s\n", rgch);
          else
            {
            *(pch-cch-1) = '\0';
            printf("%s%c\n", rgch, chEol);
            strcpy(rgch, pch-cch);
            pch = rgch+cch;
            *pch++ = ' ';
            }
          }
        else
          {
          printf("%s\n", rgch);
          pch = rgch;
          }
        }
      if (cch == 0)
        break;
      }
    else
      *pch++ = ' ';
    }
  exit(0);
}


Usage()
{
  fprintf(stderr, "Usage: wrap [-mW | -mM] [-Q] [-c?]\n");
  exit(1);
}


int CchNextWord(rgch)
char rgch[];
{
  char *pch, ch;

  pch = rgch;
  do
    {
    if ((ch = getchar()) < 0)
      return(0);
    }
  while (FChWhite(ch));
  do
    {
    *pch++ = ch;
    if ((ch = getchar()) < 0)
      break;
    }
  while (!FChWhite(ch));
  return(pch - rgch);
}

FChWhite(ch)
char ch;
{
  return(ch == ' ' || ch == '\n' || ch == '\t' || ch == '\r');
}
