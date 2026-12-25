del %2
for %%F in (*.inc) do command /c %1\makemsg2.bat %1 %2 %%F
for %%F in (*.h) do command /c %1\makemsg2.bat %1 %2 %%F
for %%F in (*.asm) do command /c %1\makemsg2.bat %1 %2 %%F
for %%F in (*.rc) do command /c %1\makemsg2.bat %1 %2 %%F
