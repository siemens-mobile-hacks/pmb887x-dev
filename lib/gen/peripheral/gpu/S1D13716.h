#pragma once

#include <bitops.h> // IWYU pragma: export

// S1D13716
// Epson S1D13716 Mobile Graphics Engine
/* Product Information */
#define	S1D13716_PRODUCT_INFO											0x0000
#define	S1D13716_PRODUCT_INFO_REVISION_CODE								GENMASK(1, 0)			 // Revision Code (read only)
#define	S1D13716_PRODUCT_INFO_REVISION_CODE_SHIFT						0
#define	S1D13716_PRODUCT_INFO_PRODUCT_CODE								GENMASK(7, 2)			 // Product Code (read only)
#define	S1D13716_PRODUCT_INFO_PRODUCT_CODE_SHIFT						2

/* Display Buffer Size (read only) */
#define	S1D13716_DISP_BUF_SIZE											0x0001

/* PLL setting, low byte; the firmware writes E6h, which gives 52 MHz from 32768 Hz with the S1D13719 formula */
#define	S1D13716_PLL_0													0x0010
#define	S1D13716_PLL_0_V_DIVIDER										GENMASK(1, 0)			 // V-Divider
#define	S1D13716_PLL_0_V_DIVIDER_SHIFT									0
#define	S1D13716_PLL_0_L_COUNTER_LOW									GENMASK(7, 2)			 // L-Counter, bits 5-0
#define	S1D13716_PLL_0_L_COUNTER_LOW_SHIFT								2

/* PLL setting, high byte; the firmware writes C1h */
#define	S1D13716_PLL_1													0x0011
#define	S1D13716_PLL_1_L_COUNTER_HIGH									GENMASK(3, 0)			 // L-Counter, bits 9-6
#define	S1D13716_PLL_1_L_COUNTER_HIGH_SHIFT								0
#define	S1D13716_PLL_1_N_COUNTER										GENMASK(7, 4)			 // N-Counter
#define	S1D13716_PLL_1_N_COUNTER_SHIFT									4

/* PLL setting; function unknown, the firmware writes 20h */
#define	S1D13716_PLL_2													0x0012

/* Clock control; 0 while the PLL is set up, 11h in operation, 10h in sleep */
#define	S1D13716_CLK_CTRL_0												0x0014
#define	S1D13716_CLK_CTRL_0_UNK0										BIT(0)					 // Function unknown
#define	S1D13716_CLK_CTRL_0_UNK4										BIT(4)					 // Function unknown

/* LCD interface type and I2C clock */
#define	S1D13716_CLK_CTRL_1												0x0015
#define	S1D13716_CLK_CTRL_1_LCD_TYPE									GENMASK(2, 0)			 // LCD interface type; the firmware uses 1 to 3 on revision 2, 0 and 1 on the others
#define	S1D13716_CLK_CTRL_1_LCD_TYPE_SHIFT								0
#define	S1D13716_CLK_CTRL_1_I2C_CLK										GENMASK(6, 3)			 // I2C clock setting; the firmware uses 2, 4 and 8
#define	S1D13716_CLK_CTRL_1_I2C_CLK_SHIFT								3

/* Function unknown, the firmware writes 0 after the PLL setting */
#define	S1D13716_UNK_0016												0x0016

/* Power control; the firmware writes 01h, 05h, waits for the PLL and writes 04h, sleep goes 05h, 01h */
#define	S1D13716_POWER_CTRL												0x0018
#define	S1D13716_POWER_CTRL_UNK0										BIT(0)					 // Set in sleep
#define	S1D13716_POWER_CTRL_UNK2										BIT(2)					 // Set with the PLL running

/* Memory address, bits 7-0 */
#define	S1D13716_MEM_ADDR_0												0x0020

/* Memory address, bits 15-8 */
#define	S1D13716_MEM_ADDR_1												0x0021

/* Memory address, bits 23-16 */
#define	S1D13716_MEM_ADDR_2												0x0022

/* Memory access port; the address increments with every byte of a burst */
#define	S1D13716_MEM_PORT												0x0028

/* LCD Interface Frame Transfer */
#define	S1D13716_LCD_IF_FRAME_TRANSFER									0x003A
#define	S1D13716_LCD_IF_FRAME_TRANSFER_TRIGGER							BIT(0)					 // LCD Interface Frame Transfer Trigger

/* LCD interface configuration; the firmware takes every field from the panel descriptor */
#define	S1D13716_LCD_IF_CFG												0x0048
#define	S1D13716_LCD_IF_CFG_UNK0										BIT(0)					 // Function unknown, 0 for every supported panel
#define	S1D13716_LCD_IF_CFG_UNK1										BIT(1)					 // Function unknown
#define	S1D13716_LCD_IF_CFG_UNK2										BIT(2)					 // Function unknown
#define	S1D13716_LCD_IF_CFG_UNK4										BIT(4)					 // Function unknown
#define	S1D13716_LCD_IF_CFG_UNK5										GENMASK(6, 5)			 // Function unknown
#define	S1D13716_LCD_IF_CFG_UNK5_SHIFT									5

/* Host bypass and LCD output; the firmware writes 03h before it uses the bypass */
#define	S1D13716_LCD_CTRL												0x004C
#define	S1D13716_LCD_CTRL_UNK0											GENMASK(1, 0)			 // Function unknown
#define	S1D13716_LCD_CTRL_UNK0_SHIFT									0
#define	S1D13716_LCD_CTRL_OUTPUT_EN										BIT(6)					 // LCD output enable

/* GPIO configuration; the firmware writes 03h in operation and 0 in sleep */
#define	S1D13716_GPIO_CFG												0x0060
#define	S1D13716_GPIO_CFG_GPIO0											BIT(0)					 // GPIO0 direction: 0 = Input, 1 = Output
#define	S1D13716_GPIO_CFG_GPIO1											BIT(1)					 // GPIO1 direction: 0 = Input, 1 = Output

/* GPIO level */
#define	S1D13716_GPIO_STATUS											0x0064
#define	S1D13716_GPIO_STATUS_GPIO0										BIT(0)					 // GPIO0; the firmware switches the camera power with it
#define	S1D13716_GPIO_STATUS_GPIO1										BIT(1)					 // GPIO1; the firmware releases the camera reset with 1

/* Function unknown; 06h while the camera is powered, 04h otherwise */
#define	S1D13716_UNK_0072												0x0072
#define	S1D13716_UNK_0072_UNK1											BIT(1)					 // Function unknown
#define	S1D13716_UNK_0072_UNK2											BIT(2)					 // Function unknown

/* Camera I2C master control and status */
#define	S1D13716_I2C_CTRL												0x0080
#define	S1D13716_I2C_CTRL_NACK											BIT(1)					 // The sent byte was not acknowledged (read only)
#define	S1D13716_I2C_CTRL_BUSY											BIT(3)					 // Transfer in progress (read only)
#define	S1D13716_I2C_CTRL_RX_NACK										BIT(6)					 // The firmware drops a received byte when the bit reads 1; on the S1D13732 it answers the byte with NACK
#define	S1D13716_I2C_CTRL_TRANSFER_EN									BIT(7)					 // Transfer enable

/* Camera I2C transfer start */
#define	S1D13716_I2C_START												0x0082
#define	S1D13716_I2C_START_TRANSFER										BIT(0)					 // Start a byte transfer
#define	S1D13716_I2C_START_RECEIVE										BIT(1)					 // Receive a byte instead of sending one
#define	S1D13716_I2C_START_LAST											BIT(2)					 // Set with the last received byte

/* Camera I2C bus condition of the next byte */
#define	S1D13716_I2C_CONDITION											0x0084
#define	S1D13716_I2C_CONDITION_EN										BIT(0)					 // Add a bus condition to the byte
#define	S1D13716_I2C_CONDITION_TYPE										BIT(1)					 // Bus condition of the byte
#define	S1D13716_I2C_CONDITION_TYPE_STOP								0x0
#define	S1D13716_I2C_CONDITION_TYPE_START								0x2
#define	S1D13716_I2C_CONDITION_WITHOUT_BYTE								BIT(2)					 // The firmware sets it alone for the data bytes and together with a STOP to end a failed transaction

/* Camera I2C received byte */
#define	S1D13716_I2C_RX_DATA											0x0086

/* Camera I2C byte to send */
#define	S1D13716_I2C_TX_DATA											0x0088

/* Camera Clock Setting */
#define	S1D13716_CAMERA_CLK												0x0100
#define	S1D13716_CAMERA_CLK_DIVIDE_SEL									GENMASK(3, 0)			 // Camera Clock Divide Select
#define	S1D13716_CAMERA_CLK_DIVIDE_SEL_SHIFT							0

/* Camera signal setting; the firmware takes it from the sensor descriptor */
#define	S1D13716_CAMERA_SIGNAL											0x0102
#define	S1D13716_CAMERA_SIGNAL_VALUE									GENMASK(4, 0)			 // Camera signal polarity and data format
#define	S1D13716_CAMERA_SIGNAL_VALUE_SHIFT								0

/* Camera clock output */
#define	S1D13716_CAMERA_CLK_OUTPUT										0x0104
#define	S1D13716_CAMERA_CLK_OUTPUT_EN									BIT(0)					 // Camera clock output enable

/* Camera control; 18h after setup, then the firmware changes bits 1 to 3 */
#define	S1D13716_CAMERA_CTRL											0x0108
#define	S1D13716_CAMERA_CTRL_UNK1										BIT(1)					 // Set to start the view and the capture
#define	S1D13716_CAMERA_CTRL_UNK2										BIT(2)					 // Set together with bit 1 for continuous JPEG encoding, cleared to end it
#define	S1D13716_CAMERA_CTRL_UNK3										BIT(3)					 // Cleared to start, set to stop
#define	S1D13716_CAMERA_CTRL_UNK4										BIT(4)					 // Function unknown

/* Resize Control */
#define	S1D13716_RESIZE_CTRL											0x0202
#define	S1D13716_RESIZE_CTRL_EN											BIT(0)					 // Resizer Enable
#define	S1D13716_RESIZE_CTRL_UNK3										BIT(3)					 // Function unknown, set for continuous JPEG encoding
#define	S1D13716_RESIZE_CTRL_SW_RESET									BIT(7)					 // Resizer Software Reset

/* Resize Start X Position, bits 7-0 */
#define	S1D13716_RESIZE_START_X_POS_0									0x0204

/* Resize Start X Position, bits 9-8 */
#define	S1D13716_RESIZE_START_X_POS_1									0x0205
#define	S1D13716_RESIZE_START_X_POS_1_VALUE								GENMASK(1, 0)			 // Resize Start X Position, bits 9-8
#define	S1D13716_RESIZE_START_X_POS_1_VALUE_SHIFT						0

/* Resize Start Y Position, bits 7-0 */
#define	S1D13716_RESIZE_START_Y_POS_0									0x0206

/* Resize Start Y Position, bits 9-8 */
#define	S1D13716_RESIZE_START_Y_POS_1									0x0207
#define	S1D13716_RESIZE_START_Y_POS_1_VALUE								GENMASK(1, 0)			 // Resize Start Y Position, bits 9-8
#define	S1D13716_RESIZE_START_Y_POS_1_VALUE_SHIFT						0

/* Resize End X Position, bits 7-0 */
#define	S1D13716_RESIZE_END_X_POS_0										0x0208

/* Resize End X Position, bits 9-8 */
#define	S1D13716_RESIZE_END_X_POS_1										0x0209
#define	S1D13716_RESIZE_END_X_POS_1_VALUE								GENMASK(1, 0)			 // Resize End X Position, bits 9-8
#define	S1D13716_RESIZE_END_X_POS_1_VALUE_SHIFT							0

/* Resize End Y Position, bits 7-0 */
#define	S1D13716_RESIZE_END_Y_POS_0										0x020A

/* Resize End Y Position, bits 9-8 */
#define	S1D13716_RESIZE_END_Y_POS_1										0x020B
#define	S1D13716_RESIZE_END_Y_POS_1_VALUE								GENMASK(1, 0)			 // Resize End Y Position, bits 9-8
#define	S1D13716_RESIZE_END_Y_POS_1_VALUE_SHIFT							0

/* Resize Scaling Rate; the output is the window size divided by this value */
#define	S1D13716_RESIZE_SCALING_RATE									0x020C
#define	S1D13716_RESIZE_SCALING_RATE_VALUE								GENMASK(5, 0)			 // Resize Scaling Rate
#define	S1D13716_RESIZE_SCALING_RATE_VALUE_SHIFT						0

/* Function unknown, the firmware writes 1 before it enables the resizer */
#define	S1D13716_UNK_0210												0x0210

/* Buffer address, bits 7-0; 2800h with two JPEG buffers of 1400h bytes, else 0 */
#define	S1D13716_UNK_0224												0x0224

/* Buffer address, bits 15-8 */
#define	S1D13716_UNK_0225												0x0225

/* Buffer address, bit 16 */
#define	S1D13716_UNK_0226												0x0226
#define	S1D13716_UNK_0226_VALUE											BIT(0)					 // Buffer address, bit 16

/* First of two 9-bit values the firmware sets before a frame transfer, bits 7-0 */
#define	S1D13716_UNK_0228												0x0228

/* First of two 9-bit values, bit 8 */
#define	S1D13716_UNK_0229												0x0229
#define	S1D13716_UNK_0229_VALUE											BIT(0)					 // Bit 8

/* Second of two 9-bit values, bits 7-0 */
#define	S1D13716_UNK_022A												0x022A

/* Second of two 9-bit values, bit 8 */
#define	S1D13716_UNK_022B												0x022B
#define	S1D13716_UNK_022B_VALUE											BIT(0)					 // Bit 8

/* LCD frame start address, bits 7-0 */
#define	S1D13716_LCD_START_ADDR_0										0x0240

/* LCD frame start address, bits 15-8 */
#define	S1D13716_LCD_START_ADDR_1										0x0241

/* LCD frame start address, bit 16 */
#define	S1D13716_LCD_START_ADDR_2										0x0242
#define	S1D13716_LCD_START_ADDR_2_VALUE									BIT(0)					 // LCD frame start address, bit 16

/* LCD frame width in pixels minus 1 */
#define	S1D13716_LCD_WIDTH												0x0244

/* LCD frame height in lines minus 1 */
#define	S1D13716_LCD_HEIGHT												0x0246

/* JPEG double buffer */
#define	S1D13716_JPEG_DOUBLE_BUF										0x0250
#define	S1D13716_JPEG_DOUBLE_BUF_EN										BIT(0)					 // Encode into two buffers in turn
#define	S1D13716_JPEG_DOUBLE_BUF_READY_BUF								BIT(1)					 // Index of the buffer with the finished picture (read only)

/* Start address of the second JPEG buffer, bits 7-0 */
#define	S1D13716_JPEG_BUF_1_START_ADDR_0								0x0252

/* Start address of the second JPEG buffer, bits 15-8 */
#define	S1D13716_JPEG_BUF_1_START_ADDR_1								0x0253

/* Start address of the second JPEG buffer, bit 16 */
#define	S1D13716_JPEG_BUF_1_START_ADDR_2								0x0254
#define	S1D13716_JPEG_BUF_1_START_ADDR_2_VALUE							BIT(0)					 // Start address of the second JPEG buffer, bit 16

/* Interrupt Status, writing 1 clears a flag */
#define	S1D13716_INT_STATUS												0x0300
#define	S1D13716_INT_STATUS_LCD_FRAME_END								BIT(1)					 // The frame transfer to the LCD is finished
#define	S1D13716_INT_STATUS_UNK3										BIT(3)					 // Function unknown; the firmware waits for it together with the JPEG flags

/* Interrupt Control */
#define	S1D13716_INT_CTRL												0x0302
#define	S1D13716_INT_CTRL_LCD_FRAME_END_EN								BIT(1)					 // LCD frame transfer end interrupt enable
#define	S1D13716_INT_CTRL_UNK3											BIT(3)					 // Function unknown, enable of INT_STATUS bit 3

/* JPEG Control */
#define	S1D13716_JPEG_CTRL												0x0800
#define	S1D13716_JPEG_CTRL_MODULE_EN									BIT(0)					 // JPEG Module Enable
#define	S1D13716_JPEG_CTRL_SW_RESET										BIT(7)					 // JPEG Software Reset

/* JPEG Status Flag, bits 7-0; writing 1 clears a flag */
#define	S1D13716_JPEG_STATUS_FLAG_0										0x0802
#define	S1D13716_JPEG_STATUS_FLAG_0_CODEC_INT_FLAG						BIT(1)					 // JPEG Codec Interrupt Flag, cleared by reading JPEG_CODEC_OP_STATUS
#define	S1D13716_JPEG_STATUS_FLAG_0_LINE_BUF_OVERFLOW_FLAG				BIT(2)					 // JPEG Line Buffer Overflow Flag
#define	S1D13716_JPEG_STATUS_FLAG_0_DECODE_COMPLETE_FLAG				BIT(5)					 // JPEG Decode Complete Flag

/* JPEG Status Flag, bits 15-8; writing 1 clears a flag */
#define	S1D13716_JPEG_STATUS_FLAG_1										0x0804
#define	S1D13716_JPEG_STATUS_FLAG_1_ENCODE_SIZE_LIMIT_VIOLATION_FLAG	BIT(3)					 // JPEG Encode Size Limit Violation Flag

/* JPEG Interrupt Control, bits 7-0 */
#define	S1D13716_JPEG_INT_CTRL_0										0x080A
#define	S1D13716_JPEG_INT_CTRL_0_CODEC_INT_EN							BIT(1)					 // JPEG Codec Interrupt Enable
#define	S1D13716_JPEG_INT_CTRL_0_LINE_BUF_OVERFLOW_INT_EN				BIT(2)					 // JPEG Line Buffer Overflow Interrupt Enable
#define	S1D13716_JPEG_INT_CTRL_0_DECODE_COMPLETE_INT_EN					BIT(5)					 // JPEG Decode Complete Interrupt Enable

/* JPEG Interrupt Control, bits 15-8 */
#define	S1D13716_JPEG_INT_CTRL_1										0x080C
#define	S1D13716_JPEG_INT_CTRL_1_ENCODE_SIZE_LIMIT_VIOLATION_INT_EN		BIT(3)					 // JPEG Encode Size Limit Violation Interrupt Enable

/* JPEG Code Start/Stop Control */
#define	S1D13716_JPEG_CODE_START_STOP_CTRL								0x0810
#define	S1D13716_JPEG_CODE_START_STOP_CTRL_START						BIT(0)					 // JPEG Start/Stop Control

/* JPEG FIFO; the host writes the JPEG file here for decoding */
#define	S1D13716_JPEG_FIFO_READ_WRITE									0x081A

/* Encode Size Result in bytes, bits 7-0 */
#define	S1D13716_ENCODE_SIZE_RESULT_0									0x081C

/* Encode Size Result, bits 15-8 */
#define	S1D13716_ENCODE_SIZE_RESULT_1									0x081D

/* Encode Size Result, bits 23-16 */
#define	S1D13716_ENCODE_SIZE_RESULT_2									0x081E

/* Encode Size Limit in 16-bit words, bits 7-0 */
#define	S1D13716_ENCODE_SIZE_LIMIT_0									0x0820

/* Encode Size Limit, bits 15-8 */
#define	S1D13716_ENCODE_SIZE_LIMIT_1									0x0821

/* JPEG File Size in bytes, bits 7-0 */
#define	S1D13716_JPEG_FILE_SIZE_0										0x0822

/* JPEG File Size, bits 15-8 */
#define	S1D13716_JPEG_FILE_SIZE_1										0x0823

/* JPEG File Size, bits 23-16 */
#define	S1D13716_JPEG_FILE_SIZE_2										0x0824

/* Operation Mode Setting */
#define	S1D13716_JPEG_CODEC_OP_MODE										0x1000
#define	S1D13716_JPEG_CODEC_OP_MODE_YUV_FORMAT							GENMASK(1, 0)			 // JPEG Codec YUV Format
#define	S1D13716_JPEG_CODEC_OP_MODE_YUV_FORMAT_SHIFT					0
#define	S1D13716_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV444					0x0
#define	S1D13716_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV422					0x1
#define	S1D13716_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV420					0x2
#define	S1D13716_JPEG_CODEC_OP_MODE_YUV_FORMAT_YUV411					0x3
#define	S1D13716_JPEG_CODEC_OP_MODE_DECODE								BIT(2)					 // JPEG Codec Operation: 0 = Encode, 1 = Decode
#define	S1D13716_JPEG_CODEC_OP_MODE_MARKER_INSERT_EN					BIT(3)					 // JPEG Codec Marker Insert Enable: 0 = Marker not inserted, 1 = Marker inserted

/* Command Setting */
#define	S1D13716_JPEG_CODEC_CMD											0x1002
#define	S1D13716_JPEG_CODEC_CMD_OP_START								BIT(0)					 // JPEG Codec Operation Start (write only)
#define	S1D13716_JPEG_CODEC_CMD_SW_RESET								BIT(7)					 // JPEG Codec Software Reset (write only)

/* JPEG Operation Status */
#define	S1D13716_JPEG_CODEC_OP_STATUS									0x1004
#define	S1D13716_JPEG_CODEC_OP_STATUS_BUSY								BIT(0)					 // JPEG Codec Operation Status: 0 = Idle, 1 = Busy (read only)

/* Quantization Table Number */
#define	S1D13716_JPEG_CODEC_QUANT_TABLE_NUM								0x1006
#define	S1D13716_JPEG_CODEC_QUANT_TABLE_NUM_COLOR_1_TABLE				BIT(0)					 // JPEG Codec Color 1 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13716_JPEG_CODEC_QUANT_TABLE_NUM_COLOR_2_TABLE				BIT(1)					 // JPEG Codec Color 2 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13716_JPEG_CODEC_QUANT_TABLE_NUM_COLOR_3_TABLE				BIT(2)					 // JPEG Codec Color 3 Table: 0 = No.0 table, 1 = No.1 table

/* Huffman Table Number */
#define	S1D13716_JPEG_CODEC_HUFFMAN_TABLE_NUM							0x1008
#define	S1D13716_JPEG_CODEC_HUFFMAN_TABLE_NUM_DC_COLOR_1_TABLE			BIT(0)					 // JPEG Codec DC Color 1 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13716_JPEG_CODEC_HUFFMAN_TABLE_NUM_AC_COLOR_1_TABLE			BIT(1)					 // JPEG Codec AC Color 1 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13716_JPEG_CODEC_HUFFMAN_TABLE_NUM_DC_COLOR_2_TABLE			BIT(2)					 // JPEG Codec DC Color 2 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13716_JPEG_CODEC_HUFFMAN_TABLE_NUM_AC_COLOR_2_TABLE			BIT(3)					 // JPEG Codec AC Color 2 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13716_JPEG_CODEC_HUFFMAN_TABLE_NUM_DC_COLOR_3_TABLE			BIT(4)					 // JPEG Codec DC Color 3 Table: 0 = No.0 table, 1 = No.1 table
#define	S1D13716_JPEG_CODEC_HUFFMAN_TABLE_NUM_AC_COLOR_3_TABLE			BIT(5)					 // JPEG Codec AC Color 3 Table: 0 = No.0 table, 1 = No.1 table

/* DRI Setting 0 */
#define	S1D13716_JPEG_CODEC_DRI_0										0x100A
#define	S1D13716_JPEG_CODEC_DRI_0_VALUE									GENMASK(7, 0)			 // JPEG Codec DRI Value, high bits
#define	S1D13716_JPEG_CODEC_DRI_0_VALUE_SHIFT							0

/* DRI Setting 1 */
#define	S1D13716_JPEG_CODEC_DRI_1										0x100C
#define	S1D13716_JPEG_CODEC_DRI_1_VALUE									GENMASK(7, 0)			 // JPEG Codec DRI Value, low bits
#define	S1D13716_JPEG_CODEC_DRI_1_VALUE_SHIFT							0

/* Vertical Pixel Size 0 */
#define	S1D13716_JPEG_CODEC_V_PIX_SIZE_0								0x100E
#define	S1D13716_JPEG_CODEC_V_PIX_SIZE_0_VALUE							GENMASK(7, 0)			 // JPEG Codec Y Pixel Size, high bits
#define	S1D13716_JPEG_CODEC_V_PIX_SIZE_0_VALUE_SHIFT					0

/* Vertical Pixel Size 1 */
#define	S1D13716_JPEG_CODEC_V_PIX_SIZE_1								0x1010
#define	S1D13716_JPEG_CODEC_V_PIX_SIZE_1_VALUE							GENMASK(7, 0)			 // JPEG Codec Y Pixel Size, low bits
#define	S1D13716_JPEG_CODEC_V_PIX_SIZE_1_VALUE_SHIFT					0

/* Horizontal Pixel Size 0 */
#define	S1D13716_JPEG_CODEC_H_PIX_SIZE_0								0x1012
#define	S1D13716_JPEG_CODEC_H_PIX_SIZE_0_VALUE							GENMASK(7, 0)			 // JPEG Codec X Pixel Size, high bits
#define	S1D13716_JPEG_CODEC_H_PIX_SIZE_0_VALUE_SHIFT					0

/* Horizontal Pixel Size 1 */
#define	S1D13716_JPEG_CODEC_H_PIX_SIZE_1								0x1014
#define	S1D13716_JPEG_CODEC_H_PIX_SIZE_1_VALUE							GENMASK(7, 0)			 // JPEG Codec X Pixel Size, low bits
#define	S1D13716_JPEG_CODEC_H_PIX_SIZE_1_VALUE_SHIFT					0

/* RST Marker Operation Setting */
#define	S1D13716_JPEG_CODEC_RST_MARKER_OP								0x101C
#define	S1D13716_JPEG_CODEC_RST_MARKER_OP_VALUE							GENMASK(1, 0)			 // JPEG Codec RST Marker
#define	S1D13716_JPEG_CODEC_RST_MARKER_OP_VALUE_SHIFT					0
#define	S1D13716_JPEG_CODEC_RST_MARKER_OP_VALUE_OFF						0x0
#define	S1D13716_JPEG_CODEC_RST_MARKER_OP_VALUE_ERROR_DETECT			0x1
#define	S1D13716_JPEG_CODEC_RST_MARKER_OP_VALUE_DATA_REVISE				0x2

/* Quantization Table 0 */
#define	S1D13716_JPEG_QUANT_TABLE_0(n)									(0x1200 + ((n) * 0x2))
#define	S1D13716_JPEG_QUANT_TABLE_0_VALUE								GENMASK(7, 0)			 // JPEG Codec Quantization Table No.0 (write only)
#define	S1D13716_JPEG_QUANT_TABLE_0_VALUE_SHIFT							0

/* Quantization Table 1 */
#define	S1D13716_JPEG_QUANT_TABLE_1(n)									(0x1280 + ((n) * 0x2))
#define	S1D13716_JPEG_QUANT_TABLE_1_VALUE								GENMASK(7, 0)			 // JPEG Codec Quantization Table No.1 (write only)
#define	S1D13716_JPEG_QUANT_TABLE_1_VALUE_SHIFT							0

/* DC Huffman Table 0: number of codes of each length, 1 to 16 bits */
#define	S1D13716_JPEG_DC_HUFFMAN_0_COUNTS(n)							(0x1400 + ((n) * 0x2))
#define	S1D13716_JPEG_DC_HUFFMAN_0_COUNTS_VALUE							GENMASK(7, 0)			 // Number of codes (write only)
#define	S1D13716_JPEG_DC_HUFFMAN_0_COUNTS_VALUE_SHIFT					0

/* DC Huffman Table 0: symbols in the order of their codes */
#define	S1D13716_JPEG_DC_HUFFMAN_0_VALUES(n)							(0x1420 + ((n) * 0x2))
#define	S1D13716_JPEG_DC_HUFFMAN_0_VALUES_VALUE							GENMASK(7, 0)			 // Symbol (write only)
#define	S1D13716_JPEG_DC_HUFFMAN_0_VALUES_VALUE_SHIFT					0

/* AC Huffman Table 0: number of codes of each length, 1 to 16 bits */
#define	S1D13716_JPEG_AC_HUFFMAN_0_COUNTS(n)							(0x1440 + ((n) * 0x2))
#define	S1D13716_JPEG_AC_HUFFMAN_0_COUNTS_VALUE							GENMASK(7, 0)			 // Number of codes (write only)
#define	S1D13716_JPEG_AC_HUFFMAN_0_COUNTS_VALUE_SHIFT					0

/* AC Huffman Table 0: symbols in the order of their codes */
#define	S1D13716_JPEG_AC_HUFFMAN_0_VALUES(n)							(0x1460 + ((n) * 0x2))
#define	S1D13716_JPEG_AC_HUFFMAN_0_VALUES_VALUE							GENMASK(7, 0)			 // Symbol (write only)
#define	S1D13716_JPEG_AC_HUFFMAN_0_VALUES_VALUE_SHIFT					0

/* DC Huffman Table 1: number of codes of each length, 1 to 16 bits */
#define	S1D13716_JPEG_DC_HUFFMAN_1_COUNTS(n)							(0x1600 + ((n) * 0x2))
#define	S1D13716_JPEG_DC_HUFFMAN_1_COUNTS_VALUE							GENMASK(7, 0)			 // Number of codes (write only)
#define	S1D13716_JPEG_DC_HUFFMAN_1_COUNTS_VALUE_SHIFT					0

/* DC Huffman Table 1: symbols in the order of their codes */
#define	S1D13716_JPEG_DC_HUFFMAN_1_VALUES(n)							(0x1620 + ((n) * 0x2))
#define	S1D13716_JPEG_DC_HUFFMAN_1_VALUES_VALUE							GENMASK(7, 0)			 // Symbol (write only)
#define	S1D13716_JPEG_DC_HUFFMAN_1_VALUES_VALUE_SHIFT					0

/* AC Huffman Table 1: number of codes of each length, 1 to 16 bits */
#define	S1D13716_JPEG_AC_HUFFMAN_1_COUNTS(n)							(0x1640 + ((n) * 0x2))
#define	S1D13716_JPEG_AC_HUFFMAN_1_COUNTS_VALUE							GENMASK(7, 0)			 // Number of codes (write only)
#define	S1D13716_JPEG_AC_HUFFMAN_1_COUNTS_VALUE_SHIFT					0

/* AC Huffman Table 1: symbols in the order of their codes */
#define	S1D13716_JPEG_AC_HUFFMAN_1_VALUES(n)							(0x1660 + ((n) * 0x2))
#define	S1D13716_JPEG_AC_HUFFMAN_1_VALUES_VALUE							GENMASK(7, 0)			 // Symbol (write only)
#define	S1D13716_JPEG_AC_HUFFMAN_1_VALUES_VALUE_SHIFT					0
