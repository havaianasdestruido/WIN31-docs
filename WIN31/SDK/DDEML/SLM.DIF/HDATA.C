131,134c131,138
<     pDdeMem = (DDEPOKE FAR *)GlobalLock(HIWORD(hData));
<     fRelease |= pDdeMem->fRelease;
<     fmt = pDdeMem->cfFormat;
<     GlobalUnlock(HIWORD(hData));
---
>     if (LOWORD(hData) & HDATA_EXEC) {
>         fRelease |= !(LOWORD(hData) & HDATA_APPOWNED);
>     } else {
>         pDdeMem = (DDEPOKE FAR *)GlobalLock(HIWORD(hData));
>         fRelease |= pDdeMem->fRelease;
>         fmt = pDdeMem->cfFormat;
>         GlobalUnlock(HIWORD(hData));
>     }
