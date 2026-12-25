/*****************************************************************************
*  wave.d    --- documentation file for waveform messages                    *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg WOM_OPEN | This message is sent to a waveform output callback function when
 *   a waveform output device is opened.
 * 
 * @parm DWORD | dwParam1 | Currently unused.
 * 
 * @parm DWORD | dwParam2 | Currently unused.
 * 
 * @rdesc None
 * 
 * @xref MM_WOM_OPEN
 ****************************************************************************/
 
/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg MM_WOM_OPEN | This message is sent to a window when a waveform output
 *   device is opened.
 * 
 * @parm WORD | wParam | Specifies a handle to the waveform output device
 *   that was opened.
 * 
 * @parm LONG | lParam | Currently unused.
 * 
 * @rdesc None
 * 
 * @xref WOM_OPEN
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg WOM_CLOSE | This message is sent to a waveform output callback function when
 *   a waveform output device is closed.  The device handle is no longer
 *   valid once this message has been sent.
 * 
 * @parm DWORD | dwParam1 | Currently unused.
 * 
 * @parm DWORD | dwParam2 | Currently unused.
 * 
 * @rdesc None
 * 
 * @xref MM_WOM_CLOSE
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg MM_WOM_CLOSE | This message is sent to a window when a waveform output
 *   device is closed.  The device handle is no longer valid once this message
 *   has been sent.
 * 
 * @parm WORD | wParam | Specifies a handle to the waveform output device
 *   that was closed.
 * 
 * @parm LONG | lParam | Currently unused.
 * 
 * @rdesc None
 * 
 * @xref WOM_CLOSE
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg WOM_DONE | This message is sent to a waveform output callback function when
 *   the specified output buffer is being returned to
 *   the application.  Buffers are returned to the application when 
 *   they have been played, or as the result of a call to <f waveOutReset>.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t WAVEHDR> structure
 *   identifying the buffer.
 * 
 * @parm DWORD | dwParam2 | Currently unused.
 * 
 * @rdesc None
 * 
 * @xref MM_WOM_DONE
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg MM_WOM_DONE | This message is sent to a window when
 *   the specified output buffer is being returned to
 *   the application.  Buffers are returned to the application when 
 *   they have been played, or as the result of a call to <f waveOutReset>.
 * 
 * @parm WORD | wParam | Specifies a handle to the waveform output device
 *   that played the buffer.
 * 
 * @parm LONG | lParam | Specifies a far pointer to a <t WAVEHDR> structure
 *   identifying the buffer.
 * 
 * @rdesc None
 * 
 * @xref WOM_DONE
 ****************************************************************************/

//////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////

/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg WIM_OPEN | This message is sent to a waveform input callback function when
 *   a waveform input device is opened.
 * 
 * @parm DWORD | dwParam1 | Currently unused.
 * 
 * @parm DWORD | dwParam2 | Currently unused.
 * 
 * @rdesc None
 * 
 * @xref MM_WIM_OPEN
 ****************************************************************************/
 
/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg MM_WIM_OPEN | This message is sent to a window when a waveform input
 *   device is opened.
 * 
 * @parm WORD | wParam | Specifies a handle to the waveform input device
 *   that was opened.
 * 
 * @parm LONG | lParam | Currently unused.
 * 
 * @rdesc None
 * 
 * @xref WIM_OPEN
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg WIM_CLOSE | This message is sent to a waveform input callback function when
 *   a  waveform input device is closed.  The device handle is no longer
 *   valid once this message has been sent.
 * 
 * @parm DWORD | dwParam1 | Currently unused.
 * 
 * @parm DWORD | dwParam2 | Currently unused.
 * 
 * @rdesc None
 * 
 * @xref MM_WIM_CLOSE
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg MM_WIM_CLOSE | This message is sent to a window when a waveform input
 *   device is closed.  The device handle is no longer valid once this message
 *   has been sent.
 * 
 * @parm WORD | wParam | Specifies a handle to the waveform input device
 *   that was closed.
 * 
 * @parm LONG | lParam | Currently unused.
 * 
 * @rdesc None
 * 
 * @xref WIM_CLOSE
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg WIM_DATA | This message is sent to a waveform input callback function when 
 *   waveform data is present in the input buffer and the buffer is being
 *   returned to the application.  The message can be sent either when the 
 *   buffer is full, or after the <f waveInReset> function is called.
 * 
 * @parm DWORD | dwParam1 | Specifies a far pointer to a <t WAVEHDR> structure
 *   identifying the buffer containing the waveform data.
 * 
 * @parm DWORD | dwParam2 | Currently unused.
 * 
 * @rdesc None
 * 
 * @comm The returned buffer may not be full.  Use the 
 *   <e WAVEHDR.dwBytesRecorded> 
 *   field of the <t WAVEHDR> structure specified by <p dwParam1> to 
 *   determine the number of bytes recorded into the returned buffer.
 * 
 * @xref MM_WIM_DATA
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL
 * 
 * @msg MM_WIM_DATA | This message is sent to a window when waveform data is
 *   present in the input buffer and the buffer is being returned to the
 *   application.  The message can be sent either when the buffer is full, or
 *   after the <f waveInReset> function is called.
 * 
 * @parm WORD | wParam | Specifies a handle to the waveform input device
 *   that received the waveform data.
 * 
 * @parm LONG | lParam | Specifies a far pointer to a <t WAVEHDR> structure
 *   identifying the buffer containing the waveform data.
 * 
 * @rdesc None
 * 
 * @comm The returned buffer may not be full.  Use the 
 *   <e WAVEHDR.dwBytesRecorded> 
 *   field of the <t WAVEHDR> structure specified by <p lParam> to 
 *   determine the number of bytes recorded into the returned buffer.
 * 
 * @xref WIM_DATA
 ****************************************************************************/

/////////////////////////////////////////////////////////////////////////////

/*****************************************************************************
 * @doc EXTERNAL DDK STRUCTURE
 * 
 * @types WAVEHDR | The <t WAVEHDR> structure defines the header used to
 *   identify a waveform data buffer.
 * 
 * @field LPSTR | lpData | Specifies a far pointer to the waveform data
 *   buffer.
 * 
 * @field DWORD | dwBufferLength | Specifies the length of the data buffer.
 * 
 * @field DWORD | dwBytesRecorded | When the header is used in input, this 
 *   specifies how much data is in the buffer.
 * 
 * @field DWORD | dwUser | Specifies 32 bits of user data.
 * 
 * @field DWORD | dwFlags | Specifies flags giving information about
 *   the data buffer.
 *   @flag WHDR_DONE | Set by the device driver to indicate that it is finished
 *      with the data buffer and is returning it to the application.
 *   @flag WHDR_BEGINLOOP | Specifies that this buffer is the first buffer
 *      in a loop.  This flag is only used with output data buffers.
 *   @flag WHDR_ENDLOOP | Specifies that this buffer is the last buffer in
 *      a loop.  This flag is only used with output data buffers.
 *   @flag WHDR_PREPARED | Set by Windows to indicate that the data
 *   buffer has been prepared with <f waveInPrepareHeader> or <f waveOutPrepareHeader>.
 *   @flag WHDR_INQUEUE | Set by Windows to indicate that the data
 *   buffer is queued for playback.
 * 
 * @field DWORD | dwLoops | Specifies the number of times to play the loop.  
 *   This parameter is used only with output data buffers.
 * 
 * @field struct wavehdr_tag far * | lpNext | Is reserved and should not
 *   be used.
 * 
 * @field DWORD | reserved | Is reserved and should not be used.
 * 
 * @tagname wavehdr_tag
 * 
 * @othertype WAVEHDR FAR * | LPWAVEHDR | Far pointer to a <t WAVEHDR>
 *   structure.
 *
 * @comm Use the WHDR_BEGINLOOP and WHDR_ENDLOOP flags in the 
 *   <e WAVEHDR.dwFlags>
 *   field to specify the beginning and ending data blocks for looping.  To
 *   loop on a single block, specify both flags for the same block.  Use the
 *   <e WAVEHDR.dwLoops> field in the <t WAVEHDR> structure for the first 
 *   block in the
 *   loop to specify the number of times to play the loop.
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL DDK STRUCTURE
 * 
 * @types WAVEOUTCAPS | The <t WAVEOUTCAPS> structure describes the
 *   capabilities of a waveform output device.
 * 
 * @field WORD | wMid | Specifies a manufacturer ID for the device driver for
 *   the waveform output device.  Manufacturer IDs are defined in
 *   Appendix B, "Manufacturer ID and Product ID Lists".
 * 
 * @field WORD | wPid | Specifies a product ID for the waveform output device.
 *   Product IDs are defined in
 *   Appendix B, "Manufacturer ID and Product ID Lists".
 * 
 * @field VERSION | vDriverVersion | Specifies the version number of the 
 *   device driver for the waveform output device.  The high-order byte is
 *   the major version number, and the low-order byte is the minor version
 *   number.
 * 
 * @field char | szPname[MAXPNAMELEN] | Specifies the product name in a
 *   NULL-terminated string.
 * 
 * @field DWORD | dwFormats | Specifies which standard formats are supported.
 *   The supported formats are specified with a logical OR of the following
 *   flags:
 *   @flag WAVE_FORMAT_1M08 | 11.025 kHz, Mono, 8-bit
 *   @flag WAVE_FORMAT_1S08 | 11.025 kHz, Stereo, 8-bit
 *   @flag WAVE_FORMAT_1M16 | 11.025 kHz, Mono, 16-bit
 *   @flag WAVE_FORMAT_1S16 | 11.025 kHz, Stereo, 16-bit
 *   @flag WAVE_FORMAT_2M08 | 22.05 kHz, Mono, 8-bit
 *   @flag WAVE_FORMAT_2S08 | 22.05 kHz, Stereo, 8-bit
 *   @flag WAVE_FORMAT_2M16 | 22.05 kHz, Mono, 16-bit
 *   @flag WAVE_FORMAT_2S16 | 22.05 kHz, Stereo, 16-bit
 *   @flag WAVE_FORMAT_4M08 | 44.1 kHz, Mono, 8-bit
 *   @flag WAVE_FORMAT_4S08 | 44.1 kHz, Stereo, 8-bit
 *   @flag WAVE_FORMAT_4M16 | 44.1 kHz, Mono, 16-bit
 *   @flag WAVE_FORMAT_4S16 | 44.1 kHz, Stereo, 16-bit
 * 
 * @field WORD | wChannels | Specifies whether the device supports mono (1) or
 *   stereo (2) output.
 * 
 * @field DWORD | dwSupport | Specifies optional functionality supported 
 *   by the device.
 *   @flag WAVECAPS_PITCH | Supports pitch control.
 *   @flag WAVECAPS_PLAYBACKRATE | Supports playback rate control.
 *   @flag WAVECAPS_VOLUME | Supports volume control.
 *   @flag WAVECAPS_LRVOLUME | Supports separate left and right volume control.
 * 
 * @tagname waveoutcaps_tag
 * 
 * @othertype WAVEOUTCAPS FAR * | LPWAVEOUTCAPS | Far pointer to a
 *   <t WAVEOUTCAPS> structure.
 *
 * @comm If a device supports volume changes, the WAVECAPS_VOLUME flag will
 *   be set for the <e WAVEOUTCAPS.dwSupport> field.  If a device supports
 *   separate volume changes on the left and right channels, both the
 *   WAVECAPS_VOLUME and the WAVECAPS_LRVOLUME flags will be set for this
 *   field.
 *
 * @xref waveOutGetDevCaps
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL DDK STRUCTURE
 * 
 * @types WAVEINCAPS | The <t WAVEINCAPS> structure describes the
 *   capabilities of a waveform input device.
 * 
 * @field WORD | wMid | Specifies a manufacturer ID for the device driver for
 *   the waveform input device. Manufacturer IDs are defined in
 *   Appendix B, "Manufacturer ID and Product ID Lists."
 * 
 * @field WORD | wPid | Specifies a product ID for the waveform input device.
 *   Product IDs are defined in
 *   Appendix B, "Manufacturer ID and Product ID Lists."
 * 
 * @field VERSION | vDriverVersion | Specifies the version number of the 
 *   device driver for the waveform input device.  The high-order byte is the
 *   major version number, and the low-order byte is the minor version number.
 * 
 * @field char | szPname[MAXPNAMELEN] | Specifies the product name in a
 *   NULL-terminated string.
 * 
 * @field DWORD | dwFormats | Specifies which standard formats are supported.
 *   The supported formats are specified with a logical OR of the following
 *   flags:
 *   @flag WAVE_FORMAT_1M08 | 11.025 kHz, Mono, 8-bit
 *   @flag WAVE_FORMAT_1S08 | 11.025 kHz, Stereo, 8-bit
 *   @flag WAVE_FORMAT_1M16 | 11.025 kHz, Mono, 16-bit
 *   @flag WAVE_FORMAT_1S16 | 11.025 kHz, Stereo, 16-bit
 *   @flag WAVE_FORMAT_2M08 | 22.05 kHz, Mono, 8-bit
 *   @flag WAVE_FORMAT_2S08 | 22.05 kHz, Stereo, 8-bit
 *   @flag WAVE_FORMAT_2M16 | 22.05 kHz, Mono, 16-bit
 *   @flag WAVE_FORMAT_2S16 | 22.05 kHz, Stereo, 16-bit
 *   @flag WAVE_FORMAT_4M08 | 44.1 kHz, Mono, 8-bit
 *   @flag WAVE_FORMAT_4S08 | 44.1 kHz, Stereo, 8-bit
 *   @flag WAVE_FORMAT_4M16 | 44.1 kHz, Mono, 16-bit
 *   @flag WAVE_FORMAT_4S16 | 44.1 kHz, Stereo, 16-bit
 * 
 * @field WORD | wChannels | Specifies whether the device supports mono (1) or
 *   stereo (2) input.
 * 
 * @tagname waveincaps_tag
 * 
 * @othertype WAVEINCAPS FAR * | LPWAVEINCAPS | Far pointer to a
 *   <t WAVEINCAPS> structure.
 *
 * @xref waveInGetDevCaps
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL DDK STRUCTURE
 * 
 * @types WAVEFORMAT | The <t WAVEFORMAT> structure describes the format of
 *   waveform data.  Only format information common to all waveform
 *   data formats is included in this structure.  For formats that require
 *   additional information, this structure is included as a field in another
 *   data structure along with the additional information.
 * 
 * @field WORD | wFormatTag | Specifies the format type. Currently
 * defined format types are as follows:
 *   @flag WAVE_FORMAT_PCM | Waveform data is PCM.
 * 
 * @field WORD | nChannels | Specifies the number of channels in the waveform
 *   data.  Mono data uses 1 channel and stereo data uses 2 channels.
 * 
 * @field DWORD | nSamplesPerSec | Specifies the sample rate in samples per
 *   second.
 * 
 * @field DWORD | nAvgBytesPerSec | Specifies the required average data 
 *   transfer rate in bytes per second.
 * 
 * @field WORD | nBlockAlign | Specifies the block alignment in
 *   bytes. The block alignment is the minimum atomic unit of data.
 * 
 * @tagname waveformat_tag
 * 
 * @othertype WAVEFORMAT NEAR * | NPWAVEFORMAT | Near pointer to a
 *   <t WAVEFORMAT> structure.
 * @othertype WAVEFORMAT FAR * | LPWAVEFORMAT | Far pointer to a 
 *   <t WAVEFORMAT> structure.
 *
 * @comm For PCM data, the block alignment is the number of
 *   bytes used by a single sample, including data for both channels if
 *   the data is stereo. For example, the block alignment for 16-bit
 *   stereo PCM is 4 bytes (2 channels, 2 bytes per sample).
 *
 * @xref PCMWAVEFORMAT
 ****************************************************************************/

/*****************************************************************************
 * @doc EXTERNAL DDK STRUCTURE
 * 
 * @types PCMWAVEFORMAT | The <t PCMWAVEFORMAT> structure describes the data
 *   format for PCM waveform data.
 * 
 * @field WAVEFORMAT | wf | Specifies a <t WAVEFORMAT> structure containing
 *   general information about the format of the waveform data.
 *
 * @field WORD | wBitsPerSample | Specifies the number of bits per sample.
 * 
 * @tagname pcmwaveformat_tag
 * 
 * @othertype PCMWAVEFORMAT NEAR * | NPPCMWAVEFORMAT | Near pointer to a
 *   <t PCMWAVEFORMAT> structure.
 * @othertype PCMWAVEFORMAT FAR * | LPPCMWAVEFORMAT | Far pointer to a
 *   <t PCMWAVEFORMAT> structure.
 *
 * @xref WAVEFORMAT
 ****************************************************************************/
