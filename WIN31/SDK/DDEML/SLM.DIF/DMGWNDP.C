482a483
>             pXad->state = XST_DATARCVD;
490,495c491,501
<             if (pMem && ((DDEDATA FAR*)pMem)->fAckReq) {
<                 // reuse atom from data message
<                 PostDdeMessage(&pci->ci, WM_DDE_ACK, hwnd, MAKELONG(DDE_FACK, hi));
<             } else {
<                 if (hi) {
<                     GlobalDeleteAtom(hi);   // free message copy
---
> 
>             if (pMem != NULL) {
>                 if (!((DDEDATA FAR*)pMem)->fRelease) {
>                     //
>                     // Since this is potentially a synchronous request which
>                     // the app has to free, we must give the app a copy
>                     // so the origonal one can safely be freed by the server.
>                     //
>                     pXad->pdata = CopyHDDEDATA(pci->ci.pai, MAKELONG(0, lo));
>                 } else {
>                     pXad->pdata = RecvPrep(pci->ci.pai, lo, 0);
496a503,510
>                 if (((DDEDATA FAR*)pMem)->fAckReq) {
>                     // reuse atom from data message
>                     PostDdeMessage(&pci->ci, WM_DDE_ACK, hwnd, MAKELONG(DDE_FACK, hi));
>                 } else {
>                     if (hi) {
>                         GlobalDeleteAtom(hi);   // free message copy
>                     }
>                 }
498,499d511
<             pXad->state = XST_DATARCVD;
<             pXad->pdata = RecvPrep(pci->ci.pai, lo, 0);
