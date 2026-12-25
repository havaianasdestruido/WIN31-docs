/*
 * CPL.D -- Autodoc for control panel messages
 *
 * Created 1/7/91 by UserEd
 */

/*****************************************************************************
 * @doc EXTERNAL DDK
 * 
 * @msg WM_CPL_LAUNCH | This message is sent to the Control Panel to request
 * that a control panel applet be opened.
 *
 * @parm WORD | wParam | Specifies the handle to the window of the application
 * sending the message. The WM_CPL_LAUNCHED notification message is sent to
 * this window.
 * 
 * @parm LONG | lParam | Specifies a far pointer to a string containing the
 * name of the applet to start. 
 * 
 * @rdesc The Control Panel returns TRUE if the applet was launched; otherwise,
 * it returns FALSE.
 *
 * @xref WM_CPL_LAUNCHED
 *
 * @comm The string referenced by <p lParam> must be contained in a global
 * memory block allocated with the GMEM_NOT_BANKED flag.
 ****************************************************************************/
 
/*****************************************************************************
 * @doc EXTERNAL DDK
 * 
 * @msg WM_CPL_LAUNCHED | This message is sent when a Control Panel applet
 * started using the WM_CPL_LAUNCH message ends.
 *
 * @parm WORD | wParam | Specifies whether the applet was started.
 * Set to TRUE if the applet was launched; otherwise, set to FALSE.
 * 
 * @parm LONG | lParam | Not used.
 * 
 * @xref WM_CPL_LAUNCH
 ****************************************************************************/


/* @doc EXTERNAL DDK
 * 
 * @api LONG | CPlApplet | This user-supplied function is the entry point 
 * for a control panel DLL.
 * 
 * @parm HWND | hCPlWnd | Specifies a handle to the main Control Panel
 * window.
 * 
 * @parm unsigned int | iMessage | Specifies the message being sent to the driver.
 * 
 * @parm LONG | lParam1 | Message-dependent parameter.
 * 
 * @parm LONG | lParam2 | Message-dependent parameter.
 *
 * @rdesc The return value is dependent on the message.
 *
 * @comm Use <p hCPlWnd> for dialog boxes or other
 * windows that require a handle to a parent window.
 */



/* @doc EXTERNAL DDK STRUCTURE
 * 
 * @types CPLINFO | The <t CPLINFO> structure contains resource information
 * and a user-defined value for a Multimedia Control Panel applet.
 * 
 * @field int | idIcon | Specifies an icon resource ID for the applet icon.
 * This icon is displayed in the Control Panel window.
 *
 * @field int | idName | Specifies a string resource ID for the applet name.
 * The name is the short string displayed below the applet icon in the
 * Control Panel window. The name is also displayed in the Settings menu of
 * Control Panel.
 * 
 * @field int | idInfo | Specifies a string resource ID for the applet description.
 * The description is the descriptive string displayed at the bottom of the
 * Control Panel window when the applet icon is selected.
 * 
 * @field LONG | lData | Specifies user-defined data for the applet.
 * 
 * @tagname tagCPLINFO
 * 
 * @othertype CPLINFO * | PCPLINFO | Near pointer to a <t CPLINFO> structure.
 *
 * @othertype CPLINFO FAR * | LPCPLINFO | Far pointer to a <t CPLINFO> structure.
 *
 */


/* @doc EXTERNAL DDK
 *
 * @msg CPL_INIT | This message prompts the control panel DLL to perform
 * any global initialization, especially memory allocation.
 * 
 * @parm LONG | lParam1 | Not used.
 * 
 * @parm LONG | lParam2 | Not used.
 * 
 * @rdesc Return TRUE if initialization is successful or FALSE otherwise.
 * If you return FALSE in response to this message, Control Panel
 * calls <f FreeLibrary> and ends any communication with the DLL.
 * 
 * @comm Since this is the only point at which you can signal an error
 * condition, you should perform any memory allocation in response to this
 * message. This message is sent immediately after the DLL is loaded.
 */

/* @doc EXTERNAL DDK
 * 
 * @msg CPL_GETCOUNT | This message prompts the control panel DLL to return
 * the number of control panel applets it services.
 * 
 * @parm LONG | lParam1 | Not used.
 * 
 * @parm LONG | lParam2 | Not used.
 * 
 * @rdesc Return the number of applets serviced by your DLL.
 *
 * @comm This message is sent immediately after the CPL_INIT message.
 */


/* @doc EXTERNAL DDK
 * 
 * @msg CPL_INQUIRE | This message prompts the control panel DLL to return
 * information about an applet.
 * 
 * @parm LONG | lParam1 | Specifies the applet number. This number ranges
 * from 0 to one less than the value returned in response to
 * the CPL_GETCOUNT message.
 * 
 * @parm LONG | lParam2 | Specifies a far pointer to a <t CPLINFO> structure.
 * The DLL should fill this structure with resource IDs for the applet
 * icon, short name, and description, as well as any user-defined value to
 * associate with the applet.
 * 
 * @rdesc Return value is not used.
 * 
 * @comm This message is sent once for each control panel applet serviced
 * by the DLL. The message is sent
 * immediately after the CPL_GETCOUNT message. You can use the switch block
 * for this message to do any applet-level initialization. Memory allocation
 * should be performed in response to the CPL_INIT message.
 */


/* @doc EXTERNAL DDK
 * 
 * @msg CPL_SELECT | This message is sent when a user selects the applet's
 * icon from the Multimedia Control Panel.
 * 
 * @parm LONG | lParam1 | Specifies the applet number.
 * 
 * @parm LONG | lParam2 | Specifies the user-defined value loaded into the applet's
 * <e CPLINFO.lData> field.
 * 
 * @rdesc Return value is not used.
 */


/* @DOC EXTERNAL DDK
 * 
 * @msg CPL_DBLCLK | This message is sent when a user double-clicks the applet's
 * icon from the Multimedia Control Panel.
 * 
 * @parm LONG | lParam1 | Specifies the applet number. This number ranges
 * from 0 to one less than the value returned in response to
 * the CPL_GETCOUNT message.
 * 
 * @parm LONG | lParam2 | Specifies the user-defined value loaded into the applet's
 * <e CPLINFO.lData> field.
 * 
 * @rdesc Return value is not used.
 *
 * @comm In response to this message, your DLL should display the applet's
 * dialog box.
 */


/* @doc EXTERNAL DDK
 * 
 * @msg CPL_STOP | This message is sent once for each applet when Control
 * Panel is exiting.
 * 
 * @parm LONG | lParam1 | Specifies the applet number. This number ranges
 * from 0 to one less than the value returned in response to
 * the CPL_GETCOUNT message.
 * 
 * @parm LONG | lParam2 | Specifies the user-defined value loaded into the applet's
 * <e CPLINFO.lData> field.
 * 
 * @rdesc Return value is not used.
 *
 * @comm In response to this message, your DLL should perform any applet-specific
 * cleanup.
 */


/* @doc EXTERNAL DDK
 * 
 * @msg CPL_EXIT | This message is sent once before Control Panel calls
 * <f FreeLibrary> on your DLL.
 * 
 * @parm LONG | lParam1 | Not used.
 * 
 * @parm LONG | lParam2 | Not used.
 * 
 * @rdesc  Not used.
 * 
 * @comm In response to this message, your DLL should free any memory
 * allocated and perform any global-level cleanup.
 */
