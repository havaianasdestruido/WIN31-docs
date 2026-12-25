#      Macro definitions



#       Definitions for assembler

ASM=masm
#AFLAGS=-Mx -L -DLANGUAGE=$(LAN)
AFLAGS=-Mx -DLANGUAGE=$(LAN)
AINC=


#       Definitions for linker

link=link
#lflags=/MAP
lflags=
lib=




lang$(LAN).dll  :       lang$(LAN).obj lang.def
                        $(link) $(lflags) lang$(LAN),lang$(LAN).dll, , libw sdllcew, lang.def
                        rc lang.rc lang$(LAN).dll
#                       mapsym lang$(LAN)


lang$(LAN).obj  :       lang.asm lang$(LAN).inc
                        $(ASM) $(AFLAGS) $(LANFLAG) lang,lang$(LAN);



lang$(LAN).inc  :       lang$(LAN).tbl mktbl1.awk mktbl2.awk mktbl3.awk mktbl4.awk
                        awk -f mktbl1.awk lang$(LAN).tbl >  lang$(LAN).inc
                        awk -f mktbl2.awk lang$(LAN).tbl >> lang$(LAN).inc
                        awk -f mktbl3.awk lang$(LAN).tbl >> lang$(LAN).inc
                        awk -f mktbl4.awk lang$(LAN).tbl >> lang$(LAN).inc
