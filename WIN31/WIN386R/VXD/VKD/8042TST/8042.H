/******************************************************************************
 *   8042.H - Keyboard/Auxiliary 8042 Commands and Status Bits
 *****************************************************************************/

/* 8042 I/O Ports
 */
#define DATA_REG_8042           0x60    /* 8042 IBUF & OBUF must be empty*/
#define STATUS_REG_8042         0x64
#define COMMAND_REG_8042        0x64

/* 8042 Status Byte, Port 'K8042_STATUS_REG' Read
 */
#define PARITY_ERROR_8042       0x80
#define TIME_OUT_8042           0x40
#define AUX_OBUF_FULL_8042      0x20
#define INHIBIT_SWITCH_8042     0x10    /* 0 if in Password Lock mode */
#define CMD_DATA_8042           0x08
#define SYS_FLAG_8042           0x04
#define IBUF_FULL_8042          0x02    /* must be 0 before sending data */
#define OBUF_FULL_8042          0x01    /* must be 0 before sending data */

/* 8042 Command Byte, Port 'K8042_STATUS_REG' Read
 */
#define RES7_8042               0x80
#define XLATE_MODE_8042         0x40
#define DIS_AUX_8042            0x20
#define DIS_KBD_8042            0x10
#define RES3_8042               0x08
#define EN_AUX_INT_8042         0x02
#define EN_KBD_INT_8042         0x01

/* 8042 Commands
 */
#define READ_CMD_BYTE           0x20
#define WRITE_RAM_PSWD_STRT     0x73
#define WRITE_RAM_PSWD_STOP     0x74
#define WRITE_RAM_SCAN_EX1      0x76
#define WRITE_RAM_SCAN_EX2      0x77
#define WRITE_CMD_BYTE          0x60
#define TEST_PSWD_INST          0xa4
#define LOAD_SECURITY           0xa5    /* pswd must be in scan code format */
                                        /* following command, 8042 will     */
                                        /* input data from K8042_DATA_REG   */
                                        /* until a 0x0 is received -        */
                                        /* checksum NOT required.           */
#define ENABLE_SECURITY         0xa6
#define DISABLE_AUX_IFACE       0xa7
#define DISABLE_KBD_IFACE       0xad
#define WRITE_KBD_OBUF          0xd2

/* TEST_PSWD_INST Return Codes */
#define PSWD_INSTALLED          0xfa
#define PSWD_NOT_INSTALLED      0xf1
