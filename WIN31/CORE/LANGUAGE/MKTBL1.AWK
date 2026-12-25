# First Pass

BEGIN {a = 0}
    {
        if (length != 0) {
            if (a != 0) {
                i0 = index($0,"LangStruct")
                if (i0 != 0) {
                        i1 = index($0,"<")
                        i2 = index($0,",")
                        printf "%s\t%s\n","DB",substr($0,i1+1,i2-i1-1)
                }
            }
            else {
                i0 = index($0,";")
                if (i0 != 1) {
                        if (index($0,"Start") != 0) {
                                printf "\n\n%s\n\n","labelB SortWght"
                                a++
                        }
                        else {
                                print
                        }
                }
            }

        }
    }
END {printf "\n%s\n\n","labelB SortWghtEnd"}
