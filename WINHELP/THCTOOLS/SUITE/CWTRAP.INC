'declaration for CreateWindow trap in cwtrap.dll
'SetCWTitle set the title of the window to trap
'the trap is in trap.wtd

declare sub SetCWTitle lib "cwtrap.dll" (a$)

'set it to some default so it doesn't go off on every CreateWindow

SetCWTitle "Assert"
