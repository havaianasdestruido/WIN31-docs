/*****************************************************************************
 * @doc EXTERNAL STRUCTURE DDK
 * 
 * @types AUXCAPS | The <t AUXCAPS> structure describes the capabilities of an
 *   auxiliary output device.
 * 
 * @field WORD | wMid | Specifies a manufacturer ID for the device driver
 *   for the auxiliary audio device.  Currently defined IDs are:
 *     @flag MM_MICROSOFT | Drivers developed by Microsoft Corporation.
 * 
 * @field WORD | wPid | Specifies a product ID for the auxiliary audio device.
 *   Currently, no product IDs are defined for auxiliary audio devices.
 * 
 * @field VERSION | vDriverVersion | Specifies the version number of the
 *   device driver for the auxiliary audio device.  The high-order byte
 *   is the major version number, and the low-order byte is the minor version
 *   number.
 * 
 * @field char | szPname[MAXPNAMELEN] | Specifies the product name in a 
 *   NULL-terminated string.
 * 
 * @field WORD | wTechnology | Describes the type of the auxiliary audio 
 *   output according to one of the following flags:
 *     @flag AUXCAPS_CDAUDIO | Audio output from an internal CD-ROM drive.
 *     @flag AUXCAPS_AUXIN | Audio output from auxiliary input jacks.
 * 
 * @field DWORD | dwSupport | Describes optional functionality supported 
 *   by the auxiliary audio device.
 *     @flag AUXCAPS_VOLUME | Supports volume control.
 *     @flag AUXCAPS_LRVOLUME | Supports separate left and right volume 
 *       control.
 * 
 * @tagname auxcaps_tag
 * 
 * @othertype AUXCAPS FAR * | LPAUXCAPS | Far pointer to a <t AUXCAPS>
 *   structure.
 *
 * @comm If a device supports volume changes, the AUXCAPS_VOLUME flag will
 *   be set for the <e AUXCAPS.dwSupport> field.  If a device supports
 *   separate volume changes on the left and right channels, both the
 *   AUXCAPS_VOLUME and the AUXCAPS_LRVOLUME flags will be set for this
 *   field.
 ****************************************************************************/
