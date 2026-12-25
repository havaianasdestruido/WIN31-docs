594c594,595
<   pfnt->ulAdvanceWidthPos = key.offsetTableMap[sfnt_LinearThreeShold].Offset + sizeof (LTSHHEADER);
---
>   if (pfnt->ulAdvanceWidthPos = key.offsetTableMap[sfnt_LinearThreeShold].Offset)
>      pfnt->ulAdvanceWidthPos += sizeof (LTSHHEADER);
