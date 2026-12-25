HP PAINTJET   5/7/91

Do not attempt to use Abs move commands w/ GPC ver 1.00.
This is because the cursor position at start of page !=
logical cursor origin.

-ericbi

HP PAINTJET XL  10/2/91

The PaintJet XL appears to behave inregulary w/ the unprintable
region for Paper tray = 130/720.  Sometimes the printer clips
the last scanline & sometimes it does not.  The binary sent
to the printer in the case will give different output.
To address this, the unprintable bottom has been increased
by 1/180" to 134/720"

-ericbi

HP PAINTJET XL  10/2/91

OK, we have 2 identical PJ XL's (same firmware etc) that
produce output that differs by 4/72" vertically.
I have increased the unprintable bottom by this amount.

-ericbi
 
HP PAINTJET   1/30/92

The original HP Paintjet has a firmware bug in converting decipoints
(units used by cursor movement commands) that will result in incorrect
output if the DM_LEFT_BOUND bit in RESOLUTION.fDump is checked.
Since the XL supports data compression, un-selecting this bit will
not degrade performance for the XL, but will send more data than the
3.0 driver since it supported RLE compression & UNIDRV 1.0 doesn't. 

-ericbi
 
