#include <time.h>

struct tm *newtime;
time_t aclock;

main()
{
  char *date;
  time(&aclock);                /* get time in seconds */
  newtime = localtime(&aclock);
  date = asctime(newtime);

  if (date[strlen(date)-1] == '\n')
      date[strlen(date)-1] = '\0';

  printf("#define DATE \"%s\"\n",date);
  exit(0);
}
