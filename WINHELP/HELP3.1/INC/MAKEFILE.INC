#############################################################################
#
#  MAKEFILE.INC
#
#  Copyright (C) Microsoft Corporation 1989.
#  All Rights reserved.
#
#############################################################################
#
#  Current Owner: LeoN
#
#############################################################################
#
#  Program Description: Included Makefile defining include file groups
#
#############################################################################
#
#  Revision History: Created ???
#  09-Mar-1990  LeoN    Changed to new makefile stuff
#                       Created h_misc.win and h_helpw.win for internal use.
#  15-Oct-1990  LeoN    Added secwin.h and h_secwin
#     09 Aug 90 t-AlexC   added fm.h and fid.h to h_llfile.win
#  26-Nov-1990  Tomsn   h_cmpres.c now depends on version.h since phrase
#                       tables are compressed only under ver 3.5.
#  03-Dec-1990  LeoN    Added h_windb
#  03-Dec-1990  LeoN    Correct dependancy
#  18-Dec-1990  RobertBu Correct dependancy
#  25-Jan-1991  DavidFe  Added Mac build targets
#  05-Feb-1991  RobertBu Added h_address, h_rawhid, and h_cmdobj
#  17-Apr-1991  LeoN    Added h_minifr.win
#
#############################################################################

h_addrss: h_de \
  $(INCDIR)\address.h

h_addrss.win: h_addrss

h_addrss.mac: h_addrss


h_anno: h_help \
	$(INCDIR)\rc.h \
	$(INCDIR)\fs.h \
	$(INCDIR)\fc.h \
	$(INCDIR)\frlist.h \
	$(INCDIR)\de.h \
	$(INCDIR)\textout1.h \
	h_font \
	$(INCDIR)\frame.h \
	$(INCDIR)\nav.h \
	h_bmk \
	$(INCDIR)\anno.h

h_anno.win:	h_anno \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\str.h \
		$(WININCDIR)\textout.h \
		$(WININCDIR)\misclyr.h

h_anno.mac:	h_anno \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\str.h \
		$(MACINCDIR)\textout.h \
		$(MACINCDIR)\misclyr.h

h_api:  $(INCDIR)\helpapi.h

h_assert: h_help \
	$(INCDIR)\assertf.h

h_assert.win:	h_assert h_misc.win

h_assert.mac:	h_assert h_misc.mac

h_assert.os2:	h_assert $(OS2INCDIR)\misc.h

h_back: $(INCDIR)\back.h \
        $(INCDIR)\rc.h

h_bitmap: h_help \
	$(INCDIR)\rc.h \
	$(INCDIR)\fs.h \
	$(INCDIR)\fc.h \
	$(INCDIR)\frlist.h \
	$(INCDIR)\de.h \
	$(INCDIR)\textout1.h \
	h_font \
	$(INCDIR)\frame.h \
	h_bmk \
	$(INCDIR)\bitmap.h

h_bitmap.win:	h_bitmap \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\str.h \
		$(WININCDIR)\textout.h

h_bitmap.mac:	h_bitmap \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\str.h \
		$(MACINCDIR)\textout.h

h_bitmap.os2:	h_bitmap \
		$(OS2INCDIR)\misc.h \
		$(OS2INCDIR)\mem.h \
		$(OS2INCDIR)\str.h \
		$(OS2INCDIR)\textout.h

h_bmk:	h_help \
	$(INCDIR)\rc.h \
	$(INCDIR)\fs.h \
	$(INCDIR)\fc.h \
	$(INCDIR)\frlist.h \
	$(INCDIR)\de.h \
	$(INCDIR)\textout1.h \
	h_font \
	$(INCDIR)\frame.h \
	$(INCDIR)\bookmark.h

h_bmk.win:	h_bmk \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\str.h \
		$(WININCDIR)\textout.h

h_bmk.mac:	h_bmk \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\str.h \
		$(MACINCDIR)\textout.h

h_bs:	h_help \
	$(INCDIR)\fc.h \
	$(INCDIR)\frlist.h \
	$(INCDIR)\de.h \
	$(INCDIR)\textout1.h \
	h_font \
	$(INCDIR)\frame.h \
	$(INCDIR)\bs.h \
	h_bmk

h_bs.win:	h_bs \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\textout.h

h_bs.mac:	h_bs \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\textout.h

h_btree: h_help \
	$(INCDIR)\rc.h \
	$(INCDIR)\fs.h \
	$(INCDIR)\btree.h

h_btree.win:	h_btree \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\str.h

h_btree.mac:	h_btree \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\str.h

h_btree.os2:	h_btree \
		$(OS2INCDIR)\misc.h \
		$(OS2INCDIR)\mem.h \
		$(OS2INCDIR)\str.h

h_button.win: $(WININCDIR)\button.h

h_button.mac: $(MACINCDIR)\button.h

h_cbt.win: $(WININCDIR)\cbt.h

h_cmdobj: $(INCDIR)\cmdobj.h

h_cmdobj.win: h_cmdobj

h_cmdobj.mac: h_cmdobj

h_cmpres: h_help \
	$(INCDIR)\rc.h \
	$(INCDIR)\compress.h \
	$(INCDIR)\version.h

h_cmpres.win: h_cmpres h_misc.win

h_cmpres.mac: h_cmpres h_misc.mac

h_cmpres.os2: h_cmpres $(OS2INCDIR)\misc.h

h_cursor: h_help

h_cursor.win:	h_cursor h_misc.win \
		$(WININCDIR)\cursor.h

h_cursor.mac:	h_cursor h_misc.mac \
		$(MACINCDIR)\cursor.h


h_de:	h_help \
	$(INCDIR)\fc.h \
	$(INCDIR)\frlist.h \
	$(INCDIR)\de.h \
	$(INCDIR)\textout1.h \
	h_font \
	$(INCDIR)\frame.h \
	h_bmk \
	h_ll

h_de.win:	h_de \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\textout.h

h_de.mac:	h_de \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\textout.h

h_de.os2:	h_de \
		$(OS2INCDIR)\misc.h \
		$(OS2INCDIR)\mem.h \
		$(OS2INCDIR)\textout.h

h_dll.win: $(WININCDIR)\dll.h

h_fcm:	h_help \
	$(INCDIR)\fc.h

h_fcm.win:	h_fcm \
    h_misc.win

h_fcm.mac:	h_fcm \
    h_misc.mac

h_fcm.os2:  h_fcm

h_fmt:	$(INCDIR)\fmt.h \
        $(INCDIR)\rc.h

h_font: h_help \
	h_fontt \
	$(INCDIR)\font.h

h_font.win:	h_font \
		h_misc.win

h_font.mac:	h_font \
		h_misc.mac

h_frame: h_help \
	$(INCDIR)\fc.h \
	$(INCDIR)\de.h \
	h_font \
	$(INCDIR)\frame.h

h_frame.win:	h_frame h_misc.win \
		$(WININCDIR)\mem.h

h_frame.mac:	h_frame h_misc.mac \
		$(MACINCDIR)\mem.h

h_frchck: h_help \
	$(INCDIR)\frcheck.h

h_frchck.win:	h_frchck \
		h_misc.win

h_frchck.mac:	h_frchck \
		h_misc.mac

h_frchck.os2:	h_frchck $(OS2INCDIR)\misc.h

h_frconv: h_help \
	$(INCDIR)\fc.h \
	$(INCDIR)\frlist.h \
	$(INCDIR)\de.h \
	$(INCDIR)\textout1.h \
	h_font \
	$(INCDIR)\frame.h \
	h_bmk \
	$(INCDIR)\frconv.h

h_frconv.win:	h_frconv \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\textout.h

h_frconv.mac:	h_frconv \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\textout.h

h_frconv.os2:	h_frconv \
		$(OS2INCDIR)\misc.h \
		$(OS2INCDIR)\mem.h \
		$(OS2INCDIR)\textout.h

h_fs:	h_help \
	$(INCDIR)\rc.h \
        $(INCDIR)\fs.h

h_fs.win:	h_fs \
		h_misc.win \
		$(WININCDIR)\mem.h \
                $(WININCDIR)\str.h \
                h_llfile.win

h_fs.mac:	h_fs \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\str.h \
		h_llfile.mac

h_fs.os2:	h_fs \
		$(OS2INCDIR)\misc.h \
		$(OS2INCDIR)\mem.h \
                $(OS2INCDIR)\str.h \
                h_llfile.os2

h_genmsg: h_help

h_genmsg.win:	h_genmsg h_misc.win \
		$(WININCDIR)\genmsg.h

h_genmsg.mac:	h_genmsg h_misc.mac \
		$(MACINCDIR)\genmsg.h

h_histry.win: $(WININCDIR)\history.h \
               $(INCDIR)\rc.h \
	       $(WININCDIR)\str.h

h_histry.mac: $(MACINCDIR)\history.h \
               $(INCDIR)\rc.h \
	       $(MACINCDIR)\str.h

h_imbed.win: $(WININCDIR)\imbed.h

h_imbed.mac: $(MACINCDIR)\imbed.h

h_list: h_help \
	$(INCDIR)\frlist.h

h_list.win:	h_list \
		h_misc.win

h_list.mac:	h_list \
		h_misc.mac

h_ll: $(INCDIR)\ll.h

h_llfile: h_help

h_llfile.win:	h_llfile h_misc.win \
		$(WININCDIR)\fm.h \
		$(WININCDIR)\fid.h

h_llfile.mac:	h_llfile h_misc.mac \
		$(MACINCDIR)\fm.h \
		$(MACINCDIR)\fid.h

h_llfile.os2:	h_llfile $(OS2INCDIR)\misc.h \
		$(OS2INCDIR)\fm.h \
		$(OS2INCDIR)\fid.h

h_mem: h_help

h_mem.win:	h_mem h_misc.win \
		$(WININCDIR)\mem.h

h_mem.mac:	h_mem h_misc.mac \
		$(MACINCDIR)\mem.h

h_mem.os2:	h_mem $(OS2INCDIR)\misc.h $(OS2INCDIR)\mem.h

h_minifr.win:   $(WININCDIR)\minifram.h

h_msclyr: h_help

h_msclyr.win:	h_msclyr h_misc.win \
	$(WININCDIR)\misclyr.h \
	$(INCDIR)\de.h

h_msclyr.mac:	h_msclyr h_misc.mac \
		$(MACINCDIR)\misclyr.h

h_bind.win: $(INCDIR)\binding.h

h_bind.mac: $(INCDIR)\binding.h

h_nav:	h_help \
	$(INCDIR)\fc.h \
	$(INCDIR)\frlist.h \
	$(INCDIR)\de.h \
	$(INCDIR)\textout1.h \
	h_font \
	$(INCDIR)\frame.h \
	$(INCDIR)\nav.h \
	h_bmk

h_nav.win:	h_nav \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\textout.h \

h_nav.mac:	h_nav \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\textout.h \

h_objcts: h_help \
	$(INCDIR)\objects.h

h_objcts.win:	h_objcts h_misc.win

h_objcts.mac:	h_objcts h_misc.mac

h_objcts.os2:	h_objcts $(OS2INCDIR)\misc.h

h_print: h_help \
	$(INCDIR)\print.h

h_print.win:	h_print \
		h_misc.win

h_print.mac:	h_print \
		h_misc.mac

h_rawhid: $(INCDIR)\rawhide.h

h_rawhid.win: h_rawhid

h_rawhid.mac: h_rawhid

h_rc:	h_help \
	$(INCDIR)\rc.h

h_rc.win:	h_rc h_misc.win

h_rc.mac:	h_rc h_misc.mac

h_res.win: $(WININCDIR)\resource.h

h_res.mac: $(MACINCDIR)\resource.h

h_rtf:	h_help \
	$(INCDIR)\rtf.h \
	$(INCDIR)\rtf.h \
	$(INCDIR)\token.h \
	$(INCDIR)\rtf.h

h_rtf.os2:	h_rtf $(OS2INCDIR)\misc.h

h_scroll: h_help \
	$(INCDIR)\fc.h \
	$(INCDIR)\frlist.h \
	$(INCDIR)\de.h \
	$(INCDIR)\textout1.h \
	h_font \
	$(INCDIR)\frame.h \
	h_bmk

h_scroll.win:	h_scroll \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\textout.h \
		$(WININCDIR)\scrollbr.h

h_scroll.mac:	h_scroll \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\textout.h \
		$(MACINCDIR)\scrollbr.h

h_search: h_help \
	$(INCDIR)\rc.h \
	$(INCDIR)\fs.h \
	h_btree \
	$(INCDIR)\fc.h \
	$(INCDIR)\frlist.h \
	$(INCDIR)\de.h \
	$(INCDIR)\textout1.h \
	h_font \
	$(INCDIR)\frame.h \
	$(INCDIR)\nav.h \
	h_bmk \
	$(INCDIR)\srch.h

h_search.win:	h_search \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\str.h \
		$(WININCDIR)\textout.h

h_search.mac:	h_search \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\str.h \
		$(MACINCDIR)\textout.h

h_str:	h_help

h_str.win:	h_str \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\str.h

h_str.mac:	h_str \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\str.h

h_str.os2:	h_str \
		$(OS2INCDIR)\misc.h \
		$(OS2INCDIR)\mem.h \
		$(OS2INCDIR)\str.h

h_sgl:	h_help \
	$(INCDIR)\fc.h \
	$(INCDIR)\frlist.h \
	$(INCDIR)\de.h \
	$(INCDIR)\textout1.h \
	h_font \
	$(INCDIR)\frame.h \
	h_bmk

h_sgl.win:	h_sgl \
		h_misc.win \
		$(WININCDIR)\mem.h \
		$(WININCDIR)\textout.h \
		$(WININCDIR)\sgl.h

h_sgl.mac:	h_sgl \
		h_misc.mac \
		$(MACINCDIR)\mem.h \
		$(MACINCDIR)\textout.h \
		$(MACINCDIR)\sgl.h

h_stack:        $(INCDIR)\stack.h \
                $(INCDIR)\rc.h

h_txtout: h_help \
	$(INCDIR)\textout1.h

h_txtout.win:	h_txtout h_misc.win \
		$(WININCDIR)\textout.h

h_txtout.mac:	h_txtout h_misc.mac \
		$(MACINCDIR)\textout.h

h_vers: $(INCDIR)\version.h

h_windb:        $(INCDIR)\windb.h

h_winspc: h_help

h_winspc.win:	h_winspc \
		h_misc.win

h_macspc: h_misc.mac

#*-----------------------------------------------------------------*\
# Internal use only.  sub-dependency of many external dependencies.
#*-----------------------------------------------------------------*/
h_misc.win:	h_help \
		h_helpw.win \
		$(WININCDIR)\misc.h \
		$(WININCDIR)\winonly.h \
		$(WININCDIR)\hungary.h

h_misc.mac:	h_help \
		$(MACINCDIR)\misc.h

#*-----------------------------------------------------------------*\
# Internal use only.  sub-dependency of many external dependencies.
#*-----------------------------------------------------------------*/
h_helpw.win:	$(WININCDIR)\helpwin.h

#*-----------------------------------------------------------------*\
# Internal use only.  sub-dependency of many external dependencies.
#*-----------------------------------------------------------------*/
h_help:  $(INCDIR)\help.h \
	    $(INCDIR)\helpmisc.h
#*-----------------------------------------------------------------*\
# Internal use only.  sub-dependency of many external dependencies.
#*-----------------------------------------------------------------*/
h_fontt: h_help

h_fontt.win: h_fontt h_misc.win \
		$(WININCDIR)\fonttype.h

h_fontt.mac: h_fontt h_misc.mac \
		$(MACINCDIR)\fonttype.h

h_fontt.os2: h_fontt $(OS2INCDIR)\misc.h

h_secwin:       $(INCDIR)\secwin.h

h_zeck:       $(INCDIR)\zeck.h
