/****************************************************************************

     Autodoc for DDK functions, messages, and data structures.

 ***************************************************************************/


/****************************************************************************

    wodMessage() messages

 ***************************************************************************/

/*****************************************************************************
 * @doc WAVE DDK
 * 
 * @api DWORD | wodMessage | This user-supplied function is the entry point 
 *   for a waveform output device driver.  
 * 
 * @parm WORD | wDeviceID | Specifies the ID of the target device.
 * 
 * @parm WORD | wMsg | Specifies the message being sent to the driver.
 * 
 * @parm DWORD | dwUser | For the <m WODM_OPEN> message, this parameter
 *   specifies a far pointer to a DWORD.  The driver should fill this 
 *   location with its instance data.  For any other messages, the instance
 *   data is returned to the driver.  Drivers supporting multiple clients
 *   can use this instance data to keep track of which client is associated 
 *   with the message.
 * 
 * @parm DWORD | dwParam1 | Specifies a message-dependent parameter.
 * 
 * @parm DWORD | dwParam2 | Specifies a message-dependent parameter.
 * 
 * @rdesc Unless specified otherwise under a specific message, the driver
 *   should return an MMSYERR_ or WAVERR_ error code.
 * 
 * @comm The driver should return MMSYSERR_NOTSUPPORTED if it does not
 *   support the specified message.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_GETNUMDEVS | This message is sent to a waveform output device
 *  driver to request the number of waveform output devices available.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc Returns the number of output devices the driver supports.
 * 
 * @comm Drivers can be structured in several ways.  The simplest 
 *  and most common drivers will use one physical device to support one 
 *  logical device.  Drivers can also support multiple 
 *  logical devices using a single physical device.  For 
 *  example, it can use a single DSP to support playback of both PCM and
 *  ADPCM data.  Such a driver would return a value of 2 for this message.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_GETDEVCAPS | This message is sent to a waveform output device 
 *  driver to request the capabilities of a specific waveform output device.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t WAVEOUTCAPS>
 *  data structure.  The driver fills this structure with the capabilities
 *  of the device.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t WAVEOUTCAPS> data
 *  structure in bytes.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *    @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 * 
 * @comm The driver should only write <p dwParam2> or less bytes to
 *   the location pointed to by <p dwParam1>.  If <p dwParam2> is 0, write 
 *   nothing and return MMSYSERR_NOERROR.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_OPEN | This message is sent to a waveform output device driver 
 *  to allocate a specified device for use by a client application.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t WAVEOPENDESC> 
 *  structure.  This structure contains additional information for the
 *  driver, such as the waveform data format, instance data from the client,
 *  and a callback for the client.
 * 
 * @parm DWORD | dwParam2 | Specifies option flags for opening the device.
 *   @flag WAVE_FORMAT_QUERY | If this flag is specified, the device driver
 *      determines if it supports the format specified by <p lpFormat> in
 *      the <t WAVEOPENDESC> structure, but does not actually open the device.
 *   @flag CALLBACK_WINDOW | If this flag is specified, <p dwCallback> in the
 *      <t WAVEOPENDESC> structure is assumed to be a window handle.
 *   @flag CALLBACK_FUNCTION | If this flag is specified, <p dwCallback> in 
 *      the <t WAVEOPENDESC> structure is assumed to be the address of 
 *      a callback function.
 *   @flag CALLBACK_TASK | If this flag is specified, <p dwCallback> in the
 *      <t WAVEOPENDESC> structure is assumed to be a handle to a task.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or 
 *       initialize.
 *     @flag MMSYSERR_ALLOCATED | The device is already allocated
 *       by the maximum number of clients the driver supports, or 
 *       the device cannot be opened because of system resource limitations
 *       other than memory.  
 *     @flag MMSYSERR_NOMEM | The device cannot be opened because
 *       of a failure allocating or locking memory.
 *     @flag WAVERR_BADFORMAT | The device cannot be opened 
 *       using the specified data format.
 *
 * @comm It is up to the driver to determine the number of clients allowed
 *   to use a particular device.  Once a device is opened for the
 *   maximum number of clients the driver supports, the driver should return 
 *   MMSYSERR_ALLOCATED for any additional open requests.
 *   If the open operation is successful,
 *   the driver should use the <f DriverCallback> function to send the client
 *   a <m WOM_OPEN> message.
 * 
 * @xref WODM_CLOSE WAVEOPENDESC
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_CLOSE | This message is sent to a waveform output device driver
 *  to deallocate a specified device.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load 
 *       or initialize.
 *     @flag WAVERR_STILLPLAYING | There are still buffers 
 *       in the queue.
 * 
 * @comm If there are output buffers that have been received with the
 *   <m WODM_WRITE> message and haven't been returned to the application,
 *   the close operation should fail.  If the close operation is successful,
 *   the driver should use the <f DriverCallback> function to send the client
 *   a <m WOM_CLOSE> message.
 *
 * @xref WODM_OPEN
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_PREPARE | This message is sent to a waveform output device driver
 *  to request the driver to prepare a data block for playback.  If data 
 *  blocks are accessed at interrupt time, they must be page locked to 
 *  ensure that the memory is not swapped out to disk.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to <t WAVEHDR> structure 
 *   identifying the data block.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t WAVEHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *    @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *    @flag MMSYSERR_NOTSUPPORTED | The driver does not support this message.
 * 
 * @comm  Driver support for this message is optional.  If a driver supports
 *    this message, then it must also support <m WODM_UNPREPARE>.
 *
 *    The default response for this message is to just 
 *    return MMSYSERR_NOTSUPPORTED.  In this case, MMSYSTEM will page lock 
 *    the memory for the driver.  If a driver requires other operations to
 *    prepare a data block for playback, it should set the WHDR_PREPARED bit
 *    in the <e WAVEHDR.dwFlags> field of the <t WAVEHDR> structure and
 *    return MMSYSERR_NOERROR.  In this case, MMSYSTEM assumes the driver
 *    has prepared the data block and does not page lock the memory.  
 *    If a data block has already been prepared, MMSYSERR_NOERROR should 
 *    be returned.
 *
 * @xref WODM_UNPREPARE
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_UNPREPARE | This message is sent to a waveform output device to
 *  clean up the preparation performed by the <m WODM_PREPARE> message.
 *  If a driver supports this message, then it must also support 
 *  <m WODM_PREPARE>.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to <t WAVEHDR> structure
 *   identifying the data block.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t WAVEHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag WAVERR_STILLPLAYING | The specified data block is still in the
 *       output queue.
 *
 * @comm   Driver support for this message is optional.  If a driver supports
 *    the <m WODM_PREPARE> message, then it must also support 
 *    <m WODM_UNPREPARE>.
 *
 *    The default response for this message is to do nothing but 
 *    return MMSYSERR_NOTSUPPORTED.  In this case, MMSYSTEM will clean
 *    up the preparation previously done on the memory block.  
 *    If a driver performs the preparation itself, it must clean up
 *    the preparation and reset the WHDR_PREPARED flag in the 
 *    <e WAVEHDR.dwFlags> field of the <t WAVEHDR> structure.  If a data 
 *    block has not been prepared, MMSYSERR_NOERROR should be returned.
 *
 * @xref WODM_PREPARE
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_WRITE | This message is sent to a waveform output device driver
 *  to write a waveform data block to the device.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t WAVEHDR> structure
 *  identifying the data block.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t WAVEHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag WAVERR_UNPREPARED | The data block has not been prepared.
 *
 * @comm  The driver should first check the WHDR_PREPARED bit in the
 *   <e WAVEHDR.dwFlags> field of the <t WAVEHDR> structure.  If the bit
 *   is not set, the driver should return WAVERR_UNPREPARED.
 *   The driver should clear the WHDR_DONE bit and set the WHDR_INQUEUE
 *   bit and place the data block in its play queue.  Then the driver 
 *   should return control to the client by returning MMSYSERR_NOERROR.
 *   Unless the device is paused with a <m WODM_PAUSE> message,
 *   playback should begin when the first data block is received.
 *
 *   Once the data block has been
 *   played, the driver should set the WHDR_DONE bit and clear the 
 *   WHDR_INQUEUE bit before notifying the client by using <f DriverCallback>
 *   to send a <m WOM_DONE> message.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_PAUSE | This message is sent to a waveform output device driver
 *  to pause playback of a waveform.  
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *
 * @comm If a waveform is currently playing, the driver should stop playing 
 *   without resetting its position.  If playback has not yet begun, the 
 *   driver should remember that it is in a paused state and delay 
 *   playback until it receives a <m WODM_RESTART> message.  Data blocks 
 *   received with the <m WODM_WRITE> message should be placed in the
 *   output queue.  If output
 *   is already paused, this message should have no effect, and 
 *   the driver should return MMSYSERR_NOERROR.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_RESTART | This message is sent to a waveform output device driver
 *  to continue playback of a waveform after playback has been paused with the
 *  <m WODM_PAUSE> message.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *
 * @comm If the output is not paused, this message should have no effect,
 *   and the driver should return MMSYSERR_NOERROR.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_RESET | This message is sent to a waveform output device driver
 *  to stop playback of a waveform and return all data blocks in the playback
 *  queue to the client.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 * 
 * @comm If the driver is playing or paused, it should stop and mark 
 *   all pending data blocks as done by setting the WHDR_DONE bit in the 
 *   <e WAVEHDR.dwFlags> field of the <t WAVEHDR> structure for each block.  
 *   The driver should then notify the client by using <f DriverCallback> 
 *   to send a <m WOM_DONE> message for each data block.  If playback
 *   was paused, the driver should take itself out of the paused state.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_GETPOS | This message is sent to a waveform output device driver
 *  to request the current playback position for a waveform.  The playback
 *  position is relative to the beginning of the waveform.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to an <t MMTIME> 
 *    structure.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t MMTIME> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *
 * @comm  The <e MMTIME.wType> field of the <t MMTIME>
 *   structure indicates the time format requested by the client.  If the 
 *   driver cannot support the requested format, it should
 *   return the position in a format that it does support, and change the
 *   <e MMTIME.wType> field accordingly.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_GETPITCH | This message is sent to a waveform output device 
 *  driver to request the current pitch rate setting for a device.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a DWORD location.  
 *   The driver fills this location with the current pitch rate setting.
 *   The rate is specified as a fixed-point value. The high-order word 
 *   of the DWORD contains the signed integer part of the number, 
 *   and the low-order word contains the fractional part. The fraction is 
 *   expressed as a WORD in which a value of 0x8000 represents one half, 
 *   and 0x4000 represents one quarter. For example, the value 0x00010000
 *   specifies a multiplier of 1.0 (no pitch change), and a value of
 *   0x000F8000 specifies a multiplier of 15.5.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | The driver does not support changes
 *       to the pitch rate.
 *
 * @comm Drivers do not have to support pitch rate changes.  However, if
 *  a driver supports changes to the pitch rate with the <m WODM_SETPITCH>
 *  message, it must support queries with the <m WODM_GETPITCH> message.
 * 
 * @xref WODM_SETPITCH
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_SETPITCH | This message is sent to a waveform output device 
 *  driver to set the pitch rate for a device.
 * 
 * @parm DWORD | dwParam1 | Specifies the new pitch rate setting.
 *   The rate is specified as a fixed-point value. The high-order word 
 *   of the DWORD contains the signed integer part of the number, 
 *   and the low-order word contains the fractional part. The fraction is 
 *   expressed as a WORD in which a value of 0x8000 represents one half, 
 *   and 0x4000 represents one quarter. For example, the value 0x00010000
 *   specifies a multiplier of 1.0 (no pitch change), and a value of
 *   0x000F8000 specifies a multiplier of 15.5.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | The driver does not support changes
 *       to the pitch rate.
 * 
 * @comm  Driver support for pitch rate changes is optional.  When a driver 
 *   receives a <m WODM_GETDEVCAPS> message, it should indicate support for 
 *   pitch rate changes by setting or clearing the WAVECAPS_PITCH bit in the 
 *   <e WAVEOUTCAPS.dwSupport> field of the <t WAVEOUTCAPS> data structure.
 *   If a driver supports the <m WODM_SETPITCH> message, then it must
 *   also support <m WODM_GETPITCH>.
 *
 *   Changes to the pitch rate alter the pitch of a waveform 
 *   during playback and are usually performed by the waveform output 
 *   hardware.  If the hardware does not support this feature, the driver can
 *   choose to implement playback rate changes instead.
 *
 * @xref WODM_GETPITCH WODM_SETPLAYBACKRATE
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_GETVOLUME | This message is sent to a waveform output device
 *  driver to request the current volume level setting for a device.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a DWORD location.  The
 *   driver fills this location with the current volume level setting.  
 *   The high-order word contains the left channel setting and the low-order
 *   word contains the right channel setting.  A value of 0 is silence, and
 *   a value of 0xFFFF is full volume.  If the driver does not support both
 *   left and right channel volume changes, it returns the volume in the
 *   low-order word.
 *
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | The driver does not support changes
 *       to volume level.
 * 
 * @comm Drivers do not have to support volume level changes.  However, if
 *  a driver supports changes to the volume level with the <m WODM_SETVOLUME>
 *  message, it must support queries with the <m WODM_GETVOLUME> message.
 * 
 * @xref WODM_SETVOLUME
 ***************************************************************************/
 
/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_SETVOLUME | This message is sent to a waveform output device
 *  driver to set the volume for a device.
 * 
 * @parm DWORD | dwParam1 | Specifies the new volume level.
 *   The high-order word contains the left channel setting and the low-order
 *   word contains the right channel setting.  A value of 0 is silence, and
 *   a value of 0xFFFF is full volume.  If the driver does not support both
 *   left and right channel volume changes, it uses the volume specified 
 *   in the low-order word.  The driver will probably not support the full
 *   16 bits of volume control and should truncate the lower bits if
 *   necessary.  However, the original value requested with <m WODM_SETVOLUME>
 *   should be returned with <m WODM_GETVOLUME>.
 *
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | The driver does not support changes to
 *       volume level.
 * 
 * @comm  Driver support for volume level changes is optional.  When a driver 
 *   receives a <m WODM_GETDEVCAPS> message, it should indicate support for 
 *   volume level changes by setting or clearing the WAVECAPS_VOLUME and
 *   WAVECAPS_LRVOLUME bits in the <e WAVEOUTCAPS.dwSupport> field of 
 *   the <t WAVEOUTCAPS> data structure.
 *   If a driver supports the <m WODM_SETVOLUME> message, then it must
 *   also support <m WODM_GETVOLUME>.
 *
 * @xref WODM_GETVOLUME
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_GETPLAYBACKRATE | This message is sent to a waveform output 
 *  device driver to request the current playback rate setting for a device.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a DWORD location.  
 *   The driver fills this location with the current playback rate setting.
 *   The rate is specified as a fixed-point value. The high-order word 
 *   of the DWORD contains the signed integer part of the number, 
 *   and the low-order word contains the fractional part. The fraction is 
 *   expressed as a WORD in which a value of 0x8000 represents one half, 
 *   and 0x4000 represents one quarter. For example, the value 0x00010000
 *   specifies a multiplier of 1.0 (no playback rate change), and a value of
 *   0x000F8000 specifies a multiplier of 15.5.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | The driver does not support changes
 *       to the pitch rate.
 *
 * @comm Driver support for playback rate changes is optional.  However, if
 *  a driver supports changes to the playback rate with the 
 *  <m WODM_SETPLAYBACKRATE> message, it must support queries with the 
 *  <m WODM_GETPLAYBACKRATE> message.
 * 
 * @xref WODM_SETPLAYBACKRATE
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_SETPLAYBACKRATE | This message is sent to a waveform output 
 *  device driver to set the playback rate for a device.
 * 
 * @parm DWORD | dwParam1 | Specifies the new playback rate setting.
 *   The rate is specified as a fixed-point value. The high-order word 
 *   of the DWORD contains the signed integer part of the number, 
 *   and the low-order word contains the fractional part. The fraction is 
 *   expressed as a WORD in which a value of 0x8000 represents one half, 
 *   and 0x4000 represents one quarter. For example, the value 0x00010000
 *   specifies a multiplier of 1.0 (no playback rate change), and a value of
 *   0x000F8000 specifies a multiplier of 15.5.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | The driver does not support changes
 *       to the playback rate.
 * 
 * @comm  Driver support for playback rate changes is optional.  When a driver
 *   receives a <m WODM_GETDEVCAPS> message, it should indicate support for 
 *   playback rate changes by setting or clearing the WAVECAPS_PLAYBACKRATE
 *   bit in the <e WAVEOUTCAPS.dwSupport> field of 
 *   the <t WAVEOUTCAPS> data structure.
 *   If a driver supports the <m WODM_SETPLAYBACKRATE> message, then it must
 *   also support <m WODM_GETPLAYBACKRATE>.
 *
 *   Changes to the playback rate alter the pitch of a waveform 
 *   during playback and are usually implemented by the driver by skipping
 *   or repeating samples.  For example, if the playback rate was 2.0, the 
 *   driver would play every second sample, at the original playback rate.
 *
 * @xref WODM_GETPLAYBACKRATE WODM_SETPITCH
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WODM_BREAKLOOP | This message is sent to a waveform output device to
 *  break a playback loop.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *  
 * @comm Waveform looping is controlled by the <e WAVEHDR.dwLoops> and 
 *   <e WAVEHDR.dwFlags> fields in the <t WAVEHDR> structures passed 
 *   to the driver
 *   with the <m WODM_WRITE> message.  The WHDR_BEGINLOOP and WHDR_ENDLOOP
 *   flags in the <e WAVEHDR.dwFlags> field specify the beginning and 
 *   ending data blocks for looping.  The <e WAVEHDR.dwLoops> field in 
 *   the <t WAVEHDR> structure for the first block in the loop specifies 
 *   the number of loops.
 *
 *   Calling this function when nothing is playing 
 *   or looping should have no effect and the driver should return 
 *   MMSYSERR_NOERROR.
 ***************************************************************************/

/****************************************************************************

    widMessage() messages

 ***************************************************************************/

/*****************************************************************************
 * @doc WAVE DDK
 * 
 * @api DWORD | widMessage | This user-supplied function is the entry point 
 *   for a waveform input device driver.  
 * 
 * @parm WORD | wDeviceID | Specifies the ID of the target device.
 * 
 * @parm WORD | wMsg | Specifies the message being sent to the driver.
 * 
 * @parm DWORD | dwUser | For the <m WIDM_OPEN> message, this parameter
 *   specifies a far pointer to a DWORD.  The driver should fill this 
 *   location with its instance data.  For any other messages, the instance
 *   data is returned to the driver.  Drivers supporting multiple clients
 *   can use this instance data to keep track of which client is associated 
 *   with the message.
 * 
 * @parm DWORD | dwParam1 | Specifies a message-dependent parameter.
 * 
 * @parm DWORD | dwParam2 | Specifies a message-dependent parameter.
 * 
 * @rdesc Unless specified otherwise under a specific message, the driver
 *   should return an MMSYERR_ or WAVERR_ error code.
 * 
 * @comm The driver should return MMSYSERR_NOTSUPPORTED if it does not
 *   support the specified message.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WIDM_GETNUMDEVS | This message is sent to a waveform input device
 *   driver to request the number of waveform input devices available.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc Returns the number of input devices the driver supports.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WIDM_GETDEVCAPS | This message is sent to a waveform input device 
 *  driver to request the capabilities of a specific waveform input device.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t WAVEINCAPS>
 *  data structure.  The driver fills this structure with the capabilities
 *  of the device.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t WAVEINCAPS> data
 *  structure in bytes.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *    @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 * 
 * @comm The driver should only write <p dwParam2> or less bytes to
 *   the location pointed to by <p dwParam1>.  If <p dwParam2> is 0, write 
 *   nothing and return MMSYSERR_NOERROR.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WIDM_OPEN | This message is sent to a waveform input device driver 
 *  to allocate a specified device for use by a client application.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t WAVEOPENDESC> 
 *  structure.  This structure contains additional information for the
 *  driver such as the waveform data format, instance data from the client,
 *  and a callback for the client.
 * 
 * @parm DWORD | dwParam2 | Specifies option flags for opening the device.
 *   @flag WAVE_FORMAT_QUERY | If this flag is specified, the device driver
 *      determines if it supports the format specified by <p lpFormat> in
 *      the <t WAVEOPENDESC> structure, but does not actually open the device.
 *   @flag CALLBACK_WINDOW | If this flag is specified, <p dwCallback> in the
 *      <t WAVEOPENDESC> structure is assumed to be a window handle.
 *   @flag CALLBACK_FUNCTION | If this flag is specified, <p dwCallback> in 
 *      the <t WAVEOPENDESC> structure is assumed to be the address of 
 *      a callback function.
 *   @flag CALLBACK_TASK | If this flag is specified, <p dwCallback> in the
 *      <t WAVEOPENDESC> structure is assumed to be a handle to a task.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or 
 *       initialize.
 *     @flag MMSYSERR_ALLOCATED | The device is already allocated
 *       by the maximum number of clients the driver supports, or 
 *       the device cannot be opened because of system resource limitations
 *       other than memory.  
 *     @flag MMSYSERR_NOMEM | The device cannot be opened because
 *       of a failure allocating or locking memory.
 *     @flag WAVERR_BADFORMAT | The device cannot be opened 
 *       using the specified data format.
 *
 * @comm It is up to the driver to determine the number of clients allowed
 *   to use a particular device.  Once a device is opened for the
 *   maximum number of clients the driver supports, the driver should return 
 *   MMSYSERR_ALLOCATED for any additional open requests.
 *   If the open operation is successful,
 *   the driver should use the <f DriverCallback > function to send the client
 *   a <m WIM_OPEN> message.
 *
 * @xref WIDM_CLOSE WAVEOPENDESC
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WIDM_CLOSE | This message is sent to a waveform input device driver
 *  to deallocate a specified device.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load 
 *       or initialize.
 *     @flag WAVERR_STILLPLAYING | There are still buffers 
 *       in the queue.
 * 
 * @comm If there are input buffers that haven't been returned to 
 *   the application, the close operation should fail.  If the close 
 *   operation is successful, the driver should use the <f DriverCallback> 
 *   function to send the client a <m WIM_CLOSE> message.
 *
 * @xref WIDM_OPEN
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WIDM_PREPARE | This message is sent to a waveform input device driver
 *  to request the driver to prepare a data block for input.  If data 
 *  blocks are accessed at interrupt time, they must be page locked to 
 *  ensure that the memory is not swapped out to disk.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to <t WAVEHDR> structure 
 *   identifying the data block.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t WAVEHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *    @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *    @flag MMSYSERR_NOTSUPPORTED | The driver does not support this message.
 * 
 * @comm  Driver support for this message is optional.  If a driver supports
 *    this message, then it must also support <m WIDM_UNPREPARE>.
 *
 *    The default response for this message is to do nothing but 
 *    return MMSYSERR_NOTSUPPORTED.  In this case, MMSYSTEM will page lock 
 *    the memory for the driver.  If a driver requires other operations to
 *    prepare a data block for playback, it should set the WHDR_PREPARED bit
 *    in the <e WAVEHDR.dwFlags> field of the <t WAVEHDR> structure and
 *    return MMSYSERR_NOERROR.  In this case, MMSYSTEM assumes the driver
 *    has prepared the data block and does not page lock the memory.  
 *    If a data block has already been prepared, MMSYSERR_NOERROR should 
 *    be returned.
 *
 * @xref WIDM_UNPREPARE
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WIDM_UNPREPARE | This message is sent to a waveform input device to
 *  clean up the preparation performed by the <m WIDM_PREPARE> message.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to <t WAVEHDR> structure
 *   identifying the data block.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t WAVEHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag WAVERR_STILLPLAYING | The specified data block is still in the
 *       input queue.
 *
 * @comm   Driver support for this message is optional.  If a driver supports
 *    the <m WIDM_PREPARE> message, then it must also support 
 *    <m WIDM_UNPREPARE>.
 *
 *    The default response for this message is to do nothing but 
 *    return MMSYSERR_NOTSUPPORTED.  In this case, MMSYSTEM will clean
 *    up the preparation previously done on the memory block.  
 *    If a driver performs the preparation itself, it must clean up
 *    the preparation and reset the WHDR_PREPARED flag in the 
 *    <e WAVEHDR.dwFlags> field of the <t WAVEHDR> structure.  If a data 
 *    block has not been prepared, MMSYSERR_NOERROR should be returned.
 *
 * @xref WIDM_PREPARE
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WIDM_ADDBUFFER | This message is sent to a waveform input device
 *   driver to add a buffer to the input queue.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t WAVEHDR> data
 *   structure identifying the buffer.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t WAVEHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag WAVERR_UNPREPARED | The specified data buffer has not been 
 *       prepared for input.
 *
 * @comm  The driver should first check the WHDR_PREPARED bit in the
 *   <e WAVEHDR.dwFlags> field of the <t WAVEHDR> structure.  If the bit
 *   is not set, the driver should return WAVERR_UNPREPARED.
 *   The driver should clear the WHDR_DONE bit and set the WHDR_INQUEUE
 *   bit in the header structure, and place the data block in its play queue.
 *   Then the driver should return control to the client by returning 
 *   MMSYSERR_NOERROR.  Input to the buffer should occur as an 
 *   interrupt-driven process.
 *
 *   Recording begins when the driver receives a <m WIDM_START> message.
 *   Once the data block has been filled with data, the driver should 
 *   set the WHDR_DONE bit and clear the WHDR_INQUEUE bit before notifying 
 *   the client by using <f DriverCallback> to send a <m WIM_DATA> message.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WIDM_START | This message is sent to a waveform input device driver
 *  to begin waveform recording.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *  
 * @comm Buffers are returned to the client either when full or when a
 *   <m WIDM_RESET> message is received. The driver should place the actual
 *   length of data in the <e WAVEHDR.dwBytesRecorded> field in the header.  
 *   If input is already started, just return MMSYSERR_NOERROR.
 *
 * @xref WIDM_STOP
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WIDM_STOP | This message is sent to a waveform input device driver to
 *   stop waveform recording.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *  
 * @comm If the current buffer is partially full, it should be marked as done
 *   and returned to the client.  Any empty buffers in the
 *   queue should remain there.  Calling this function when input is not
 *   started should have no effect and MMSYSERR_NOERROR should be returned.
 *
 * @xref WIDM_START WIDM_RESET
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WIDM_RESET | This message is sent to waveform input device drivers
 *   to stop waveform recording and return all buffers in the input queue to
 *   the client.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *
 * @comm The driver should stop recording even if in the paused state.
 *   It should set the WHDR_DONE bit and clear the WHDR_INQUEUE bit in
 *   the <e WAVEHDR.dwFlags> field of the <t WAVEHDR> structure for
 *   each buffer in the input queue.  
 *   It should also be sure the <e WAVEHDR.dwBytesRecorded> 
 *   field contains the number of bytes recorded for each buffer.
 *   The driver should then notify the client by using 
 *   <f DriverCallback> to send a <m WOM_DONE> message for each buffer.
 *
 * @xref WIDM_STOP
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE
 * 
 * @msg WIDM_GETPOS | This message is sent to a waveform input device driver
 *  to request the current input position for a waveform.  The input position
 *  is relative to the first recorded sample of the waveform.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to an <t MMTIME> 
 *    structure.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t MMTIME> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *
 * @comm  The <e MMTIME.wType> field of the <t MMTIME>
 *   structure indicates the time format requested by the client.  If the 
 *   driver cannot support the requested format, it should
 *   return the position in a format that it does support, and change the
 *   <e MMTIME.wType> field accordingly.
 ***************************************************************************/

/*****************************************************************************

    waveform support structures

 ***************************************************************************/

/*****************************************************************************
 * @doc DDK WAVE STRUCTURE
 * 
 * @types WAVEOPENDESC | This structure contains information needed by 
 *   a waveform input or waveform output device driver when devices
 *   are opened with a <m WODM_OPEN> or <m WIDM_OPEN> message.
 * 
 * @field HANDLE | hWave | Specifies the client's handle to the device, 
 *   assigned by MMSYSTEM.  Use this handle when notifying the client with
 *   the <f DriverCallback> function.
 * 
 * @field LPWAVEFORMAT | lpFormat | Specifies a far pointer to a 
 *   <t WAVEFORMAT> structure, indicating the waveform data format requested 
 *   by the client.
 * 
 * @field DWORD | dwCallback | Specifies either the address of a callback 
 *   function, a window handle, or a task handle,
 *   depending on the flags specified in the <p dwParam2> parameter of the
 *   <m WODM_OPEN> or <m WIDM_OPEN> message.  If this field contains a handle
 *   it is contained in the low-order word.  The driver uses this information
 *   to notify the client using the <f DriverCallback> function.
 *   
 * @field DWORD | dwInstance | Specifies a DWORD of instance information for
 *   the client.  This instance information is returned to the client whenever
 *   the driver notifies the client using the <f DriverCallback> function.
 * 
 * @tagname waveopendesc_tag
 * 
 * @othertype WAVEOPENDESC FAR * | LPWAVEOPENDESC | Far pointer to a
 *   <t WAVEOPENDESC> structure.
 *
 * @xref WODM_OPEN WIDM_OPEN
 ****************************************************************************/

/****************************************************************************

    modMessage() messages

 ***************************************************************************/

/*****************************************************************************
 * @doc MIDI DDK
 * 
 * @api DWORD | modMessage | This user-supplied function is the entry point 
 *   for a MIDI output device driver.  
 * 
 * @parm WORD | wDeviceID | Specifies the ID of the target device.
 * 
 * @parm WORD | wMsg | Specifies the message being sent to the driver.
 * 
 * @parm DWORD | dwUser | For the <m MODM_OPEN> message, this parameter
 *   specifies a far pointer to a DWORD.  The driver should fill this 
 *   location with its instance data.  For any other messages, the instance
 *   data is returned to the driver.  Drivers supporting multiple clients
 *   can use this instance data to keep track of which client is associated 
 *   with the message.
 * 
 * @parm DWORD | dwParam1 | Specifies a message-dependent parameter.
 * 
 * @parm DWORD | dwParam2 | Specifies a message-dependent parameter.
 * 
 * @rdesc Unless specified otherwise under a specific message, the driver
 *   should return an MMSYERR_ or MIDIERR_ error code.
 * 
 * @comm The driver should return MMSYSERR_NOTSUPPORTED if it does not
 *   support the specified message.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_GETNUMDEVS | This message is sent to a MIDI output device driver
 *   to request the number of MIDI output devices available.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc Returns the number of output devices the driver supports.
 * 
 * @comm Drivers can be structured in several ways.  The simplest 
 *   and most common drivers will use one physical device to support one 
 *   logical device.  Drivers can also support multiple logical devices
 *   using a single physical device.  For example, it can use a single
 *   DSP to support two different types of internal synthesizers.  Such
 *   a driver would return a value of 2 for this message.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_GETDEVCAPS | This message is sent to a MIDI output driver to
 *  request the capabilities of a specific MIDI output device.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t MIDIOUTCAPS>
 *   data structure.  The driver fills this structure with the capabilities
 *   of the device.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t MIDIOUTCAPS>
 *   structure in bytes.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *   
 * @comm The driver should only write <p dwParam2> or less bytes to
 *   the location pointed to by <p dwParam1>.  If <p dwParam2> is 0, write 
 *   nothing and return MMSYSERR_NOERROR.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_OPEN | This message is sent to a MIDI output driver to 
 *   allocate a specified device for use by a client application.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t MIDIOPENDESC> 
 *  structure.  This structure contains additional information for the
 *  driver such as instance data from the client and a callback for 
 *  the client.
 * 
 * @parm DWORD | dwParam2 | Specifies option flags for opening the device.
 *   @flag CALLBACK_WINDOW | If this flag is specified, <p dwCallback> in the
 *      <t MIDIOPENDESC> structure is assumed to be a window handle.
 *   @flag CALLBACK_FUNCTION | If this flag is specified, <p dwCallback> in 
 *      the <t MIDIOPENDESC> structure is assumed to be the address of 
 *      a callback function.
 *   @flag CALLBACK_TASK | If this flag is specified, <p dwCallback> in the
 *      <t MIDIOPENDESC> structure is assumed to be a handle to a task.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or 
 *       initialize.
 *     @flag MMSYSERR_ALLOCATED | The device is already allocated
 *       by the maximum number of clients the driver supports or 
 *       the device cannot be opened because of system resource limitations
 *       other than memory.  
 *     @flag MMSYSERR_NOMEM | The device cannot be opened because
 *       of a failure allocating or locking memory.
 *
 * @comm It is up to the driver to determine the number of clients allowed
 *   to use a particular device.  Once a device is opened for the
 *   maximum number of clients the driver supports, the driver should return 
 *   MMSYSERR_ALLOCATED for any additional open requests.
 *   If the open operation is successful,
 *   the driver should use the <f DriverCallback> function to send the client
 *   a <m MOM_OPEN> message.
 * 
 * @xref MODM_CLOSE MIDIOPENDESC
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_CLOSE | This message is sent to a MIDI output device driver to
 *  deallocate a specified device.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MIDIERR_STILLPLAYING | There are still buffers in the queue.
 * 
 * @comm If there are output buffers that have been received with the
 *   <m MODM_LONGDATA> message and haven't been returned to the application,
 *   the close operation should fail.  If the close operation is successful,
 *   the driver should use the <f DriverCallback> function to send the client
 *   a <m MOM_CLOSE> message.
 *
 * @xref MODM_OPEN
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_PREPARE | This message is sent to a MIDI output device driver
 *  to request the driver to prepare a system-exclusive data block for 
 *  output.  If data 
 *  blocks are accessed at interrupt time, they must be page locked to 
 *  ensure that the memory is not swapped out to disk.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to <t MIDIHDR> structure 
 *   identifying the data block.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t MIDIHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *    @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *    @flag MMSYSERR_NOTSUPPORTED | The driver does not support this message.
 * 
 * @comm  Driver support for this message is optional.  If a driver supports
 *    this message, then it must also support <m MODM_UNPREPARE>.
 *
 *    The default response for this message is to do nothing but 
 *    return MMSYSERR_NOTSUPPORTED.  In this case, MMSYSTEM will page lock 
 *    the memory for the driver.  If a driver requires other operations to
 *    prepare a data block for output, it should set the MHDR_PREPARED bit
 *    in the <e MIDIHDR.dwFlags> field of the <t MIDIHDR> structure and
 *    return MMSYSERR_NOERROR.  In this case, MMSYSTEM assumes the driver
 *    has prepared the data block and does not page lock the memory.  
 *    If a data block has already been prepared, MMSYSERR_NOERROR should 
 *    be returned.
 *
 * @xref MODM_UNPREPARE
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_UNPREPARE | This message is sent to a MIDI output device to
 *  clean up the preparation performed by the <m MODM_PREPARE> message.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to <t MIDIHDR> structure
 *   identifying the data block.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t MIDIHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MIDIERR_STILLPLAYING | The specified data block is still in the
 *       output queue.
 *
 * @comm   Driver support for this message is optional.  If a driver supports
 *    the <m MODM_PREPARE> message, then it must also support 
 *    <m MODM_UNPREPARE>.
 *
 *    The default response for this message is to do nothing but 
 *    return MMSYSERR_NOTSUPPORTED.  In this case, MMSYSTEM will clean
 *    up the preparation previously done on the memory block.  
 *    If a driver performs the preparation itself, it must clean up
 *    the preparation and reset the MHDR_PREPARED flag in the 
 *    <e MIDIHDR.dwFlags> field of the <t MIDIHDR> structure.  If a data 
 *    block has not been prepared, MMSYSERR_NOERROR should be returned.
 *
 * @xref MODM_PREPARE
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_DATA | This message is sent to a MIDI output device driver
 *   to output a single MIDI event.
 * 
 * @parm DWORD | dwParam1 | Specifies the MIDI event.  The low-order byte
 *   is the first byte of the event (the MIDI status byte).
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MIDIERR_NOTREADY | The MIDI hardware is busy with other data.
 *
 * @comm This message is used to output all MIDI events, except 
 *   system-exclusive events.  System-exclusive events are output with the 
 *   <m MODM_LONGDATA> message.  MIDI events output with <m MODM_DATA>
 *   can be either one, two, or three bytes long.  The
 *   driver must parse the event to determine how many bytes to output.
 *   Unused bytes are not guaranteed to be zero.
 *
 *   The driver can choose not to return until the message has been sent
 *   to the output device, or the driver can return immediately and
 *   output the MIDI data in the background.
 *
 * @xref MODM_LONGDATA
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_LONGDATA | The message data is sent to a MIDI output device
 *   driver to output a system-exclusive data block.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to <t MIDIHDR> data
 *   structure identifying the data block.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t MIDIHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MIDIERR_UNPREPARED | The data block has not been prepared.
 *     @flag MIDIERR_NOTREADY | The hardware is busy with other data.
 *
 * @comm  The driver should first check the MHDR_PREPARED bit in the
 *   <e MIDIHDR.dwFlags> field of the <t MIDIHDR> structure.  If the bit
 *   is not set, the driver should return MIDIERR_UNPREPARED.
 *   The driver should clear the MHDR_DONE bit and set the MHDR_INQUEUE
 *   bit and place the data block in its output queue.  Then the driver 
 *   should return control to the client by returning MMSYSERR_NOERROR.
 *
 *   Once the data block has been
 *   output, the driver should set the MHDR_DONE bit and clear the 
 *   MHDR_INQUEUE bit before notifying the client by using <f DriverCallback>
 *   to send a <m MOM_DONE> message.
 *
 *   The driver can choose not to return until the message has been sent
 *   to the output device, or the driver can return immediately and
 *   output the MIDI data in the background.
 *
 * @xref MODM_DATA
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_RESET | This message is sent to a MIDI output device driver 
 *   to stop output from the output queue and to turn off any notes
 *   that can be playing.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *  
 * @comm If the driver's output queue is not empty, it should stop and mark 
 *   all pending data blocks as done by setting the MHDR_DONE bit in the 
 *   <e MIDIHDR.dwFlags> field of the <t MIDIHDR> structure for each block.  
 *   The driver should then notify the client by using <f DriverCallback> 
 *   to send a <m MOM_DONE> message for each data block.
 *
 *   If the device is an output port, the driver should send a MIDI note off 
 *   event for all 128 notes for all 16 channels.  In addition, the driver 
 *   should send a damper pedal off event (controller 0x40) for each channel.
 *   If the device is an internal synthesizer, the driver should turn off
 *   any notes playing.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_GETVOLUME | This message is sent to a MIDI output device
 *  driver to request the current volume level setting for a device.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a DWORD location.  The
 *   driver fills this location with the current volume level setting.  
 *   The high-order word contains the left channel setting and the low-order
 *   word contains the right channel setting.  A value of 0 is silence, and
 *   a value of 0xFFFF is full volume.  If the driver does not support both
 *   left and right channel volume changes, it returns the volume in the
 *   low-order word.
 *
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | The driver does not support changes
 *       to volume level.
 * 
 * @comm  Only drivers for internal synthesizer devices can support volume
 *  level changes.  Drivers for MIDI output ports should return a 
 *  MMSYSERR_NOTSUPPORTED error for this message.
 *  Support for volume level changes by internal synthesizer devices
 *  is optional.  However, if
 *  a driver supports changes to the volume level with the <m MODM_SETVOLUME>
 *  message, it must support queries with the <m MODM_GETVOLUME> message.
 * 
 * @xref MODM_SETVOLUME
 ***************************************************************************/
 
/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_SETVOLUME | This message is sent to a MIDI output device
 *  driver to set the volume for a device.
 * 
 * @parm DWORD | dwParam1 | Specifies the new volume level.
 *   The high-order word contains the left channel setting and the low-order
 *   word contains the right channel setting.  A value of 0 is silence, and
 *   a value of 0xFFFF is full volume.  If the driver does not support both
 *   left and right channel volume changes, it uses the volume specified 
 *   in the low-order word.  The driver will probably not support the full
 *   16 bits of volume control and should truncate the lower bits if
 *   necessary.  However, the original value requested with <m MODM_SETVOLUME>
 *   should be returned with <m MODM_GETVOLUME>.
 *
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | The driver does not support changes to
 *       volume level.
 * 
 * @comm  Only drivers for internal synthesizer devices can support volume
 *   level changes.  Drivers for MIDI output ports should return a 
 *   MMSYSERR_NOTSUPPORTED error for this message.  Support for volume level 
 *   changes is optional for internal synthesizer devices.  When a driver 
 *   receives a <m MODM_GETDEVCAPS> message, it should indicate support for 
 *   volume level changes by setting or clearing the MIDICAPS_VOLUME and
 *   MIDICAPS_LRVOLUME bits in the <e MIDIOUTCAPS.dwSupport> field of 
 *   the <t MIDIOUTCAPS> data structure.
 *   If a driver supports the <m MODM_SETVOLUME> message, then it must
 *   also support <m MODM_GETVOLUME>.
 *
 * @xref MODM_GETVOLUME
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_CACHEPATCHES | This message is sent to a MIDI output driver to
 *   request that it cache or uncache the specified patches.  This allows
 *   internal synthesizer drivers to load the patches needed by a client
 *   application.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t PATCHARRAY>
 *   array indicating which patches should be cached or uncached.
 *
 * @parm DWORD | dwParam2 | The high-order word specifies which bank of
 *   patches the array is referring to.  The low-order word specifies
 *   whether the patches should be cached or uncached according to one
 *   of the following flags:
 *     @flag MIDI_CACHE_ALL | All patches specified in the array should be
 *        cached.  If the synthesizer cannot cache all the patches, it should
 *        cache none at all, clear the <t PATCHARRAY> and return MMSYSERR_NOMEM.
 *     @flag MIDI_CACHE_BESTFIT | If the driver can cache all of the patches
 *        specified in the array, it should do so.  Otherwise, it should cache
 *        as many as it can (selection of which patches to cache is at the
 *        discretion of the driver), alter the <t PATCHARRAY> to reflect
 *        what it has actually cached, and return MMSYSERR_NOMEM.
 *     @flag MIDI_CACHE_QUERY | The <t PATCHARRAY> should be changed to 
 *        reflect which patches the driver actually has cached.
 *     @flag MIDI_UNCACHE | Patches specified in the array should be uncached
 *        and the <t PATCHARRAY> should be cleared.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | Function isn't supported.
 * 
 * @comm  Only drivers for internal synthesizer devices can support patch
 *   caching.  Drivers for MIDI output ports should return a 
 *   MMSYSERR_NOTSUPPORTED error for this message.  Support for patch
 *   caching is optional for internal synthesizer devices.  When a driver 
 *   receives a <m MODM_GETDEVCAPS> message, it should indicate support for 
 *   patch caching by setting or clearing the MIDICAPS_CACHE bit in the
 *   <e MIDIOUTCAPS.dwSupport> field of the <t MIDIOUTCAPS> data structure.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MODM_CACHEDRUMPATCHES | This message is sent to a MIDI output driver to
 *   request that it cache or uncache the specified drum keys.  This allows
 *   internal synthesizer drivers to load the patches needed by a client
 *   application.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t KEYARRAY>
 *   array indicating which patches should be cached or uncached.
 *
 * @parm DWORD | dwParam2 | The high-order word specifies which bank of
 *   patches the array is referring to.  The low-order word specifies
 *   whether the patches should be cached or uncached according to one
 *   of the following flags:
 *     @flag MIDI_CACHE_ALL | All patches specified in the array should be
 *        cached.  If the synthesizer cannot cache all the patches, it should
 *        cache none at all, clear the <t KEYARRAY> and return MMSYSERR_NOMEM.
 *     @flag MIDI_CACHE_BESTFIT | If the driver can cache all of the patches
 *        specified in the array, it should do so.  Otherwise, it should cache
 *        as many as it can (selection of which patches to cache is at the
 *        discretion of the driver), alter the <t KEYARRAY> to reflect
 *        what it has actually cached, and return MMSYSERR_NOMEM.
 *     @flag MIDI_CACHE_QUERY | The <t KEYARRAY> should be changed to 
 *        reflect which patches the driver actually has cached.
 *     @flag MIDI_UNCACHE | Patches specified in the array should be uncached
 *        and the <t KEYARRAY> should be cleared.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | Function isn't supported.
 * 
 * @comm  Only drivers for internal synthesizer devices can support patch
 *   caching.  Drivers for MIDI output ports should return a 
 *   MMSYSERR_NOTSUPPORTED error for this message.  Support for patch
 *   caching is optional for internal synthesizer devices.  When a driver 
 *   receives a <m MODM_GETDEVCAPS> message, it should indicate support for 
 *   patch caching by setting or clearing the MIDICAPS_CACHE bit in the
 *   <e MIDIOUTCAPS.dwSupport> field of the <t MIDIOUTCAPS> data structure.
 ***************************************************************************/

/****************************************************************************

    midMessage() messages

 ***************************************************************************/

/*****************************************************************************
 * @doc MIDI DDK
 * 
 * @api DWORD | midMessage | This user-supplied function is the entry point 
 *   for a MIDI input device driver.  
 * 
 * @parm WORD | wDeviceID | Specifies the ID of the target device.
 * 
 * @parm WORD | wMsg | Specifies the message being sent to the driver.
 * 
 * @parm DWORD | dwUser | For the <m MIDM_OPEN> message, this parameter
 *   specifies a far pointer to a DWORD.  The driver should fill this 
 *   location with its instance data.  For any other messages, the instance
 *   data is returned to the driver.  Drivers supporting multiple clients
 *   can use this instance data to keep track of which client is associated 
 *   with the message.
 * 
 * @parm DWORD | dwParam1 | Specifies a message-dependent parameter.
 * 
 * @parm DWORD | dwParam2 | Specifies a message-dependent parameter.
 * 
 * @rdesc Unless specified otherwise under a specific message, the driver
 *   should return an MMSYERR_ or MIDIERR_ error code.
 * 
 * @comm The driver should return MMSYSERR_NOTSUPPORTED if it does not
 *   support the specified message.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MIDM_GETNUMDEVS | This message is sent to a MIDI input device driver
 *   to request the number of MIDI input devices available.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc Returns the number of input devices the driver supports.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MIDM_GETDEVCAPS | This message is sent to a MIDI input driver to
 *  request the capabilities of a specific MIDI input device.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t MIDIINCAPS>
 *   data structure.  The driver fills this structure with the capabilities
 *   of the device.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t MIDIINCAPS>
 *   structure in bytes.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *   
 * @comm The driver should only write <p dwParam2> or less bytes to
 *   the location pointed to by <p dwParam1>.  If <p dwParam2> is 0, write 
 *   nothing and return MMSYSERR_NOERROR.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MIDM_OPEN | This message is sent to a MIDI input driver to 
 *   allocate a specified device for use by a client application.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t MIDIOPENDESC> 
 *  structure.  This structure contains additional information for the
 *  driver such as instance data from the client and a callback for 
 *  the client.
 * 
 * @parm DWORD | dwParam2 | Specifies option flags for opening the device.
 *   @flag CALLBACK_WINDOW | If this flag is specified, <p dwCallback> in the
 *      <t MIDIOPENDESC> structure is assumed to be a window handle.
 *   @flag CALLBACK_FUNCTION | If this flag is specified, <p dwCallback> in 
 *      the <t MIDIOPENDESC> structure is assumed to be the address of 
 *      a callback function.
 *   @flag CALLBACK_TASK | If this flag is specified, <p dwCallback> in the
 *      <t MIDIOPENDESC> structure is assumed to be a handle to a task.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or 
 *       initialize.
 *     @flag MMSYSERR_ALLOCATED | The device is already allocated
 *       by the maximum number of clients the driver supports or 
 *       the device cannot be opened because of system resource limitations
 *       other than memory.  
 *     @flag MMSYSERR_NOMEM | The device cannot be opened because
 *       of a failure allocating or locking memory.
 *
 * @comm It is up to the driver to determine the number of clients allowed
 *   to use a particular device.  Once a device is opened for the
 *   maximum number of clients the driver supports, the driver should return 
 *   MMSYSERR_ALLOCATED for any additional open requests.
 *   If the open operation is successful,
 *   the driver should use the <f DriverCallback> function to send the client
 *   a <m MIM_OPEN> message.
 * 
 * @xref MIDM_CLOSE MIDIOPENDESC
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MIDM_CLOSE | This message is sent to a MIDI input device driver to
 *  deallocate a specified device.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MIDIERR_STILLPLAYING | There are still buffers in the queue.
 * 
 * @comm If there are input buffers that have been received with the
 *   <m MIDM_ADDBUFFER> message and haven't been returned to the application,
 *   the close operation should fail.  If the close operation is successful,
 *   the driver should use the <f DriverCallback> function to send the client
 *   a <m MIM_CLOSE> message.
 *
 * @xref MIDM_OPEN
 ***************************************************************************/


/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MIDM_PREPARE | This message is sent to a MIDI input device driver
 *  to request the driver to prepare a system-exclusive data buffer for 
 *  input.  If data 
 *  buffers are accessed at interrupt time, they must be page locked to 
 *  ensure that the memory is not swapped out to disk.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to <t MIDIHDR> structure 
 *   identifying the data block.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t MIDIHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *    @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *    @flag MMSYSERR_NOTSUPPORTED | The driver does not support this message.
 * 
 * @comm  Driver support for this message is optional.  If a driver supports
 *    this message, then it must also support <m MODM_UNPREPARE>.
 *
 *    The default response for this message is to do nothing but 
 *    return MMSYSERR_NOTSUPPORTED.  In this case, MMSYSTEM will page lock 
 *    the memory for the driver.  If a driver requires other operations to
 *    prepare a data buffer for input, it should set the MHDR_PREPARED bit
 *    in the <e MIDIHDR.dwFlags> field of the <t MIDIHDR> structure and
 *    return MMSYSERR_NOERROR.  In this case, MMSYSTEM assumes the driver
 *    has prepared the data buffer and does not page lock the memory.  
 *    If a data buffer has already been prepared, MMSYSERR_NOERROR should 
 *    be returned.
 *
 * @xref MIDM_UNPREPARE
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MIDM_UNPREPARE | This message is sent to a MIDI input device to
 *  clean up the preparation performed by the <m MIDM_PREPARE> message.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to <t MIDIHDR> structure
 *   identifying the data buffer.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t MIDIHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MIDIERR_STILLPLAYING | The specified data buffer is still in the
 *       input queue.
 *
 * @comm   Driver support for this message is optional.  If a driver supports
 *    the <m MIDM_PREPARE> message, then it must also support 
 *    <m MIDM_UNPREPARE>.
 *
 *    The default response for this message is to do nothing but 
 *    return MMSYSERR_NOTSUPPORTED.  In this case, MMSYSTEM will clean
 *    up the preparation previously done on the memory buffer.  
 *    If a driver performs the preparation itself, it must clean up
 *    the preparation and reset the MHDR_PREPARED flag in the 
 *    <e MIDIHDR.dwFlags> field of the <t MIDIHDR> structure.  If a data 
 *    buffer has not been prepared, MMSYSERR_NOERROR should be returned.
 *
 * @xref MIDM_PREPARE
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MIDM_ADDBUFFER | This message is sent to a MIDI input device
 *   driver to add a buffer to the input queue.  
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t MIDIHDR> data
 *   structure identifying the buffer.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t MIDIHDR> structure.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MIDIERR_UNPREPARED | The specified data buffer has not been 
 *       prepared for input.
 *
 * @comm  The driver should first check the MHDR_PREPARED bit in the
 *   <e MIDIHDR.dwFlags> field of the <t MIDIHDR> structure.  If the bit
 *   is not set, the driver should return MIDIRR_UNPREPARED.
 *   The driver should clear the MHDR_DONE bit and set the MHDR_INQUEUE
 *   bit in the header structure, and place the data block in its output 
 *   queue.  Then the driver should return control to the client by returning 
 *   MMSYSERR_NOERROR.
 *
 *   Input to the buffer should occur as an 
 *   interrupt-driven process.  Only system-exclusive data is placed
 *   in the buffer.  Other MIDI events are sent directly to the client
 *   application by sending a <m MIM_DATA> message with the <f DriverCallback>
 *   function.
 *
 *   Recording begins when the driver receives a <m MIDM_START> message.
 *   Once the data block has been filled with data, the driver should 
 *   set the MHDR_DONE bit and clear the MHDR_INQUEUE bit before notifying 
 *   the client by using <f DriverCallback> to send a <m MIM_DATA> message.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MIDM_START | This message is sent to a MIDI input driver to begin
 *   MIDI input.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *  
 * @comm This message should reset the time stamp to zero.
 *   If this message is received after input
 *   has been started, the driver should just return MMSYSERR_NOERROR.
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MIDM_STOP | This message is sent to a MIDI input device driver to
 *   end recording of incoming MIDI data.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *  
 * @comm If there is a buffer in the input queue that contains any
 *   system-exclusive data, the driver should set the MHDR_DONE bit
 *   and clear the MHDR_INQUEUE bit in the <e MIDIHDR.dwFlags> field of
 *   the <t MIDIHDR> structure identifying the buffer.  It should then
 *   put the number of actual bytes recorded in the 
 *   <e MIDIHDR.dwBytesRecorded> field and return the buffer to the client by
 *   sending a <m MIM_LONGDATA> message with the <f DriverCallback> function.
 *   Any empty buffers should remain in the queue.
 *
 *   While recording is stopped, the driver should maintain the current
 *   MIDI status byte for running status events and the parsing state
 *   for multi-byte events.  If this message is received and recording
 *   is already stopped, the driver should return MMSYSERR_NOERROR.
 *
 * @xref MIDM_START MIDM_RESET
 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI
 * 
 * @msg MIDM_RESET | This message is sent to MIDI input device drivers
 *   to stop recording and return all buffers in the input queue to
 *   the client.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *
 * @comm The driver should stop recording and 
 *   set the MHDR_DONE bit and clear the MHDR_INQUEUE bit in
 *   the <e MIDIHDR.dwFlags> field of the <t MIDIHDR> structure for
 *   each buffer in the input queue.  
 *   It should also be sure the <e MIDIHDR.dwBytesRecorded> 
 *   field contains the number of bytes recorded for each buffer.
 *   The driver should then notify the client by using 
 *   <f DriverCallback> to send a <m MOM_DONE> message for each buffer.
 *
 * @xref MIDM_STOP
 ***************************************************************************/


/*****************************************************************************

    MIDI support structures

 ***************************************************************************/

/*****************************************************************************
 * @doc DDK MIDI STRUCTURE
 * 
 * @types MIDIOPENDESC | This structure contains information needed by 
 *   a MIDI input or MIDI output device driver when devices
 *   are opened with a <m MODM_OPEN> or <m MIDM_OPEN> message.
 * 
 * @field HANDLE | hMidi | Specifies the client's handle to the device, 
 *   assigned by MMSYSTEM.  Use this handle when notifying the client with
 *   the <f DriverCallback> function.
 * 
 * @field DWORD | dwCallback | Specifies either the address of a callback 
 *   function, a window handle, or a task handle,
 *   depending on the flags specified in the <p dwParam2> parameter of the
 *   <m MODM_OPEN> or <m MIDM_OPEN> message.  If this field contains a handle
 *   it is contained in the low-order word.  The driver uses this information
 *   to notify the client using the <f DriverCallback> function.
 *   
 * @field DWORD | dwInstance | Specifies a DWORD of instance information for
 *   the client.  This instance information is returned to the client whenever
 *   the driver notifies the client using the <f DriverCallback> function.
 * 
 * @tagname midiopendesc_tag
 * 
 * @othertype MIDIOPENDESC FAR * | LPMIDIOPENDESC | Far pointer to a
 *   <t MIDIOPENDESC> structure.
 *
 * @xref MODM_OPEN MIDM_OPEN
 ****************************************************************************/


/****************************************************************************

    auxMessage() messages

 ***************************************************************************/

/****************************************************************************
 * @doc AUX DDK
 * 
 * @api DWORD | auxMessage | This function is the entry point for an auxiliary
 *   audio device driver.
 * 
 * @parm WORD | nDevice | Specifies the ID of the target device.
 * 
 * @parm WORD | msg | Specifies the message being sent to the driver.
 * 
 * @parm DWORD | dwUser | Not used.
 * 
 * @parm DWORD | dwParam1 | Specifies a message-dependent parameter.
 * 
 * @parm DWORD | dwParam2 | Specifies a message-dependent parameter.
 * 
 * @rdesc Unless specified otherwise under a specific message, the driver
 *   should return an MMSYERR_ or AUXERR_ error code.
 * 
 * @comm The driver should return MMSYSERR_NOTSUPPORTED if it does not
 *   support the specified message.
 ***************************************************************************/

/****************************************************************************
 * @doc DDK AUX
 * 
 * @msg AUXDM_GETNUMDEVS | This message is sent to an auxiliary audio device
 *   driver to request the number of auxiliary audio devices the driver
 *   supports.
 * 
 * @parm DWORD | dwParam1 | Unused.
 * 
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc Returns the number of auxiliary audio devices the driver supports.
 ***************************************************************************/

/****************************************************************************
 * @doc DDK AUX
 * 
 * @msg AUXDM_GETDEVCAPS | This message is sent to an auxiliary audio device
 *   driver to request the capabilities of a specific auxiliary audio device.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to an <t AUXCAPS>
 *   data structure.  The driver fills this structure with the capabilities
 *   of the device.
 * 
 * @parm DWORD | dwParam2 | Specifies the size of the <t AUXCAPS> structure 
 *   in bytes.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *   
 * @comm The driver should only write <p dwParam2> or less bytes to
 *   the location pointed to by <p dwParam1>.  If <p dwParam2> is 0, write 
 *   nothing and return MMSYSERR_NOERROR.
 ***************************************************************************/

/****************************************************************************
 * @doc DDK AUX
 * 
 * @msg AUXDM_GETVOLUME | This message is sent to an auxiliary audio device
 *   driver to request the current volume level setting for a device.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a DWORD location.  The
 *   driver fills this location with the current volume level setting.  
 *   The high-order word contains the left channel setting and the low-order
 *   word contains the right channel setting.  A value of 0 is silence, and
 *   a value of 0xFFFF is full volume.  If the driver does not support both
 *   left and right channel volume changes, it returns the volume in the
 *   low-order word.
 *
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | Function isn't supported.
 * 
 * @comm Drivers do not have to support volume level changes.  However, if
 *  a driver supports changes to the volume level with the <m AUXDM_SETVOLUME>
 *  message, it must support queries with the <m AUXDM_GETVOLUME> message.
 *
 * @xref AUXDM_SETVOLUME 
 ***************************************************************************/
 
/****************************************************************************
 * @doc DDK AUX
 * 
 * @msg AUXDM_SETVOLUME | This message is sent to an auxiliary audio device
 *  driver to set the volume level for an auxiliary audio device.
 * 
* @parm DWORD | dwParam1 | Specifies the new volume level.
 *   The high-order word contains the left channel setting and the low-order
 *   word contains the right channel setting.  A value of 0 is silence, and
 *   a value of 0xFFFF is full volume.  If the driver does not support both
 *   left and right channel volume changes, it uses the volume specified 
 *   in the low-order word.  The driver will probably not support the full
 *   16 bits of volume control and should truncate the lower bits if
 *   necessary.  However, the original value requested with <m AUXDM_SETVOLUME>
 *   should be returned with <m AUXDM_GETVOLUME>.
 *
 * @parm DWORD | dwParam2 | Unused.
 * 
 * @rdesc The return value is an error code, or zero (MMSYSERR_NOERROR) if
 *   the operation is successful.  Possible error codes are:
 *     @flag MMSYSERR_NOTENABLED | The driver failed to load or initialize.
 *     @flag MMSYSERR_NOTSUPPORTED | The driver does not support changes to
 *       volume level.
 * 
 * @comm Support for volume level changes is optional.  Drivers must indicate
 *   whether they support volume level changes when they receive the
 *   <m AUXDM_GETDEVCAPS> message.
 *
 *  If a driver supports changes to the volume level with the 
 *  <m AUXDM_SETVOLUME> message, it must support queries with the 
 *  <m AUXDM_GETVOLUME> message.
 *
 * @xref AUXDM_GETVOLUME 
 ***************************************************************************/


/****************************************************************************

	Audio-related messages sent by drivers to client 
    applications with the DriverCallback() function.

****************************************************************************/

/*****************************************************************************
 * @doc DDK
 * 
 * @msg WOM_OPEN | This message is sent by a waveform output driver to a 
 *   to a client application when a waveform output device is opened.
 * 
 * @parm DWORD | dwParam1 | Not used.
 * 
 * @parm DWORD | dwParam2 | Not used.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/
 
/*****************************************************************************
 * @doc DDK
 * 
 * @msg WOM_CLOSE | This message is sent by a waveform output driver to a
 *   client application when a waveform output device is closed.
 * 
 * @parm DWORD | dwParam1 | Not used.
 * 
 * @parm DWORD | dwParam2 | Not used.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/

/*****************************************************************************
 * @doc DDK
 * 
 * @msg WOM_DONE | This message is sent by a waveform output driver to a
 *   client application to return an output buffer to
 *   an application.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t WAVEHDR> structure
 *   identifying the buffer.
 * 
 * @parm DWORD | dwParam2 | Not used.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/

/*****************************************************************************
 * @doc DDK
 * 
 * @msg WIM_OPEN | This message is sent by a waveform input driver to a
 *   client application when a waveform input device is opened.
 * 
 * @parm DWORD | dwParam1 | Not used.
 * 
 * @parm DWORD | dwParam2 | Not used.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/
 
/*****************************************************************************
 * @doc DDK
 * 
 * @msg WIM_CLOSE | This message is sent by a waveform input driver to a
 *   client application when a  waveform input device is closed.
 * 
 * @parm DWORD | dwParam1 | Not used.
 * 
 * @parm DWORD | dwParam2 | Not used.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/

/*****************************************************************************
 * @doc DDK
 * 
 * @msg WIM_DATA | This message is sent by a waveform input driver to a
 *   client application to return an input buffer to the application.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t WAVEHDR> structure
 *   identifying the buffer.
 * 
 * @parm DWORD | dwParam2 | Not used.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/

/*****************************************************************************
 * @doc DDK
 * 
 * @msg MOM_OPEN | This message is sent by a MIDI output driver to a 
 *   client application when a MIDI output device is opened.
 * 
 * @parm DWORD | dwParam1 | Not used.
 * 
 * @parm DWORD | dwParam2 | Not used.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/
 
/*****************************************************************************
 * @doc DDK
 * 
 * @msg MOM_CLOSE | This message is sent by a MIDI output driver to a 
 *   client application when a MIDI output device is closed.
 * 
 * @parm DWORD | dwParam1 | Not used.
 * 
 * @parm DWORD | dwParam2 | Not used.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/

/*****************************************************************************
 * @doc DDK
 * 
 * @msg MOM_DONE | This message is sent by a MIDI output driver to a 
 *   client application to return a system-exclusive data block to the 
 *   application.
 *
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t MIDIHDR> structure
 *   identifying the data block.
 * 
 * @parm DWORD | dwParam2 | Not used.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/
 
/*****************************************************************************
 * @doc DDK
 * 
 * @msg MIM_OPEN | This message is sent by a MIDI input driver to a 
 *   client application when a MIDI input device is opened.
 * 
 * @parm DWORD | dwParam1 | Not used.
 * 
 * @parm DWORD | dwParam2 | Not used.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/
 
/*****************************************************************************
 * @doc DDK
 * 
 * @msg MIM_CLOSE | This message is sent by a MIDI input driver to a 
 *   client application when a MIDI input device is closed.
 * 
 * @parm DWORD | dwParam1 | Not used.
 * 
 * @parm DWORD | dwParam2 | Not used.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/

/*****************************************************************************
 * @doc DDK
 * 
 * @msg MIM_DATA | This message is sent by a MIDI input driver to a 
 *   client application when a MIDI event other than a system-exclusive
 *   event is received by the device.
 *
 * @parm DWORD | dwParam1 | Specifies the MIDI data that was received.  The
 *   message is packed into a DWORD with the first byte of the message in the
 *   low-order byte.
 * 
 * @parm DWORD | dwParam2 | Specifies the time that the message was received
 *   by the input device driver.  The timestamp is specified in milliseconds,
 *   beginning at zero when the driver received the <m MIDM_START> message.
 * 
 * @rdesc There is no return value.
 *
 * @comm The driver should generate a status byte for events received
 *   with running status.
 *
 * @xref MIM_LONGDATA
 ****************************************************************************/

/*****************************************************************************
 * @doc DDK
 * 
 * @msg MIM_LONGDATA | This message is sent by a MIDI input driver to a 
 *   client application to return a system-exclusive input buffer to the
 *   application.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t MIDIHDR> structure
 *   identifying the input buffer.
 *
 * @parm DWORD | dwParam2 | Specifies the time that the data was received by
 *   the input device driver.  The timestamp is specified in milliseconds,
 *   beginning at zero when the driver received the <m MIM_START> message.
 * 
 * @rdesc There is no return value.
 *
 * @xref MIM_DATA
 ****************************************************************************/

/*****************************************************************************
 * @doc DDK
 * 
 * @msg MIM_ERROR | This message is sent by a MIDI input driver to a 
 *   client application when an invalid MIDI event is received.
 * 
 * @parm DWORD | dwParam1 | Specifies the invalid MIDI data that was
 *   received.  The message is packed into a DWORD with the first byte of the
 *   message in the low-order byte.
 * 
 * @parm DWORD | dwParam2 | Specifies the time that the message was received
 *   by the input device driver.  The timestamp is specified in milliseconds,
 *   beginning at zero when the driver received the <m MIDM_START> message.
 * 
 * @rdesc There is no return value.
 *
 * @xref MIM_LONGERROR
 ****************************************************************************/

/*****************************************************************************
 * @doc DDK
 * 
 * @msg MIM_LONGERROR | This message is sent by a MIDI input driver to a 
 *   client application when an invalid MIDI system-exclusive event 
 *   is received.
 * 
 * @parm DWORD | dwParam1 | Specifies a pointer to a <t MIDIHDR> structure
 *   identifying the buffer containing the invalid data.
 *
 * @parm DWORD | dwParam2 | Specifies the time that the data was received by
 *   the input device driver.  The timestamp is specified in milliseconds,
 *   beginning at zero when the driver received the <m MIDM_START> message.
 * 
 * @rdesc There is no return value.
 ****************************************************************************/



/****************************************************************************

    tddMessage() messages

 ***************************************************************************/

/* @doc TIMER
 *
 * @msg TDD_KILLTIMEREVENT | This message is sent to cancel a pending timer event.
 *
 * @parm WORD | wID | Specifies the ID of the timer event to cancel.
 *
 * @parm LONG | lParam1 | Not used (set to NULL).
 *
 * @parm LONG | lParam2 | Not used (set to NULL).
 *
 * @rdesc Return TRUE if the timer event destroyed. Return FALSE if the
 * specified event was not registered.
 *
 * @comm In response to this message, your driver should cancel the periodic
 * or one-time timer event. This is the only way to discontinue a periodic
 * timer event.
 *
 * @xref TDD_SETTIMEREVENT
 */

/* @doc TIMER
 *
 * @msg TDD_SETTIMEREVENT | This message is sent to create a one-time or
 * periodic timer-interrupt event.
 *
 * @parm LONG | lParam1 | Specifies a far pointer to a <t TIMEREVENT> structure
 * containing the parameters for the timer event.
 *
 * @parm LONG | lParam2 | Not used (set to NULL).
 *
 * @rdesc Return a WORD-sized timer ID code that an application can use to
 * identify the event. Return NULL if the parameters for the requested
 * event are invalid.
 *
 * @comm In response to this message, your driver should place a periodic or
 * one-time interrupt timer event in the system timer event queue. The driver
 * should call the specified callback function after the requested delay
 * period. All time
 * values listed in the <t TIMEREVENT> structure are given in milliseconds.
 *
 * @xref TDD_KILLTIMEREVENT
 */

/* @doc TIMER
 *
 * @msg TDD_GETSYSTEMTIME | This message is sent to obtain the system time
 * in milliseconds.
 *
 * @parm LONG | lParam1 | Not used (NULL).
 *
 * @parm LONG | lParam2 | Not used (NULL).
 *
 * @rdesc Return a DWORD value containing the number of milliseconds 
 * elapsed since Windows was started.
 *
 * @comm Your driver should return a value that is accurate to approximately
 * one millisecond.
 */

/* @doc TIMER
 *
 * @msg TDD_GETDEVCAPS | This message is sent to
 *  request the capabilities of the timer device.
 *
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <p TIMECAPS>
 *  data structure.  The driver fills this structure with the capabilities
 *  of the timer device.
 *
 * @parm DWORD | dwParam2 | Size in bytes of the data structure pointed to
 *  by <p dwParam1>.
 *
 * @rdesc The return value is zero if successful.  Otherwise, it specifies
 *  a non-zero error code.
 *
 * @comm The driver should only write <p dwParam2> or less bytes to
 *   the location pointed to by <p dwParam1>.  If <p dwParam2> is zero, nothing
 *   should be written and MMSYSERR_NOERROR should be returned.
 */

/* @doc TIMER
 *
 * @msg TDD_BEGINMINPERIOD | This message is sent to specify the minimum
 * timer resolution (lowest number of milliseconds) that an application or
 * driver is going to use.
 *
 * @parm LONG | lParam1 | Specifies the requested minimum resolution value.
 *
 * @parm LONG | lParam2 | Not used (NULL).
 *
 * @rdesc Not used.
 *
 * @comm Application programmers are told to match <f timeBeginPeriod> calls
 * with equivalent <f timeEndPeriod> calls, so your driver can
 * assume that <m TDD_BEGINMINPERIOD> messages will be matched with equivalent
 * <m TDD_ENDMINPERIOD> messages.
 *
 * @xref TDD_BEGINMINPERIOD
 */

/* @doc TIMER
 *
 * @msg TDD_ENDMINPERIOD | This message is sent to cancel a minimum timer
 * resolution value set using <m TDD_BEGINMINPERIOD>.
 *
 * @parm LONG | lParam1 | Specifies the requested minimum resolution value.
 *
 * @parm LONG | lParam2 | Not used (NULL).
 *
 * @rdesc Not used.
 *
 * @comm Application programmers are told to match <f timeBeginPeriod> calls
 * with equivalent <f timeEndPeriod> calls, so your driver can
 * assume that <m TDD_BEGINMINPERIOD> messages will be matched with equivalent
 * <m TDD_ENDMINPERIOD> messages.
 *
 * @xref TDD_ENDMINPERIOD
 */

/*****************************************************************************
 * @doc TIMER STRUCTURE
 * 
 * @types TIMEREVENT | This structure contains information needed by 
 *   a timer device driver to create a one-timer or periodic interrupt
 * callback event. All time figures are given in milliseconds.
 * 
 * @field WORD | wDelay | Specifies the required delay period.
 * For one-time events, the event should occur after <e TIMEREVENT.wDelay> milliseconds.
 * For periodic events, the event should occur at <e TIMEREVENT.wDelay> intervals.
 * 
 * @field WORD | wResolution | Specifies the maximum acceptable variation in
 * the timing of the requested event. The event should occur within <e TIMEREVENT.wResolution>
 * milliseconds of the <e TIMEREVENT.wPeriod> interval.
 *
 * @field LPTIMECALLBACK | lpFunction | Pointer to the function to call at the requested
 * time.
 *
 * @field DWORD | dwUser | Specifies user data to pass to the specified
 * callback function.
 *
 * @field WORD | wFlags | Not used.
 * 
 * @tagname timerevent_tag
 * 
 * @othertype TIMEREVENT FAR * | LPTIMEREVENT | Far pointer to a
 *   <t TIMEREVENT> structure.
 *
 * @types TIMECAPS | Structure for returning information about the resolution
 * of the timer.
 *
 * @field WORD | wPeriodMin | Minimum period supported by timer.
 *
 * @field WORD | wPeriodMax | Maximum period supported by timer.
 *
 * @tagname timecaps_tag
 *
 * @othertype TIMECAPS FAR * | LPTIMECAPS | Far pointer to a <t TIMECAPS> structure.
 *
 ****************************************************************************/

/****************************************************************************

    Joystick messages

 ***************************************************************************/

/* @doc DDK JOYSTICK
 *
 * @msg JDD_GETPOS | This message is sent 
 * to get the current joystick position and button state information.
 *
 * @parm WORD | wID | Specifies the driver ID. The driver ID is returned
 * by the joystick driver in response to the <m DRV_OPEN> message.
 *
 * @parm LONG | lParam1 | Specifies a far pointer to a <t JOYINFO> structure.
 *
 * @parm LONG | lParam2 | Not used.
 *
 * @rdesc Return MMSYSERR_NOERROR if the driver successfully retrieves the
 * information. Return JOYERR_UNPLUGGED if the joystick is unplugged.
 *
 * @comm The coordinate values returned in the <t JOYINFO> structure should
 * be mapped into the coordinate range identified by the driver. The minimum
 * and maximum values for each axis are defined in the <t JOYCAPS>
 * structure, which your driver fills out in response to the
 * <m JDD_GETDEVCAPS> message.
 */

/* @doc DDK JOYSTICK
 *
 * @msg JDD_GETNUMDEVS | This message is sent 
 * to get the number of devices supported by the driver.
 *
 * @parm WORD | wID | Specifies the driver ID. This parameter always
 * gets the driver ID for the first joystick.
 *
 * @parm LONG | lParam1 | Not used.
 *
 * @parm LONG | lParam2 | Not used.
 *
 * @rdesc The return value is the maximum number of devices supported by the driver.
 * This does not necessarily match the number of physical devices actually
 * hooked up to the computer.
 */

/* @doc DDK JOYSTICK
 *
 * @msg JDD_GETDEVCAPS | This message is sent 
 * to get device capability information.
 *
 * @parm WORD | wID | Specifies the driver ID. The driver ID is returned
 * by the joystick driver in response to the <m DRV_OPEN> message.
 *
 * @parm LONG | lParam1 | Specifies a far pointer to a <t JOYCAPS> data 
 * structure. The driver fills this structure with the capabilities of
 * the device.
 *
 * @parm LONG | lParam2 | Specifies the size of the structure pointed to by
 * <p lParam1>.
 *
 * @rdesc Return MMSYSERR_NOERROR if successful.  Otherwise, return 
 * JOYERR_PARMS.
 *
 * @comm Compare the structure size value passed to
 * <p lParam2> with the size of the <t JOYCAPS> structure with which your
 * driver was compiled. If <p lParam2> is larger than the expected
 * structure size, you should fill the remaining data with zeros.
 *
 * If <p lParam2> is 0, 
 * return MMSYSERR_NOERROR without writing anything to the location specified
 * by <p lParam1>.
 */

/* @doc DDK JOYSTICK
 *
 * @msg JDD_SETCALIBRATION | This message is sent 
 * to set calibration information for the driver. The driver should use
 * the calibration values to map the physical device coordinates to the
 * logical coordinate range established by the driver.
 *
 * @parm WORD | wID | Specifies the driver ID. The driver ID is returned
 * by the joystick driver in response to the <m DRV_OPEN> message.
 *
 * @parm LONG | lParam1 | Specifies a far pointer to a <t JOYCALIBRATE> structure
 * containing the new calibration values to adopt.
 *
 * @parm LONG | lParam2 | Specifies a far pointer to a <t JOYCALIBRATE> structure.
 * The driver should fill this structure with the existing calibration values.
 *
 * @rdesc Return MMSYSERR_NOERROR.
 *
 * @comm The calibration settings consist of base and delta values for each 
 * coordinate. The base value represents the lowest logical value the 
 * driver returns; the delta value is the multiplier to use when 
 * converting the actual value returned by the device to a logical value 
 * appropriate for the established value range.
 */

/* @doc DDK JOYSTICK STRUCTURE
 * 
 * @types JOYCALIBRATE | The <t JOYCALIBRATE> structure contains calibration
 *   values for the three axes of an absolute position device.
 * 
 * @field WORD | wXbase | Specifies a base calibration value for the 
 *  x axis. 
 *
 * @field WORD | wXdelta | Specifies a delta calibration value for the
 * x axis.
 * 
 * @field WORD | wYbase | Specifies a base calibration value for the 
 * y axis.
 *
 * @field WORD | wYdelta | Specifies a delta calibration value for the
 * y axis.
 * 
 * @field WORD | wZbase | Specifies a base calibration value for the 
 *  z axis.
 *
 * @field WORD | wZdelta | Specifies a delta calibration value for the
 * z axis.
 * 
 * @tagname joycalibrate_tag
 * 
 * @othertype JOYCALIBRATE FAR *| LPJOYCALIBRATE | Far pointer to a
 *   <t JOYCALIBRATE> structure.
 *
 * @comm Use the base and delta values returned in this structure to
 * convert actual device values to the logical value range specified by
 * the driver.
 *
 * The base values represent the lowest logical value that the
 * driver returns for a given axis. The delta values are multipliers that the
 * driver should use when mapping the value returned by the device into the
 * value range established by the driver.
 *
 * The following formula is used to calculate the delta values:
 *
 * Delta = (LogicalMax-LogicalMin) / (DeviceMax-DeviceMin)
 *
 * where LogicalMax and LogicalMin represent the maximum and minimum logical coordinate
 * values for the axis, as defined by the <t JOYCAPS> structure. DeviceMax
 * and DeviceMin represent the actual values returned by the device.
 *
 * The following formula is used to calculate the base values:
 *
 * Base = DeviceMin * Delta - LogicalMin
 *
 * where DeviceMin represents the minimum value returned by the device,
 * Delta represents the delta value calculated using the first formula,
 * and LogicalMin represents the minimum value returned by the driver (as
 * defined by the <t JOYCAPS> structure).
 */

 

