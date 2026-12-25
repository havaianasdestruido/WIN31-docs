/* Prototype for Execute function itself */
publicsw WORD pascal far Execute( QCH );

/* Prototypes for functions in bindExport table */

/* All of the following functions are in config.c */
publicsw void pascal far Exit( void );
publicsw void pascal far Print( void );
publicsw void pascal far Jump( WORD wCtx );
publicsw void pascal far Scroll( WORD wFlags, INT iNum );
publicsw void pascal far CreatePopup( INT iPos, WORD wID, LPSTR lpszName );
publicsw void pascal far CreateMenuItem( WORD wMenu, INT iPos, WORD wID,
                                         LPSTR lpszItem, LPSTR lpszBinding );
publicsw void pascal far DestroyPopup( WORD wID );
publicsw void pascal far DestroyMenuItem( WORD wID );
publicsw void pascal far FileJump( LPSTR lpszFile );
