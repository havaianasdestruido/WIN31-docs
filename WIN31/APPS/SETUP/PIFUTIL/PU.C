#include <fcntl.h>
#include <stdio.h>
#include <process.h>
#include <sys\types.h>
#include <sys\stat.h>
#include <io.h>
#include <string.h>
#include "..\win\winenv.h"
#include "..\win\wsudefs.h"
#include "..\common\sulib.h"
#include "..\win\wsuapps.h"

#define FALSE 0
#define TRUE  1

typedef char *PSTR;
typedef int BOOL;

void ExtractStrFromPIF(char *, int);

#define ADDCB(str)               \
   if (bFirst)                   \
   {                             \
      bFirst = FALSE;            \
      fprintf(stream,str);       \
   }                             \
   else                          \
      fprintf(stream,",%s",str);



void main(argc, argv)
int  argc;
char *argv[];
{
   BOOL           bFirst = TRUE;
   FILE *stream;
   int            iFH;
   PIFNEWSTRUCT   pns;
   PIF286EXT30    sext;
   PIF386EXT      eext;
   PIFEXTHEADER   hdr;
   char          *ptr;
   char          *ptr1;
   BOOL           bStd  = FALSE;
   BOOL           bEnha = FALSE;
   char           szInFile[20];
   char           szOutFile[20];
   char           szTmp[16];


   strcpy(szInFile,argv[1]);
   strcat(szInFile,".PIF");
   if ((iFH = open(szInFile,O_RDONLY)) != -1)
   {
      printf("File: %s Opened Successfully\n", szInFile);

      read(iFH, &pns, sizeof(PIFNEWSTRUCT));

      if (pns.stdpifext.extnxthdrfloff != 0xFFFF)
      {
         /* Point to next header */
         lseek(iFH, pns.stdpifext.extnxthdrfloff, SEEK_SET);

         /* Read the next header */
         read(iFH, &hdr, sizeof(PIFEXTHEADER));

         lseek(iFH, hdr.extfileoffset, SEEK_SET);

         if (hdr.extsig[8] == '3')
         {
            bEnha = TRUE;
            read(iFH, &eext, hdr.extsizebytes);
         }
         else
         {
            bStd = TRUE;
            read(iFH, &sext, hdr.extsizebytes);
         }

         if (hdr.extnxthdrfloff != 0xFFFF)
         {
            lseek(iFH, hdr.extnxthdrfloff, SEEK_SET);
            read(iFH, &hdr, sizeof(PIFEXTHEADER));

            lseek(iFH, hdr.extfileoffset, SEEK_SET);
            if (bEnha)
            {
               bStd = TRUE;
               read(iFH, &sext, hdr.extsizebytes);
            }
            else
            {
               bEnha = TRUE;
               read(iFH, &eext, hdr.extsizebytes);
            }
         }
      }
      close(iFH);

      strcpy(szOutFile, argv[1]);
      strcat(szOutFile, ".APP");
      stream = fopen(szOutFile,"w");

      ptr = pns.startfile;
      ptr1 = ptr;
      while (*ptr)
      {
         if (*ptr == '\\')
            ptr1 = ptr+1;
         ptr++;
      }
      fprintf(stream,"%-12s= ",ptr1);

      ptr = pns.startfile;
      while (*ptr != '.' && *ptr)
         ptr++;
      *ptr = '\0';

      fprintf(stream,"%-8s,",ptr1);

      ExtractStrFromPIF(pns.name, sizeof(pns.name));
      fprintf(stream,"\"%s\",,",pns.name);

      if (pns.MSflags & EXITMASK)
         fprintf(stream,"cwe");
      fprintf(stream,",moricons.dll,0,");

      if (bStd)
	 fprintf(stream,"std_%s",argv[1]);

      if (bEnha)
	 fprintf(stream,",enha_%s",argv[1]);

      fprintf(stream,"\n\n");

      if (bStd)
      {
	 fprintf(stream,"[std_%s]\n",argv[1]);

         fprintf(stream,"params       = \"%s\"\n",pns.params);

         fprintf(stream,"minconvmem   = ");
         if (pns.minmem == 0xFFFF)
            fprintf(stream,"-1\n");
         else
         {
            itoa(pns.minmem, szTmp, 10);
            fprintf(stream,"%s\n",szTmp);
         }

         fprintf(stream,"videomode    = ");
         if (pns.MSflags & GRAPHMASK)
            fprintf(stream,"gra\n");
         else
            fprintf(stream,"txt\n");

         fprintf(stream,"xmsmem       = ");
         itoa(sext.PfMinXmsK, szTmp, 10);
         fprintf(stream,"%s,",szTmp);

         if (sext.PfMaxXmsK == 0xFFFF)
            fprintf(stream,"-1\n");
         else
         {
            itoa(sext.PfMaxXmsK, szTmp, 10);
            fprintf(stream,"%s\n",szTmp);
         }

         fprintf(stream,"checkboxes   = ");
         bFirst = TRUE;
         if (pns.MSflags & COM1MASK)             ADDCB("c1");
         if (pns.MSflags & COM2MASK)             ADDCB("c2");
         if (sext.PfW286Flags & fCOM3_286)       ADDCB("c3");
         if (sext.PfW286Flags & fCOM4_286)       ADDCB("c4");
         if (pns.MSflags & SGMASK)               ADDCB("nse");
         if (pns.behavior & KEYMASK)             ADDCB("kbd");
         if (pns.MSflags & PSMASK)               ADDCB("pps");
         if (sext.PfW286Flags & fALTTABdis286)   ADDCB("ata");
         if (sext.PfW286Flags & fALTESCdis286)   ADDCB("aes");
         if (sext.PfW286Flags & fCTRLESCdis286)  ADDCB("ces");
         if (sext.PfW286Flags & fPRTSCdis286)    ADDCB("psc");
         if (sext.PfW286Flags & fALTPRTSCdis286) ADDCB("aps");
         if (sext.PfW286Flags & fNoSaveVid286)   ADDCB("nss");
         fprintf(stream,"\n\n");
      }

      if (bEnha)
      {
	 fprintf(stream,"[enha_%s]\n",argv[1]);

         fprintf(stream,"params       = \"%s\"\n",eext.params);

         fprintf(stream,"dispoptvideo = ");
         if (eext.PfW386Flags2 & fVidTextMd)
            fprintf(stream,"txt\n");
         else if (eext.PfW386Flags2 & fVidLowRsGrfxMd)
            fprintf(stream,"lgr\n");
         else /* (eext.PfW386Flags2 & fVidHghRsGrfxMd) */
            fprintf(stream,"hgr\n");

         fprintf(stream,"convmem      = ");
         if (eext.minmem == 0xFFFF)
            fprintf(stream,"-1,");
         else
         {
            itoa(eext.minmem, szTmp, 10);
            fprintf(stream,"%s,",szTmp);
         }

         if (eext.maxmem == 0xFFFF)
            fprintf(stream,"-1\n");
         else
         {
            itoa(eext.maxmem, szTmp, 10);
            fprintf(stream,"%s\n",szTmp);
         }

         fprintf(stream,"emsmem       = ");
         itoa(eext.PfMinEMMK, szTmp, 10);
         fprintf(stream,"%s,",szTmp);

         if (eext.PfMaxEMMK == 0xFFFF)
            fprintf(stream,"-1\n");
         else
         {
            itoa(eext.PfMaxEMMK, szTmp, 10);
            fprintf(stream,"%s\n",szTmp);
         }

         fprintf(stream,"xmsmem       = ");
         itoa(eext.PfMinXmsK, szTmp, 10);
         fprintf(stream,"%s,",szTmp);

         if (eext.PfMaxXmsK == 0xFFFF)
            fprintf(stream,"-1\n");
         else
         {
            itoa(eext.PfMaxXmsK, szTmp, 10);
            fprintf(stream,"%s\n",szTmp);
         }

         fprintf(stream,"dispusage    = ");
         if (eext.PfW386Flags & fFullScreen)
            fprintf(stream,"fs\n");
         else
            fprintf(stream,"win\n");

         fprintf(stream,"execflags    = ");
         bFirst = TRUE;
         if (eext.PfW386Flags & fBackground) ADDCB("bgd");
         if (eext.PfW386Flags & fExclusive)  ADDCB("exc");
         fprintf(stream,"\n");

         fprintf(stream,"multaskopt   = ");
         itoa(eext.PfBPriority, szTmp, 10);
         fprintf(stream,"%s,",szTmp);
         itoa(eext.PfFPriority, szTmp, 10);
         fprintf(stream,"%s\n",szTmp);

         fprintf(stream,"procmemflags = ");
         bFirst = TRUE;
         if (eext.PfW386Flags & fPollingDetect) ADDCB("dit");
         if (eext.PfW386Flags & fEMSLocked)     ADDCB("eml");
         if (eext.PfW386Flags & fXMSLocked)     ADDCB("xml");
         if (!(eext.PfW386Flags & fNoHMA))      ADDCB("hma");
         if (eext.PfW386Flags & fVMLocked)      ADDCB("lam");
         fprintf(stream,"\n");

         fprintf(stream,"dispoptports = ");
         bFirst = TRUE;
         if (!(eext.PfW386Flags2 & fVidNoTrpTxt))    ADDCB("txt");
         if (!(eext.PfW386Flags2 & fVidNoTrpLRGrfx)) ADDCB("lgr");
         if (!(eext.PfW386Flags2 & fVidNoTrpHRGrfx)) ADDCB("hgr");
         fprintf(stream,"\n");

         fprintf(stream,"dispflags    = ");
         bFirst = TRUE;
         if (eext.PfW386Flags2 & fVidTxtEmulate) ADDCB("emt");
         if (eext.PfW386Flags2 & fVidRetainAllo) ADDCB("rvm");
         fprintf(stream,"\n");

         fprintf(stream,"otheroptions = ");
         bFirst = TRUE;
         if (eext.PfW386Flags & fINT16Paste)  ADDCB("afp");
         if (eext.PfW386Flags & fEnableClose) ADDCB("cwa");
         if (eext.PfW386Flags & fALTTABdis)   ADDCB("ata");
         if (eext.PfW386Flags & fALTESCdis)   ADDCB("aes");
         if (eext.PfW386Flags & fCTRLESCdis)  ADDCB("ces");
         if (eext.PfW386Flags & fPRTSCdis)    ADDCB("psc");
         if (eext.PfW386Flags & fALTPRTSCdis) ADDCB("aps");
         if (eext.PfW386Flags & fALTSPACEdis) ADDCB("asp");
         if (eext.PfW386Flags & fALTENTERdis) ADDCB("aen");
         fprintf(stream,"\n");
      }
      fclose(stream);
   }
   else
      printf("Error opening %s\n",argv[1]);
}


void ExtractStrFromPIF(char *psz, int n)
{
   int   i = 0;
   int   iSpace = 0;
   BOOL  bSpaceFound = FALSE;

   while ((i < n) && (psz[i] != '\0'))
   {
      if (psz[i] == ' ')
      {
         if (!bSpaceFound)
         {
            bSpaceFound = TRUE;
            iSpace = i;
         }
      }
      else
         bSpaceFound = FALSE;

      i++;
   }

   if (bSpaceFound)
      psz[iSpace] = '\0';
   else
      psz[i] = '\0';
}
