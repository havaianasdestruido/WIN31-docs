;       ENVIRON.INC


;       Environment Definitions
;
;       The following definitions are used for managing the environment
;       table used for assigning default device specific data to be
;       passed to the OEM's enable routine.
;
;       The Environment table will consist of pairs of entries.  The first
;       word of an entry will be the DOS Filename atom, which will be matched
;       against the DOS Filename passed into CreateDC.  The second word of an
;       entry will be the handle of the text to associate with that filename,
;       given that a null pointer was passed in for "OEMStuff".
;
;       Zero atoms will indicate free entries within the table.


EnvEntry        struc

  EnvDOSFile    dw      0               ;Atom for matching against
  hEnvStuff     dw      0               ;Global handle to OEM specific stuff

EnvEntry        ends
