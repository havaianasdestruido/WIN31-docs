# Second Pass

BEGIN {a = 0
       print "IFNDEF NOLOWTBL"}
    {
        if (length != 0) {
            if (a != 0) {
                i0 = index($0,"LangStruct")
                if (i0 != 0) {
                        i1 = index($0,"<")
                        i2 = index($0,",")
                        s1 = substr($0,i2+1)
                        i3 = index(s1,",")
                        printf "%s\t%s\n","DB",substr(s1,1,i3-1)
                }
            }
            else {
                i0 = index($0,";")
                if (i0 != 1) {
                        if (index($0,"Start") != 0) {
                                printf "\n\n%s\n\n","labelB LowCase"
                                a++
                        }
                        else {
                        }
                }
            }

        }
    }
END {printf "\n%s\n\n","labelB LowCaseEnd"
     printf "\n%s\n\n","ENDIF; NOLOWTBL"}
