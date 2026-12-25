#define INSTRUCTIONS                                                             \
"Sets up Windows 3.1 on your system."                                            \
"\n"                                                                             \
"setup [/N] [/I] [/O:filespec] [/S:filepath] [/B] [/T] [/C] [/A] [/H:filespec]\n"\
"\n"                                                                             \
" /N           - Sets up a shared copy of Windows from a network server.\n"      \
" /I           - Ignores hardware detection. During Setup, user will need to\n"  \
"                check accuracy of settings on System Information screen,\n"     \
"                and possibly make corrections.\n"                               \
" /O:filespec  - Specifies the SETUP.INF file.\n"                                \
" /S:filepath  - Specifies a path to the setup disk(s).\n"                       \
" /B           - Sets up Windows with monochrome display attributes.\n"          \
" /T           - Searches the drive for memory-resident (TSR) programs, and\n"   \
"                notifies you about certain programs. For information about\n"   \
"                using specific programs with Setup or Windows, see SETUP.TXT.\n"\
" /C           - Turns off the search for memory-resident (TSR) programs.\n"     \
" /A           - Administrative setup -- places Windows on a network server.\n"  \
"                Setup expands and copies all files on every disk to a given\n"  \
"                directory, and marks them read-only.\n"                         \
" /H:filespec  - Batch mode setup. Sets up Windows with little or no user\n"     \
"                interaction. \"Filespec\" is the name of the system settings\n" \
"                file that contains user's configuration settings. If\n"         \
"                \"filespec\" is not in the directory from which Windows is\n"   \
"                being set up, the path must be included.\n"

#define INVALID_PROCESSOR                                                  \
"\n"                                                                       \
"You attempted to install Windows 3.1 on a computer with an 8086 or\n"     \
"8088 processor.  Windows 3.1 requires an 80286 processor (or higher).\n"  \
"\n"

#define BAD_SWITCH  \
"\n"                \
"Bad switch: "

#define INVALID_WINMATIC   \
"\n"                       \
"Specified Hands-off installation file does not exist.\n"

/* Name of setup program */
#define EXENAME         "setup.exe"
