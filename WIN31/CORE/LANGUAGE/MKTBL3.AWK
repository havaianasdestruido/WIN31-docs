# Third Pass

BEGIN {a = 0
       print "IFNDEF NOUPPTBL"}
    {
        if (length != 0) {
            if (a != 0) {
                i0 = index($0,"LangStruct")
                if (i0 != 0) {
                        i1 = index($0,"<")
                        i2 = index($0,",")
                        s1 = substr($0,i2+1)
                        i3 = index(s1,",")
                        s2 = substr(s1,i3+1)
                        i4 = index(s2,",")
                        printf "%s\t%s\n","DB",substr(s2,1,i4-1)
                }
            }
            else {
                i0 = index($0,";")
                if (i0 != 1) {
                        if (index($0,"Start") != 0) {
                                printf "\n\n%s\n\n","labelB UppCase"
                                a++
                        }
                        else {
                        }
                }
            }

        }
    }
END {printf "\n%s\n\n","labelB UppCaseEnd"
     printf "\n%s\n\n","ENDIF; NOUPPTBL"}
