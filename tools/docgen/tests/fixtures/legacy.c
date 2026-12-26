/* Microsoft C extensions and inline assembly. */
static int before(void)
{
    _asm {
        mov ax, bx
        call ExternalHelper
        mov ax, ExternalData
    }
    return 1;
}

BOOL (NEAR FWordCp(cp, dcp))
typeCP cp;
typeCP dcp;
{
    return FetchCp(cp);
}

int after_inline(void)
{
    return before();
}
