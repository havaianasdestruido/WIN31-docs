/*** spooler.c - email spooling program
*
*   Copyright <C> 1990, Microsoft Corporation
*
* Used to download an email file, and seperate out the individual messages
* into seperate files collected by subject, or by tag line.
*
* Usage:
*
*     spooler aliasname logdir
*
*   - renames hilda%\u\leon\aliasname.log -> hilda%\u\leon\aliasname.tmp
*   - downloads hilda%\u\leon\aliasname.tmp -> .\aliasname.tmp
*   - For each mail message in .\aliasname.tmp:
*
*	- scans for line beginning with "log:" and grabs that as logname
*	- scans logdir\aliasname.dir for subject line
*	- if "log:" found, and subject not found, adds subject and logname
*	  to logdir\aliasname.dir.
*	- if  "log:"  found  and  no subject found with same log name, makes
*	  notation in logfile associated with subject, and makes notation in
*	  new log file, indicating that a divergance has ocurred.
*	- if  no  "log:",  subject  found,  then use the most recent logfile
*	  associated with that subject.
*	- if no "log:", and no subject, create logname from subject.
*	- append mail message to logdir\logfile.
*
*   - Delete .\aliasname.tmp
*
* lognames  synthesized  when  needed  by  removing spaces and vowels from
* the subject line and taking the first 8 characters of that, followed by
* ".log".
*
* Revision History:
*
*	26-Mar-1990 ln	Created
*	04-May-1990 ln	Work around mailer file creation problem
*
*************************************************************************/
#include <os2.h>
#include <assert.h>
#include <ctype.h>
#include <fcntl.h>
#include <io.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <sys\types.h>
#include <sys\stat.h>

//***
//
// Constants
//
//***
#define 	BUFSIZE 	4096
#define 	MAX_BUF 	100
#define 	MAX_PATH	260

//***
//
// types
//
//***

// qr
// database query results
//
typedef enum {
  LOGDIR_NOTFOUND,
  LOGDIR_FOUND,
  LOGDIR_MISMATCH,
  } qr;

typedef UCHAR	NEAR *NPUCHAR;

//***
//
// Prototypes
//
//***
BOOL	pascal	  append	    ( NPUCHAR, NPUCHAR );
void	pascal	  AppendDb	    (NPUCHAR, NPUCHAR, NPUCHAR, NPUCHAR );
FILE *	pascal	  download	    ( NPSZ );
void	pascal	  help		    ( void );
void	pascal	  mkLogName	    ( NPUCHAR, NPUCHAR );
BOOL	pascal	  ParseOneMessage   ( FILE * );
BOOL	pascal	  procargs	    ( int, char ** );
qr	pascal	  QueryDb	    ( NPUCHAR, NPUCHAR, NPUCHAR );

//***
//
// Global Data
//
//***
//
// Version
// spooler version text. use double macro level to force rup to be turned
// into string representation
//
#define spooler_VER(x,y,z)  spooler_VER2(x,y,z)
#define spooler_VER2(x,y,z)  "Email Spooler Utility\nVersion " #x ".0" #y "." #z " - " __DATE__ " " __TIME__
char *Version	= spooler_VER(0,0,1);

// exitcode
// error code to be returned when we exit
//
USHORT	exitcode	= 0;

// fEnd
// Signals end of input file
//
BOOL	fEnd		= FALSE;

// oMsgStart, oMsgNext
// byte offset in log file of message start, and the start of the next
// message
//
LONG	oMsgStart	= 0;
LONG	oMsgNext	= 0;

// pFileDb
// FILE pointer for the database file.
//
FILE	*pFileDb	= 0;

// szAlias
// Pointer to alias filename
//
NPSZ	szAlias 	= NULL;

// szLogFile
// Name of file into which the current message should be placed
//
UCHAR	szLogFile[MAX_PATH]   = "";

// szLogDir
// Pointer to the log directory
//
NPSZ	szLogDir	= NULL;

// szSender, szSendDate
// Emailname of the sender of a parsed message, and the date sent.
//
UCHAR	szSender[MAX_BUF]  = "";
UCHAR	szSendDate[MAX_BUF]  = "";

// szSubject
// Subject line of message being processed. (After "Subject:" and "Re:"
// removal.
//
UCHAR	szSubject[MAX_BUF]  = "";

// szTag
// tag line, if present, in message
//
UCHAR	szTag[MAX_BUF]	= "";

/*** main - origram entry point
*
*  Top level control of what's going on.
*
* Input:
*  Standard argc, argv
*
* Output:
*  Returns exitcode 0 on success, else 1 on any problem.
*
*************************************************************************/
main (
int	argc,
char	**argv
) {
UCHAR	buf[MAX_BUF];
FILE	*pFileLog;			// pointer to individual log file
FILE	*pFileSpool;			// pointer to spool file
qr	qr;				// results of db query

puts (Version);

// process arguments
//
if (procargs (argc, argv)) {

  // Indicate we're alive, and what we're working on
  //
  printf ("\n  spooling alias: %s; into directory: %s\n", szAlias, szLogDir);

  // download the current log file
  //
  if (pFileSpool = download (szAlias)) {

    // open (or create) the database file
    //
    strcpy (szLogFile, szLogDir);
    strcat (szLogFile, "\\");
    strcat (szLogFile, szAlias);
    strcat (szLogFile, ".dbf");
    if (pFileDb = fopen (szLogFile, "a+t")) {

      // Process messages
      //
      do {

	// parse each message in turn, and query the database using the
	// information found therein.
	//
	if (ParseOneMessage (pFileSpool)) {
	  printf ("  processing message from %s;", szSender);
	  qr = QueryDb (szSubject, szTag, szLogFile);

	  // open/create the individual log file and position for appending to it.
	  //
	  pFileLog = fopen (szLogFile, "a+t");
          if (!pFileLog)
            {
            fprintf (stderr, "spooler: unable to open log file: %s\n", szLogFile);
            exit (1);
            }
	  fseek (pFileLog, 0L, SEEK_END);

	  // Deal with the database based on the query results
	  //
	  switch (qr) {
	  case LOGDIR_MISMATCH:

	    // We've identified a diverging discussion (new tag line with
	    // pre-existing subject line) We'll warn, and add the info to the
	    // database
	    //
	    printf (" diverging;");

	  case LOGDIR_NOTFOUND:

	    // Nothing was found in the database at all. Add the line
	    //
	    printf (" creating log: %s\n", szLogFile);
	    AppendDb (szLogFile, szSender, szSendDate, szSubject);
	    fprintf (pFileLog, "** Log file for subject: %s\n", szSubject);
	    fprintf (pFileLog, "** Initial email sent by %s on %s\n", szSender, szSendDate);
	    fprintf (pFileLog, "**\n");
	    break;

	  case LOGDIR_FOUND:

	    // It was found in the database, so we need do nothing to the database.
	    //
	    printf (" appending to log: %s\n", szLogFile);
	    break;

	  default:
	    assert (FALSE);
	    }

	  // seek back to the position in the spool file where the message began,
	  // and copy it line by line to the spool file, stopping when we reach the
	  // begining of the next message.
	  //
	  fseek (pFileSpool, oMsgStart, SEEK_SET);
	  while (ftell (pFileSpool) < oMsgNext) {
	    fgets (buf, sizeof buf, pFileSpool);
	    fputs (buf, pFileLog);
	    }
	  fclose (pFileLog);
	  assert (fEnd || (oMsgNext == ftell(pFileSpool)));
	  }
	}
      while (!fEnd);
      fclose (pFileDb);
      }
    else
      fputs ("spooler: unable to open database\n", stderr);
    }
  }
else
  help ();

exit (exitcode);
/* end main */}

/*** procargs - process command line argument
*
* Input:
*  argc and argv from main.
*
* Output:
*  Returns TRUE if all is well, else FALSE
*
*************************************************************************/
BOOL pascal procargs (
int   argc,
char  **argv
) {
CHAR  cSwi;				// switch character
BOOL  fExitLoop;			// TRUE => exit switch string loop

while (--argc > 0) {
  argv++;
  fExitLoop = 0;

  if (**argv == '-') {

    // parse paramneter switches
    //
    cSwi = *(++(*argv));
    do {
      switch (cSwi) {

      case 'h':

	// help. We fake this by returning false, since that's what the
	// main program does.
	//
	return FALSE;

      default:
	fprintf(stderr,"Unknown switch [%c] ignored\n",cSwi);
	break;
	}

      if (fExitLoop || !cSwi)
	break;

      cSwi = *(++(*argv));	/* point at next character	*/
      }
    while (cSwi);
    }

  if (!szAlias)
      szAlias = *argv;
  else if (!szLogDir)
      szLogDir = *argv;
  else return FALSE;
  }

// Both the alias and logdir file are required
//
if (!szAlias || !szLogDir)
    return FALSE;

/* end procargs */}

/*** download - download spool file.
*
* Purpose:
*
* Input:
*  szAlias	= pointer to the alias name we're working with
*
* Output:
*  Returns pointer to openned filehandle for log file, or NULL if error.
*
* Exceptions:
*
* Notes:
*
*************************************************************************/
FILE * pascal download (
NPSZ	szAlias
) {
UCHAR	buf[MAX_BUF];
FILE	*pFileTmp;
UCHAR	szFnLog[MAX_PATH];
UCHAR	szFnTmp[MAX_PATH];

strcpy (szFnTmp, szLogDir);
strcat (szFnTmp, "\\");
strcat (szFnTmp, szAlias);

strcpy (szFnLog, szFnTmp);

strcat (szFnTmp, ".tmp");
strcat (szFnLog, ".log");

if (pFileTmp = fopen (".\\spooler.tmp", "wt")) {
  fprintf (pFileTmp, "ascii\n");
  fprintf (pFileTmp, "get !touch %s.log\n", szAlias);
  fprintf (pFileTmp, "get !mv %s.log %s.tmp\n", szAlias, szAlias);

  // Create the file again for tomorrow, and set permissions. This gets
  // around a problem where if the owner of the directory is the
  // first to send email to the file, the mailer will create it with
  // insufficient permissions for anyone else to write to it.
  //
  fprintf (pFileTmp, "get !touch %s.log\n", szAlias);
  fprintf (pFileTmp, "get !chmod 666 %s.log\n", szAlias);

  fprintf (pFileTmp, "get %s.tmp %s\n", szAlias, szFnTmp);
  fprintf (pFileTmp, "bye\n");
  fclose (pFileTmp);

  printf ("  downloading incremental log file: %s\n", szFnTmp);
  if (!system ("ftp hilda <.\\spooler.tmp >ftp.log 2>&1")) {
    printf ("  appending to running log file: %s\n", szFnLog);
    if (append (szFnLog, szFnTmp))
      return fopen (szFnTmp, "rt");
    else
      fputs ("spooler: unable to copy log file\n", stderr);
    }
  else
    fputs ("spooler: unable to download spool file\n", stderr);
  }
else
  fputs ("spooler: unable to open temp file\n", stderr);

return NULL;
/* end download */}

/*** ParseOneMessage - Parse off one message from the spool file.
*
* Reads the spool file as input, saving the starting position, and reads
* up to the next message. As it reads, it parses off the subject line, as
* well as any tag line, and the originator and time of email.
*
* Input:
*   pFileSpool	= pointer to file to read from
*
* Output:
*  Returns FALSE if nothing read.
*  Updates oMsgStart and oMsgNext
*
* Exceptions:
*
* Notes:
*
*************************************************************************/
BOOL pascal ParseOneMessage (
FILE	*pFileSpool
) {
CHAR	buf[MAX_PATH];
BOOL	fHaveSubject;
BOOL	fHaveTag;
NPUCHAR  pT;

oMsgStart = ftell (pFileSpool);
szSubject[0] = szTag[0] = '\0';

buf[0] = 0;
fHaveSubject = FALSE;
fHaveTag = FALSE;

do {

  // Email files are broken down into messages by the keyword "From", case
  // sensitive, followed by a space. All lines from the one that begins with
  // "From " to the next such line comprise one message.
  //
  if (!strncmp (buf, "From ", 5)) {

    // If this is the first from line we've encountered in this message,
    // then we also parse that line to get the senders name and the date
    // and time of sending. The date/time is further muncged to replace
    // spaces with '-' for easier parsing elsewhere in the program.
    //
    if (oMsgNext != oMsgStart)
      return TRUE;
    pT = strchr (buf+5, ' ');
    assert (pT);
    *pT++ = '\0';
    strcpy (szSender, buf+5);
    strcpy (szSendDate, pT);
    pT = szSendDate;
    while (*pT) {
      if (*pT == ' ')
	*pT = '-';
      if (*pT == '\n')
	*pT = '\0';
      else
	pT++;
      }
    }
  oMsgNext = ftell (pFileSpool);

  // See if the subject line.
  //
  if (!fHaveSubject && !strnicmp (buf, "subject:", 8)) {
    strncpy (szSubject, buf+8, sizeof(szSubject)-1);
    while (1) {
      if (isspace (szSubject[0]))
	strcpy (szSubject, szSubject+1);
      else if (!strnicmp (szSubject, "re:", 3))
	strcpy (szSubject, szSubject+3);
      else
	break;
      }
    if (pT = strchr(szSubject, '\n'))
      *pT = '\0';
    }

  // See if the tag line.
  //
  if (!fHaveTag && !strnicmp (buf, "log:", 4)) {
    strncpy (szTag, buf+4, sizeof(szTag)-1);
    while (isspace (szTag[0]))
      strcpy (szTag, szTag+1);
    if (pT = strchr(szTag, '\n'))
      *pT = '\0';
    }
  }
while (fgets (buf, sizeof buf, pFileSpool));
fEnd = TRUE;
return (oMsgNext != oMsgStart);
/* end ParseOneMessage */}

/*** QueryDb - look up log for message based on tag and/or subject
*
*  Scans the database file for the passed tag and/or subject, and either
*  returns the appropriate filename that the Db indicates this message
*  should be written to, or creates such a name.
*
* Input:
*  szSubject	- pointer to message's subject line
*  szTag	- pointer to message's tag line
*  szLogFile	- pointer to buffer into which we place the destination file
*		  name.
*
* Output:
*  Returns nothing.
*  Updates szLogFile
*
*************************************************************************/
qr pascal QueryDb (
NPUCHAR  szSubject,
NPUCHAR  szTag,
NPUCHAR  szLogFile
) {
BOOL	fSubjectFound;
UCHAR	szDbLogName[MAX_BUF];
UCHAR	szDbCreator[MAX_BUF];
UCHAR	szDbDate[MAX_BUF];
UCHAR	szDbSubject[MAX_BUF];

szDbLogName[0] = szDbCreator[0] = szDbDate[0] = szDbSubject[0] = '\0';
fSubjectFound = FALSE;
fseek (pFileDb, 0L, SEEK_SET);

// zip through the database looking for lines that have the current
// subject or tag.
//
while (fscanf (pFileDb, "%s %s %s %[^\n]", szDbLogName, szDbCreator, szDbDate, szDbSubject) == 4) {

  if (	!stricmp (szDbLogName, szTag)
      || (!szTag[0] && !stricmp (szSubject, szDbSubject))) {

    // tags match, or there was no tag in the message, and the subject
    // matches.
    //
    strcpy (szLogFile, szDbLogName);
    return LOGDIR_FOUND;
    }

  if (!stricmp (szSubject, szDbSubject))

    // The subject matches, and since we fell through above, there WAS a
    // non-matching tag in the message.
    //
    fSubjectFound = TRUE;

  }

strcpy (szLogFile, szLogDir);
strcat (szLogFile, "\\");

// If we got here, it's because we in in some sort of new entry, or
// divergance. If there was a tag in the message we use that, otherwise we
// need to synthesize a filename to log the message into.
//
if (!*szTag)
    mkLogName (strchr (szLogFile, '\0'), szSubject);
else
    strcat (szLogFile, szTag);
return fSubjectFound ? LOGDIR_MISMATCH : LOGDIR_NOTFOUND;

/* end QueryDb */}

/*** AppendDb - Append record to database
*
*  Append a record of info to the message database
*
* Input:
*  szLogFile	- name for logging file used
*  szSender	- name of orginating emailer
*  szSendDate	- date of first message
*  szSubject	- subject of discussion
*
* Output:
*  Returns nothing
*
* Exceptions:
*
* Notes:
*
*************************************************************************/
void pascal AppendDb (
NPUCHAR szLogFile,
NPUCHAR szSender,
NPUCHAR szSendDate,
NPUCHAR szSubject
) {
fseek (pFileDb, 0L, SEEK_END);
fprintf (pFileDb, "%s %s %s %s\n",szLogFile, szSender, szSendDate, *szSubject ? szSubject : "none");
/* end AppendDb */}

/*** append - append one file onto another
*
*  Simple, stupid routine to simply concatenate one file onto the end of
*  another
*
* Input:
*  szFnDst	- file to be appended to
*  szFnSrc	- file to be appended
*
* Output:
*  Returns TRUE on success
*
*************************************************************************/
BOOL pascal append (
NPUCHAR szFnDst,
NPUCHAR szFnSrc
) {
USHORT	cbBuf;
int	fhDst;
int	fhSrc;
BOOL	fRv;
NPUCHAR pBuf;

fRv = FALSE;
if (pBuf = malloc (BUFSIZE)) {
  if ((fhDst = open (szFnDst, O_CREAT | O_APPEND | O_BINARY | O_RDWR, S_IREAD | S_IWRITE)) != -1) {
    if ((fhSrc = open (szFnSrc, O_BINARY | O_RDONLY)) != -1) {
      while (cbBuf = read (fhSrc, pBuf, BUFSIZE)) {
	if (cbBuf == -1) {
	  fputs ("spooler: read i/o error while appending\n", stderr);
	  break;
	  }
	if (write(fhDst, pBuf, cbBuf) == -1) {
	  fputs ("spooler: write i/o error while appending\n", stderr);
	  break;
	  }
	}
      if (cbBuf == 0)
	fRv = TRUE;
      close (fhDst);
      close (fhSrc);
      }
    else
      fputs ("spooler: unable to open source file for appending\n", stderr);
    }
  else
    fputs ("spooler: unable to open destination file for appending\n", stderr);
  free (pBuf);
  }
else
  fputs ("spooler: unable to allocate buffer for appending\n", stderr);

return fRv;
/* end append */}



/*** mkLogName - synthesize log name from string
*
*  Synthesize an 8.3 filename from a string. We do this by copying the
*  first 11 non-vowel alphabetic characters.
*
* Input:
*   szName	- pointer to location to place name
*   szString	- string to synthesize from
*
* Output:
*  Returns nothing
*
*************************************************************************/
void pascal mkLogName (
NPUCHAR  szName,
NPUCHAR  szString
) {
int	i;

i =0;
while (*szString && (i < 8)) {
  if (strchr ("BCDFGHJKLMNPQRSTVWXYZbcdfghjklmnpqrstvwxyz", *szString))
    szName[i++] = *szString;
  szString++;
  }
szName[i] = 0;
strcat (szName, ".log");

if (strlen(szName) > 4)
  return;

// Couldn't synthesize one from the subject, so we'll try a stupid name,
// and make sure it doesn't exist.
//
i = 0;
do
  sprintf (szName, "%s\\spool%03d.log", szLogDir, i++);
while (!access (szName, 0));
sprintf (szName, "spool%03d.log", i-1);

/* end mkLogName */}

/*** help - display usage and help info
*
* Input:
*  None
*
* Output:
*  Returns nothing
*
*************************************************************************/
void pascal help (void) {

puts ("\n\
usage:\n\
\n\
    spooler aliasname logdir\n\
\n\
where:\n\
\n\
    aliasname	= name of the alias being spooled\n\
    logdir	= drive/directory containing spooler files\n\
");

exitcode = 1;
/* end help */}
