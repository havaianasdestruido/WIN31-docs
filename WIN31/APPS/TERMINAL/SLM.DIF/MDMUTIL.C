161c161
<       if((serInfo.status & CSTF_XOFFSENT) || (serInfo.status & CSTF_CTSHOLD) || (serInfo.status & CSTF_DSRHOLD))
---
>       if(serInfo.fXoffSent || serInfo.fCtsHold || serInfo.fDsrHold)
385c385
<          if((serInfo.status & CSTF_XOFFHOLD) || (serInfo.status & CSTF_CTSHOLD) || (nBytes==0))    /* mbbx 1.10: CUA... */
---
>          if(serInfo.fXoffHold || serInfo.fCtsHold || (nBytes==0))    /* mbbx 1.10: CUA... */
387c387
<             if((serInfo.status & CSTF_CTSHOLD))    /* rjs bug */
---
>             if(serInfo.fCtsHold)    /* rjs bug */
