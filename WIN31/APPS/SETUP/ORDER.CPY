This file lists the order in which various files are copied
during the Windows 3.1 installation.  The first column refers
to the "Seq" column in Layouts.dat.  The second column is a
description of what those files are, and the third column is
the destination directory to which those files are copied.
Note, the "Seq" numbers are in ALPHABETICAL order.  If the
order in which files are copied in setup changes, please make
sure those changes are reflected in this file, and the person
in charge of layouts is notified.  Thanks!


seq.    Description of files.                           destination

========================= DOS HALF OF SETUP =============================

D1      setup.exe, setup.inf
D1W     "windows" section from setup.inf                root
DS      DOS non-optional files                          system
DW      DOS non-optional files                          root

========================= WIN HALF OF SETUP =============================

W1      setup.ini                                       not copied
WP      Windows optional files                          root
WRN     "net" section from setup.inf                    root
WRS     "win.shell" section from setup.inf              root
WS3     "pwin386" section from setup.inf                system
WSO     Windows non-optional files                      system
WSOMD   DOS Mouse Drivers                               root
WSOWF   Winoldap Fonts                                  system
WXDF    Windows Device dependant fonts                  system
WXTT    Windows TrueType Fonts                          system
WXYZ    prtupd.inf                                      not copied

==========================================================================

notes:
DX              DOS utilities which are not copied by setup, but MUST be
                on DISK2 of each set.
setup.ini       Must be on the LAST disk of the DOS half of setup.  
                (Basically, the floppy which is in the drive when setup
                boots into Windows).
prtupd.inf      Must be on the LAST disk of TrueType fonts.  (Basically,
                must be on the floppy which is in the drive when setup
                starts to do Printer Upgrades after copying TrueType fonts).
