@echo off
: LoadMac.cmd
:
:   This batch file will send EVERYTHING that is needed to build Help 3.5 on
:   a Macintosh over a SCSI connection using sc.  This assumes that there is
:   a SCSI connection functioning between the two machines.
:
:   User interaction is kept to a minimum but due to some braindeadness of
:   sc they will have to do a few things manually.
:

echo To use this batch file you must have several things already in place:
echo.
echo	1) A SCSI card in your PC and a cable connecting it to the Mac.
echo	2) A folder in the main disk window called 'mpw'.
echo	3) A folder in the main disk window for the Help source.
echo	   (something like 'Help3.5')
echo	4) The HELPDIR environment variable and the MACHELPDIR environment
echo	   variable set to the name of the folder with two colons in front.
echo	   (example - set MACHELPDIR=::Help3.5)
echo	   The THCTOOLS environment variable should also be set up correctly.
echo	5) Be sure that the Mac has the Finder as the active application.
echo.
echo If all these criteria are met you can continue from here.
pause

: We start by sending the root of MPW and providing a script which will
: create the rest of the directory hierarchy so the user doesn't have to deal
: with it.

echo.
echo.
echo Copying MPW Root Directory...
cd %THCTOOLS%\mpw
sed -e "s/HELP/%MACHELPDIR%/g" -e "s/:::/::/g" < work.src > worksht
sc copy -r -t "APPL" -c "MPS " mpwshell ":::mpw:MPW Shell"
sc copy -l -t "TEXT" -c "MPS " startup ":::mpw:Startup"
sc copy -l -t "TEXT" -c "MPS " suspend ":::mpw:Suspend"
sc copy -l -t "TEXT" -c "MPS " resume ":::mpw:Resume"
sc copy -l -t "TEXT" -c "MPS " quit ":::mpw:Quit"
sc copy -l -t "TEXT" -c "MPS " mpwhelp ":::mpw:MPW.Help"
sc copy -l -t "TEXT" -c "MPS " worksht ":::mpw:UserStartup"


echo.
echo.
echo Now open the MPW folder on the Mac and double-click on the MPW Shell
echo icon to run MPW.  When the cursor stops spinning, Quit from MPW.
echo (Really!  It's done what it need to do already.)  Come back to here
echo when the Mac has returned to the Finder.
echo.
pause

: Now we can go to each directory and send the files over using the blast
: script that is found in each directory of the MPW tree and by using the
: send batch file for the Help source tree.  There are two methods due to
: the file naming differences between the two systems.

echo.
echo.
echo Copying MPW Files...
sc copy -l -t "TEXT" -c "MPS " ustart ":::mpw:UserStartup"
sc copy -l -t "TEXT" -c "MPS " ustarth ":::mpw:UserStartup.Help"
cd intrface\ainc
cd
sc shell < blast.sc
cd ..\amac
cd
sc shell < blast.sc
cd ..\cinc
cd
sc shell < blast.sc
cd ..\rinc
cd
sc shell < blast.sc
cd ..\..\lib\clib
cd
sc shell < blast.sc
cd ..\lib
cd
sc shell < blast.sc
cd ..\..\rommaps
cd
sc shell < blast.sc
cd ..\scripts
cd
sc shell < blast.sc
cd ..\tools
cd
sc shell < blast.sc

: and now the Help files

echo.
echo Copying Help Source Files...
cd %HELPDIR%\inc
cd
call send *.*
cd macinc
cd
call send *.*
cd ..\..\maclib
cd scripts
cd
sc copy -l dirmenu "%MACHELPDIR%:Scripts:HelpDirMenu"
cd ..\..\src
cd anno
cd
call send *.*
cd ..\bitmap
cd
call send *.*
cd ..\bookmark
cd
call send *.*
cd ..\btree
cd
call send *.*
cd ..\compress
cd
call send *.*
cd ..\exe
cd
call send *.*
cd ..\fcmanage
cd
call send *.*
cd ..\frame
cd
call send *.*
cd ..\fs
cd
call send *.*
cd ..\hdrv
cd
call send *.*
cd ..\macapp
cd
call send *.*
cd ..\maclayer
cd
call send *.*
cd ..\macshell
cd
call send *.*
cd ..\makephr
cd
call send *.*
cd ..\meta
cd
call send *.*
cd ..\nav
cd
call send *.*
cd ..\rm
cd
call send *.*
cd ..\rtf
cd
call send *.*
cd ..\search
cd
call send *.*
cd ..\upgrade
cd
call send *.*
cd ..\util
cd
call send *.*
cd ..\walkfc
cd
call send *.*
cd ..\whc
cd
call send *.*

echo.
echo.
echo Files Tranfers completed, you should now have a working build system.
echo.
