# Fourth Pass

BEGIN {a = 0}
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
                        s3 = substr(s2,i4+1)
                        i5 = index(s3,">")
                        ss = substr(s3,1,i5-1)
                        if (ss == "") {
                                printf "%s\t%s\n","DB","0"
                        }
                        else {
                                printf "%s\t%s\n","DB",ss
                        }
                }
            }
            else {
                i0 = index($0,";")
                if (i0 != 1) {
                        if (index($0,"Start") != 0) {
                                printf "\n\n%s\n\n","labelB FlagTbl"
                                a++
                        }
                        else {
                        }
                }
            }

        }
    }
END {printf "\n%s\n\n","labelB FlagTblEnd"}
