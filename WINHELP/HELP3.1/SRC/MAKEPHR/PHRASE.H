/* phrase.h
 */


typedef struct _phrase 
    {
    char * sz;        /* Pointer to phrase string */
    int coc;          /* Number of occurances of phrase */
    int cch;          /* Length of phrase */
    int cbSavings;    /* Number of bytes saved by suppressing phrase */
    } FR;

extern int  CbSaveCchC(int,int);
extern void SelectPhrase(FR, FILE *);
