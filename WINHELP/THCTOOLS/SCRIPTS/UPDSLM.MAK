updslmp:
    net use u: /d
    net use u: \\peyote\slm2 funky
    copy u:\binp\*.* $(THCTOOLS)\binp
    net use u: /d

updslmr:
    net use u: /d
    net use u: \\peyote\slm2 funky
    copy u:\binr\*.* $(THCTOOLS)\binr
    net use u: /d
