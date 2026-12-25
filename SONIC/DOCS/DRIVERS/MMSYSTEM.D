/*****************************************************************************
 * @doc	EXTERNAL STRUCTURE
 *
 * @types MMTIME | General purpose structure for timing information.
 *
 * @field WORD | wType | Specifies the type of the union.
 *     @flag TIME_MS | Time counted in milliseconds.
 *     @flag TIME_SAMPLES | Number of wave samples.
 *     @flag TIME_BYTES | Current byte offset.
 *     @flag TIME_SMPTE | SMPTE time.
 *     @flag TIME_MIDI | MIDI time.
 *
 * @union u |  The contents of the union.
 *
 * @field DWORD | ms | Milliseconds.  Used when <e MMTIME.wType> is TIME_MS.
 *
 * @field DWORD | sample | Samples.  Used when <e MMTIME.wType> is 
 *  TIME_SAMPLES.
 *
 * @field DWORD | cb | Byte count.  Used when <e MMTIME.wType> is TIME_BYTES.
 *
 * @struct smpte | SMPTE time.  Used when <e MMTIME.wType> is TIME_SMPTE.
 *
 * @field BYTE | hour | Hours.
 *
 * @field BYTE | min | Minutes.
 *
 * @field BYTE | sec | Seconds.
 *
 * @field BYTE | frame | Frames.
 *
 * @field BYTE | fps | Frames per second (24, 25, 29(30 drop) or 30).
 *
 * @field BYTE | dummy | Dummy byte for alignment.
 *
 * @end 
 *
 * @struct midi | MIDI time. Used when <e wType> is TIME_MIDI.
 *
 * @field DWORD | songptrpos | Song pointer position.
 *
 * @end 
 *
 * @end 
 * 
 * @tagname mmtime_tag
 * 
 * @othertype MMTIME FAR * | LPMMTIME | Far pointer to an <t MMTIME> structure.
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

/*  @doc    EXTERNAL
 *
 *  @msg    WM_SYSCOMMAND | This message is sent when the user selects
 *          a command from the System menu, when the user selects the
 *          minimize or maximize box, or when the screen
 *          saver is preparing to blank the screen.
 *          
 *  @parm   WORD | wParam | Specifies the type of system command. Windows
 *          defines a series of system-command types. The Multimedia 
 *          extensions add the following system-command type:
 *
 *  @flag   SC_SCREENSAVE | Screen saver will be invoked. Return a nonzero
 *          value to prevent the screen saver from being invoked; otherwise,
 *          pass the message to <f DefWindowProc>.
 *
 *  @parm   DWORD | lParam | Not used with the SC_SCREENSAVE command.
 *
 * @rdesc Depends on system-command type.
 *
 * @comm Refer to the Windows SDK documentation for a description of the
 * other WM_SYSCOMMAND command types.
 */


