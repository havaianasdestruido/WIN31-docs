The makefile builds bank.exe, makekit.exe and drumkit.dat.

The adlib driver requires two binary resources, adlib.bnk and drumkit.bin.
We have an adlib.bnk file (I'm not sure where it came from, probably from
Ad Lib) that's checked into the adlib project.  bank.exe is a program that
reads this file and converts it to human-readable form.  It is not copied
anywhere (and is therefore not checked into the level1 project).

We also have a human-readable file with percussion information, called
drumkit.dat.  This file is checked in here.  I'm also not sure where this
file came from.  makekit.exe converts this file into drumkit.bin, which
is needed by the adlib driver.  There is a version of drumkit.bin (made from
the drumkit.dat in this directory) checked into the adlib project - note 
that the bank makefile DOES NOT copy this up.  So if you were to change
the drumkit.dat for some reason (which you probably have no business doing
anyway), you'd rebuild drumkit.bin here and manually copy it up and 
check it in.  

I'll be investigating where these data files came from and whether we
can or should make any changes.  In the meantime, if you have any questions
ask me (suel).
