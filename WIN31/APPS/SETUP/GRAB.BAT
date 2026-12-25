net use g: /d
net use g: \\pyrex\win31 rover
del setup.inf
del control.inf
mkinf -u -cd:g:\compress -ed:g:\nodebug

