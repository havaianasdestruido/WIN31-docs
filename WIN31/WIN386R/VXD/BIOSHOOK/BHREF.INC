Jmp_Inst	    EQU     0EAh
Dont_Hook	    EQU     -1
Iret_Inst	    EQU     0CFh



BiosHook_Ref_Data_Struc STRUC
BH_Last_Int_Hook	db	?
BH_Int_Hooks		db	5*100h dup (0)
BiosHook_Ref_Data_Struc ENDS
