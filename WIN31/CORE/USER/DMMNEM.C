/****************************************************************************/
/*									    */
/*  DMMNEM.C -								    */
/*									    */
/*	Mnemonic Character Processing Routines				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "dlgmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  FindMnemChar() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns: 0x00 if no matching char,
 *	    0x01 if menmonic char is matching,
 *	    0x80 if first char is matching
 */

int FAR FindMnemChar(LPSTR lpstr, char ch, BOOL fFirst, BOOL fPrefix)

{
  register char chc;
  register char chnext;
  char		chFirst;

  while (*lpstr == ' ')
      lpstr++;

  ch = (char)(DWORD)AnsiLower((LPSTR)(DWORD)(BYTE)ch);
  chFirst = (char)(DWORD)AnsiLower((LPSTR)(DWORD)(BYTE)(*lpstr));

#ifndef DBCS
  if (fPrefix)
    {
      while (chc = *lpstr++)
	{
	  if (((char)(DWORD)AnsiLower((LPSTR)(DWORD)(BYTE)chc) == CH_PREFIX))
	    {
	      chnext = (char)(DWORD)AnsiLower((LPSTR)(DWORD)(BYTE)*lpstr);

	      if (chnext == CH_PREFIX)
		  lpstr++;
	      else if (chnext == ch)
		  return(0x01);
	      else
		{
		  return(0x00);
		}
	    }
	}
    }
#else
#ifdef JAPAN
   if (fPrefix)
    {
      WORD wvch, xvkey;

      // get OEM-dependent virtual key code
      if ((wvch = VkKeyScan((BYTE)ch)) != -1)
	  wvch &= 0xFF;

      while (chc = *lpstr++)
	{
          if (IsDBCSLeadByte(chc)){
              lpstr++;
              continue;
          }

	  if ( (chc == CH_PREFIX) ||
	       (KanjiMenuMode == KMM_ENGLISH && chc == CH_ENGLISHPREFIX) ||
	       (KanjiMenuMode == KMM_KANJI   && chc == CH_KANJIPREFIX))
	    {
	      chnext = (char)AnsiLower((LPSTR)(DWORD)(BYTE)*lpstr);

	      if (chnext == CH_PREFIX)
		  lpstr++;
	      else if (chnext == ch)
		  return(0x01);

	      // Compare should be done with virtual key in Kanji menu mode
	      // in order to accept Digit shortcut key and save English
	      // windows applications!
	      xvkey = VkKeyScan((BYTE)chnext);
	      if (xvkey != 0xFFFF && (xvkey & 0xFF) == wvch)
		  return(0x01);
	      else
		  return(0x00);
	    }
	}
     }
#else
#ifdef KOREA
  if( fPrefix )
    {
      WORD  wHangeul;
      register char  chnext2;

      if( KanjiMenuMode != KMM_KANJI ) {
	while (chc = *lpstr++)
	  {
	    if (IsDBCSLeadByte(chc)){
		lpstr++;
		continue;
	    }
	    if ( (chc == CH_PREFIX) ||
		 (KanjiMenuMode == KMM_ENGLISH && chc == CH_ENGLISHPREFIX))
	      {
		chnext = (char)AnsiLower((LPSTR)(DWORD)(BYTE)*lpstr);

		if (chnext == CH_PREFIX)
		    lpstr++;
		else if (chnext == ch)
		    return(0x01);
		else
		    return(0x00);
	      }
	  }
      }
      else { //KMM_KANJI
	if( ch >= '0' && ch <= '9' )
	    wHangeul = 0x0a3b0 | ( (BYTE)ch & 0x0f );	// junja 0 + offset
	else if( ch >= 'a' && ch <= 'z' )
	    wHangeul = TranslateHangeul( ch );
	else
	    return(0x00);

	while (chc = *lpstr++)
	  {
	    if (IsDBCSLeadByte(chc)){
		lpstr++;
		continue;
	    }
	    if(chc == CH_KANJIPREFIX)
	      {
		chnext = *lpstr++;
		chnext2 = *lpstr;

		if(chnext == HIBYTE(wHangeul) && chnext2 == LOBYTE(wHangeul))
		    return(0x01);
		else
		    return(0x00);
	      }
	  }
      }
#endif	//KOREA
#endif	//JAPAN
#endif	//!DBCS

  if (fFirst && (ch == chFirst))
      return(0x80);

  return(0x00);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  FindNextMnem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This function returns NULL if no control with the specified mnemonic
 * can be found.
 */
#define BUTTONSTYLE(hwnd)   ((LOBYTE(hwnd->style)) & (LOBYTE(~BS_LEFTTEXT)))

HWND NEAR PASCAL GNM_FindNextMnem(HWND hwndDlg, HWND hwnd, char ch)

{
   char		      rgchText[256];
   register HWND  hwndStart;
   HWND           hwndT;
   int            i = 0;
   DWORD          dwDlgCode;

   /* Check if we are in a group box so we can find local mnemonics. */
   hwndStart = GetFirstLevelChild(hwndDlg, hwnd);
   while (hwndT = GetNextDlgGroupItem(hwndDlg, hwndStart, FALSE))
   {
      i++;
      if (hwndT == hwnd || i > 60)
	      /* If we have returned to our starting window or if we have gone
	      ** through 60 iterations, let's exit. There are no local mnemonics
	      ** that match. We have to check for 60 iterations (or so) because
	      ** we run into problems with WS_GROUP not being properly defined in
	      ** rc files that we never reach this same starting window again....
	      */
         break;

      hwndStart = hwndT;
      
      /*
      ** Only check for matching mnemonic if control doesn't want characters
      ** and control isn't a static control with SS_NOPREFIX
      */
      dwDlgCode = (DWORD) SendMessage(hwndT, WM_GETDLGCODE, 0, 0L);
      if (!(dwDlgCode & DLGC_WANTCHARS) && (!(dwDlgCode & DLGC_STATIC) || !(hwndT->style & SS_NOPREFIX)))
      {
         GetWindowText(hwndT, rgchText, sizeof(rgchText));
         if (FindMnemChar((LPSTR)rgchText, ch, FALSE, TRUE) != 0)
	         return(hwndT);
      }
   }

   hwnd = hwndStart = GetFirstLevelChild(hwndDlg, hwnd);
    
   while (TRUE)
   {
      /* Start with next so we see multiples of same mnemonic. */
      hwnd = NextChild(hwndDlg, hwnd);

      /*
      ** Only check for matching mnemonic if control doesn't want characters
      ** and control isn't a static control with SS_NOPREFIX
      */
      dwDlgCode = (DWORD) SendMessage(hwnd, WM_GETDLGCODE, 0, 0L);
      if (!(dwDlgCode & DLGC_WANTCHARS) && (!(dwDlgCode & DLGC_STATIC) || !(hwnd->style & SS_NOPREFIX)))
	   {
	      GetWindowText(hwnd, rgchText, sizeof(rgchText));
	      if (FindMnemChar(rgchText, ch, FALSE, TRUE) != 0)
	         break;
	   }

      if (hwnd == hwndStart)
	      return(NULL);
   }

   return(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GotoNextMnem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/


HWND FAR PASCAL GotoNextMnem(HWND hwndDlg, register HWND hwnd, char ch)

{
   register WORD  code;
            HWND  hwndFirstFound = NULL;
            int   count = 0;

   /*
   ** Loop for a long time but not long enough so we hang...
   */
   while (count < 256*2)
   {
      /* If the dialog box doesn't has the mnemonic specified, return NULL. */
      if ((hwnd = GNM_FindNextMnem(hwndDlg, hwnd, ch)) == NULL)
	      return(NULL);

      code = (WORD)(DWORD)SendMessage(hwnd, WM_GETDLGCODE, 0, 0L);

      /*
      ** If a non-disabled static item, then jump ahead to nearest tabstop. 
      */
      if (code & DLGC_STATIC && !TestWF(hwnd, WFDISABLED))
	   {  
	      hwnd = GetNextDlgTabItem(hwndDlg, hwnd, FALSE);

	      /* I suppose we should do a getdlgcode here, but who is going to
	      ** label a button with a static control?  The setup guys, that's
	      ** who...  Also, generally useful for ownerdraw buttons which are
	      ** labeled with a static text item.  
	      */
	 code = (WORD)(DWORD)SendMessage(hwnd, WM_GETDLGCODE, 0, 0L);
	   }

      if (!TestWF(hwnd, WFDISABLED))
	   {
	      /* Is it a Pushbutton? */
	      if (!(code & DLGC_BUTTON))
	         /* No, simply give it the focus. */
	         DlgSetFocus(hwnd);
	      else
	      {
	         /* Yes, click it, but don't give it the focus. */
	         if ((code & DLGC_DEFPUSHBUTTON) || (code & DLGC_UNDEFPUSHBUTTON))
		      {
               int i;

			 SendMessage(hwnd, BM_SETSTATE, (WPARAM)TRUE, 0L);    // Flash button
		         for (i=0; i < 10000; i++);                   // Delay
		         SendMessage(hwnd, BM_SETSTATE, FALSE, 0L);   // Un-Flash it

		         /* Send the WM_COMMAND message. */
                DONTREVALIDATE();
		        SendMessage(hwnd->hwndParent, WM_COMMAND, 
			   (WPARAM)(WORD)hwnd->hMenu, MAKELPARAM(hwnd, BN_CLICKED));

		         return((HWND)1);
		      }
	         else
		      {
		         /* Because BM_CLICK processing will result in BN_CLICK msg,
		         ** SetFocus must be prevented from sending the same msg;
		         ** Otherwise, it will notify parent twice!
		         ** Fix for Bug #3024 -- SANKAR -- 09-22-89 --
		         */
		         BUTTONSTATE(hwnd) |= BFDONTCLICK;
		         DlgSetFocus(hwnd);
		         BUTTONSTATE(hwnd) &= ~BFDONTCLICK;

               /*
               ** Send click message if button has a UNIQUE mnemonic
               */
	            if (GNM_FindNextMnem(hwndDlg, hwnd, ch) == hwnd)
			    SendMessage(hwnd, BM_CLICK, (WPARAM)TRUE, 0L);
		      }
	      }

	      return (hwnd);
	   }
      else
	   {
	      /*
         ** Stop if we've looped back to the first item we checked
	      */
	      if (hwnd == hwndFirstFound)
              return(NULL);

	      if (!hwndFirstFound)
            hwndFirstFound = hwnd;
	   }

      count++;

   } /* Loop for a long time */

   return(NULL);
}
