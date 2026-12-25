:TOP

out -f %1
if ERRORLEVEL 1 goto ERROR
goto OK
:ERROR
ECHO error checking out %1 >> d:\win31\logs\logfile.txt
goto NEXT

:OK
del %1

:NEXT
shift
if "%1"=="" goto END
goto TOP

:END

