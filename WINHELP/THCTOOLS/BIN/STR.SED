s/\([^A-Za-z_0-9]\)H_SG\([^A-Za-z_0-9]\)/\1H_STR\2/g
s/\([^A-Za-z_0-9]\)H_SG$/\1H_STR/g
s/^H_SG\([^A-Za-z_0-9]\)/H_STR\1/g

s/\([^A-Za-z_0-9]\)h_sg\([^A-Za-z_0-9]\)/\1h_str\2/g
s/\([^A-Za-z_0-9]\)h_sg$/\1h_str/g
s/^h_sg\([^A-Za-z_0-9]\)/h_str\1/g

s/\([^A-Za-z_0-9]\)sg\./\1str\./g
s/^sg\./str\./g

s/\([^A-Za-z_0-9]\)SG\([^A-Za-z_0-9]\)/\1SZ\2/g
s/\([^A-Za-z_0-9]\)SG$/\1SZ/g
s/^SG\([^A-Za-z_0-9]\)/SZ\1/g

s/sg\([^a-z.]\)/sz\1/g
s/Sg\([^a-z]\)/Sz\1/g
s/genmsz/genmsg/g
s/Msz/Msg/g
s/\([^a-z]\)msz/\1msg/g
s/\([^a-z]\)qmsz/\1qmsg/g

s/SzFromSz//g
