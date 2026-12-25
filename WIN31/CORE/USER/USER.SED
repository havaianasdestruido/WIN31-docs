/^OBJ. =/,/^$/{
s/^OBJ. =//
s/\$(DEST)\\//g
s/^ //
s/\\$/+/
s/%$//
t output
b end
:output
p
:end
}
