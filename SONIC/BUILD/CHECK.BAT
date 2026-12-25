echo off
if not exist \sonic\bin\msadlib.drv        echo where is \sonic\bin\msadlib.drv        
if not exist \sonic\bin\msadlib.sym        echo where is \sonic\bin\msadlib.sym      
if not exist \sonic\bin\drivers.cpl      echo where is \sonic\bin\drivers.cpl    
if not exist \sonic\bin\drivers.sym      echo where is \sonic\bin\drivers.sym    
if not exist \sonic\bin\mcicda.drv       echo where is \sonic\bin\mcicda.drv     
if not exist \sonic\bin\mcicda.sym       echo where is \sonic\bin\mcicda.sym     
if not exist \sonic\bin\mcipionr.drv     echo where is \sonic\bin\mcipionr.drv   
if not exist \sonic\bin\mcipionr.sym     echo where is \sonic\bin\mcipionr.sym   
if not exist \sonic\bin\mciseq.drv       echo where is \sonic\bin\mciseq.drv     
if not exist \sonic\bin\mciseq.sym       echo where is \sonic\bin\mciseq.sym     
if not exist \sonic\bin\mciwave.drv      echo where is \sonic\bin\mciwave.drv    
if not exist \sonic\bin\mciwave.sym      echo where is \sonic\bin\mciwave.sym    
if not exist \sonic\bin\midimap.drv      echo where is \sonic\bin\midimap.drv    
if not exist \sonic\bin\midimap.sym      echo where is \sonic\bin\midimap.sym    
if not exist \sonic\bin\midimap.cfg      echo where is \sonic\bin\midimap.cfg    
if not exist \sonic\bin\mmsound.drv      echo where is \sonic\bin\mmsound.drv    
if not exist \sonic\bin\mmsound.sym      echo where is \sonic\bin\mmsound.sym    
if not exist \sonic\bin\mmsystem.dll     echo where is \sonic\bin\mmsystem.dll   
if not exist \sonic\bin\mmsystem.sym     echo where is \sonic\bin\mmsystem.sym   
if not exist \sonic\bin\mmtask.sym       echo where is \sonic\bin\mmtask.sym     
if not exist \sonic\bin\mmtask.tsk       echo where is \sonic\bin\mmtask.tsk     
if not exist \sonic\bin\mplayer.exe      echo where is \sonic\bin\mplayer.exe    
if not exist \sonic\bin\mplayer.sym      echo where is \sonic\bin\mplayer.sym    
if not exist \sonic\bin\mpu401.drv       echo where is \sonic\bin\mpu401.drv     
if not exist \sonic\bin\mpu401.sym       echo where is \sonic\bin\mpu401.sym     
if not exist \sonic\bin\snd.cpl          echo where is \sonic\bin\snd.cpl                
if not exist \sonic\bin\snd.sym          echo where is \sonic\bin\snd.sym                
if not exist \sonic\bin\sndblst.drv      echo where is \sonic\bin\sndblst.drv    
if not exist \sonic\bin\sndblst.sym      echo where is \sonic\bin\sndblst.sym    
if not exist \sonic\bin\sndblst2.drv     echo where is \sonic\bin\sndblst2.drv   
if not exist \sonic\bin\sndblst2.sym     echo where is \sonic\bin\sndblst2.sym   
if not exist \sonic\bin\soundrec.exe     echo where is \sonic\bin\soundrec.exe   
if not exist \sonic\bin\soundrec.sym     echo where is \sonic\bin\soundrec.sym   
if not exist \sonic\bin\speaker.drv      echo where is \sonic\bin\speaker.drv    
if not exist \sonic\bin\speaker.sym      echo where is \sonic\bin\speaker.sym    
if not exist \sonic\bin\timer.drv        echo where is \sonic\bin\timer.drv      
if not exist \sonic\bin\timer.sym        echo where is \sonic\bin\timer.sym      
if not exist \sonic\bin\vadlibd.386      echo where is \sonic\bin\vadlibd.386    
if not exist \sonic\bin\vadlibd.sym      echo where is \sonic\bin\vadlibd.sym    
if not exist \sonic\bin\vsbd.386         echo where is \sonic\bin\vsbd.386       
if not exist \sonic\bin\vsbd.sym         echo where is \sonic\bin\vsbd.sym       
if not exist \sonic\bin\vtdapi.386       echo where is \sonic\bin\vtdapi.386     
if not exist \sonic\bin\vtdapi.sym       echo where is \sonic\bin\vtdapi.sym     
if not exist \sonic\inc\mmddk.h          echo where is \sonic\inc\mmddk.h                
if not exist \sonic\inc\mmddk.inc        echo where is \sonic\inc\mmddk.inc      
if not exist \sonic\inc\mmsystem.h       echo where is \sonic\inc\mmsystem.h     
if not exist \sonic\inc\mmsystem.inc     echo where is \sonic\inc\mmsystem.inc   
if not exist \sonic\inc\mmsysver.h       echo where is \sonic\inc\mmsysver.h     
if not exist \sonic\inc\vadlibd.inc      echo where is \sonic\inc\vadlibd.inc    
if not exist \sonic\inc\vsbd.inc         echo where is \sonic\inc\vsbd.inc       
if not exist \sonic\inc\vtdapi.inc       echo where is \sonic\inc\vtdapi.inc     
if not exist \sonic\lib\mmsystem.lib     echo where is \sonic\lib\mmsystem.lib   
					       
if not exist \sonic\bin\msadlib.drv        goto error
if not exist \sonic\bin\msadlib.sym        goto error
if not exist \sonic\bin\drivers.cpl      goto error
if not exist \sonic\bin\drivers.sym      goto error
if not exist \sonic\bin\mciseq.drv       goto error
if not exist \sonic\bin\mciseq.sym       goto error
if not exist \sonic\bin\mciwave.drv      goto error
if not exist \sonic\bin\mciwave.sym      goto error
if not exist \sonic\bin\midimap.drv      goto error
if not exist \sonic\bin\midimap.sym      goto error
if not exist \sonic\bin\midimap.cfg      goto error
if not exist \sonic\bin\mmsound.drv      goto error
if not exist \sonic\bin\mmsound.sym      goto error
if not exist \sonic\bin\mmsystem.dll     goto error
if not exist \sonic\bin\mmsystem.sym     goto error
if not exist \sonic\bin\mmtask.sym       goto error
if not exist \sonic\bin\mmtask.tsk       goto error
if not exist \sonic\bin\mplayer.exe      goto error
if not exist \sonic\bin\mplayer.sym      goto error
if not exist \sonic\bin\mpu401.drv       goto error
if not exist \sonic\bin\mpu401.sym       goto error
if not exist \sonic\bin\snd.cpl          goto error
if not exist \sonic\bin\snd.sym          goto error
if not exist \sonic\bin\sndblst.drv      goto error
if not exist \sonic\bin\sndblst.sym      goto error
if not exist \sonic\bin\sndblst2.drv     goto error
if not exist \sonic\bin\sndblst2.sym     goto error
if not exist \sonic\bin\soundrec.exe     goto error
if not exist \sonic\bin\soundrec.sym     goto error
if not exist \sonic\bin\speaker.drv      goto error
if not exist \sonic\bin\speaker.sym      goto error
if not exist \sonic\bin\timer.drv        goto error
if not exist \sonic\bin\timer.sym        goto error
if not exist \sonic\bin\vadlibd.386      goto error
if not exist \sonic\bin\vadlibd.sym      goto error
if not exist \sonic\bin\vsbd.386         goto error
if not exist \sonic\bin\vsbd.sym         goto error
if not exist \sonic\bin\vtdapi.386       goto error
if not exist \sonic\bin\vtdapi.sym       goto error
if not exist \sonic\inc\mmddk.h          goto error
if not exist \sonic\inc\mmddk.inc        goto error
if not exist \sonic\inc\mmsystem.h       goto error
if not exist \sonic\inc\mmsystem.inc     goto error
if not exist \sonic\inc\mmsysver.h       goto error
if not exist \sonic\inc\vadlibd.inc      goto error
if not exist \sonic\inc\vsbd.inc         goto error
if not exist \sonic\inc\vtdapi.inc       goto error
if not exist \sonic\lib\mmsystem.lib     goto error

echo ok.
goto exit

:error
   echo Check failed.
   pause

:exit
