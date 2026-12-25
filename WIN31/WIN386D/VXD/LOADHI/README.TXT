
SUBDIR	       		WHAT IT CONTAINS
------	       		----------------
STUB             (1)    Source for LHITST.ASM a dummy stub which
	       		traps the WIN386 startup call and 
	       	        loads the VXD (LOADHI.EXE). As an
	       		example it allocates a hunk of XMS
	       		memory and pretends that there are
	       		16 UMB pages starting at 0C800:0

		 (2)    MAKESTUB.BAT
			This assembles and links the test stub
			and copies over the exe to the root.
	       		
	       		The Limulator should take the place
	       		of this dumb stub.

                 (3)    INT2FAPI.INC -- stub code include file


SRC              (1)    Source for UMB.ASM. This file provides
	       		the interface between the Limulator
	       		and the VXD and is a part of the VXD.
	       		
	       		Change this file to match the
			the LIM/UMBulators interface.

                  (2)   Source for COPYINST.ASM. This file has a routine
                        that is not a part of the VxD itself.
                        This routine should be called by the
                        LIM/UMBulator at "virtual-disable" time if the Windows
                        version is < 030Ah. It copies out and then deletes
                        the UMB related instance data information from the
                        Windows/386 3.00 initialization data structure,
                        copying it into a table inside the LIM/UMBulator.
                        The address of this table is later supplied to the VxD
                        via one of the routines in UMB.ASM

                  (3)   LOADHI.DEF
	       		Change the STUB statement in this
	       		file appropriately (should be the
			LIM/UMBulator EXE)

                  (4)   MAKEUMB.BAT assembles UMB.ASM twice (once with debug
                        option and once without) and copies the resulting
                        object files over to the RETOBJ & DBGOBJ directories

INCLUDE           (1)   VMM.INC needed to build UMB.ASM

RETOBJ            Retail versions of the fixed object files.
		
		  (1)	LOADHI.OBJ, INSTINIT.OBJ, INSTSWAP.OBJ
			These are precompiled retail OBJs used during link

		  (2)   UMB.OBJ will be copied over here after 
			assembling UMB.ASM in the SRC subdir

DBGOBJ            Debug versions of the fixed object files.

		  (1)	LOADHI.OBJ, INSTINIT.OBJ, INSTSWAP.OBJ
			These are precompiled debug OBJs used during link

		  (2)   UMB.OBJ will be copied over here after 
			assembling UMB.ASM in the SRC subdir
	
TOOLS			MASM5.EXE, LINK5.EXE, LINK386.EXE, ADDHDR.EXE
			
			These are all the tools that will be needed
			to build the VXD. These are the Windows 3.00
			tools.

			NOTE CAREFULLY: For those with Windows 3.10 DDKs,
					or will have them when the 3.10
					DDK is available, this device
					must be built as a 3.00 VxD so
					that it will continue to run
					on Windows 3.00. In particular,
					if using the 3.10 ADDHDR.EXE, you
					must include the "/v:0300" switch
					to tell addhdr to give the device
					a 3.00 version stamp. If you use
					the 3.10 VMM.INC, you must be careful
					not to call any of the new 3.10
					VMM services if the VMM version is
                                        < 3.10. This is also true of calls to
                                        other VxD's services such as V86MMGR.
                                        These services may be referenced, but
                                        must not be called if Get_VMM_Version
                                        indicates that you are running on a
                                        version for which these services do
                                        not exist.

ROOT directory		WHAT IT CONTAINS
--------------		----------------

                  (1)   LOADHID.LNK     --  used in linking debug VXD
                  (2)   LOADHIR.LNK     --  used in linking retail VXD
		  (3)   MAKEVXDD.BAT	--  builds the debug VXD.
		  (4)   MAKEVXDR.BAT	--  builds the retail VXD.
                  (5)   README.TXT      --  this readme file


STEPS:

	(1) go to the STUB directory and run MAKESTUB.BAT

	    LHITST.EXE would be built and copied over to the root.

        (2) go to the SRC directory and run MAKEUMB.BAT
	
            UMB.OBJ will be built and copied over to the retail and debug
            OBJ directories.

        (3) go to the root and run MAKEVXDD.BAT	or MAKEVXDR.BAT
	    to build the debug or retail versions respectively.

            This builds LOADHI.EXE which is the STUB combined with the VxD.


NOTE:

        (1) If your LIM/UMBulator device driver has an .EXE format:

	    LHITST.EXE is a dummy stub. In the final product, your
	    LIMulator EXE file would be the stub. The VxD would be
	    appended as an extended part in the .EXE file.

            In this case, you will end up having only one file which
	    will hold both the LIMulator device driver as well as the
            LoadHi VxD.

        (2) If your LIM/UMBulator device driver is a .COM format file

            We strongly recommend that you make your DOS device drivers
            EXE files rather than binary (COM) files.  DOS will load
            either type of file regardless of what extension it has.
            (The extension is irrelevent on DOS Exec functions.)
            Thus you can create a new version of your device which has
            and EXE file header, but still call it by the same name
            as your current device.

            If you insist on shipping a binary device driver, the VxD and the
            device driver cannot be combined together. You will have to
            remove the 'stub' statement in the .DEF file (causing the linker
            to use the default stub).  You must also modify the MAKEVXD?.BAT
            file to avoid doing the 'ADDHDR' part.

            You end up having a separate VxD file. However, at
	    Windows load time it is the responsibility of the
            LIM/UMBulator VxD to provide the complete path name of the
            LoadHi VxD file when responding to the INT 2FH function
            1605H broadcast.
