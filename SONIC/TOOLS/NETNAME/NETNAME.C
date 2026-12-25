void GetNetName(char *pBuffer)
{
    _asm
    {
        mov     bx, pBuffer     ; ds:bx -> pBuffer

        xor     ax,ax           ; zero the buffer
        mov     [bx],ax
        mov     [bx+2],ax
        mov     [bx+4],ax
        mov     [bx+8],ax
        mov     [bx+10],ax
        mov     [bx+12],ax
        mov     [bx+14],ax

        mov     dx, bx          ; ds:dx -> pBuffer
        mov     ax, 5E00h       ; get machine name
        int     21h
        cmc
        sbb     ax,ax
    }
}

main()
{
    char achNetName[16];
    int i;

    GetNetName(achNetName);

    for (i=15; i>=0 && (achNetName[i] == ' ' || achNetName[i] == 0); i--)
        achNetName[i] = 0;

    if (achNetName[0] == 0)
        printf("#undef NETNAME\n");
    else
        printf("#define NETNAME \"%s\"\n", achNetName);
}
