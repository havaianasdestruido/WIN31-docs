
#define TABGRP  WS_TABSTOP | WS_GROUP

dtMODE DIALOG 48, 48, 170, 78
    STYLE   WS_POPUP | WS_DLGFRAME
    CAPTION ": Output Mode"
Begin
    GROUPBOX        "Paper Format" , -1,     8, 4, 70, 66, WS_GROUP
    RADIOBUTTON     "&US Letter",   LETTER,  13, 16, 64, 10, WS_GROUP
    RADIOBUTTON     "&DIN A4",   DINA4,      13, 28, 64, 10
    RADIOBUTTON     "&Euro Fanfold",  FANFOLD,    13, 40, 64, 10
    CHECKBOX	    "&Wide Carriage", PAPERWIDTH,    13, 56, 64, 10
    CONTROL	    "", -1, STATIC, SS_BLACKRECT,  8, 52, 70, 1

    GROUPBOX        "Orientation", -1,      90,  4, 72, 38, WS_GROUP
    RADIOBUTTON     "&Portrait", PORTRAIT,   95, 16, 58, 10, WS_GROUP
    RADIOBUTTON     "&Landscape",LANDSCAPE,  95, 28, 58, 10

    DEFPUSHBUTTON   "OK",       IDOK,       90,  52, 32, 14, TABGRP
    PUSHBUTTON      "Cancel",   IDCANCEL,  130,  52, 32, 14, TABGRP
End

