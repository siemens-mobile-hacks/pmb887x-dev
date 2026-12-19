#pragma once

#include <bitops.h> // IWYU pragma: export

// BRF6150
// Texas Instruments BRF6150 vendor-specific HCI commands
/* Dispatch the Palau transport command */
#define	BRF6150_PALAU_HCI_OPCODE								0xFC00

/* Set the Bluetooth address, most significant byte first */
#define	BRF6150_WRITE_BD_ADDR									0xFC06

/* Send an extended LMP frame */
#define	BRF6150_SEND_LMP_EXTENDED								0xFE00

/* Configure long packet buffers */
#define	BRF6150_LONG_BUFFERS_MODE								0xFE02

/* Configure AFH channel classification from packet statistics */
#define	BRF6150_SET_AFH_CLASSIFICATION_PARAMS					0xFE04
#define	BRF6150_SET_AFH_CLASSIFICATION_PARAMS_SAMPLE_CAP		GENMASK(15, 8)	 // Sample count for a statistics check
#define	BRF6150_SET_AFH_CLASSIFICATION_PARAMS_SAMPLE_CAP_SHIFT	8
#define	BRF6150_SET_AFH_CLASSIFICATION_PARAMS_MIN_SAMPLES		GENMASK(23, 16)	 // Minimum sample count per channel
#define	BRF6150_SET_AFH_CLASSIFICATION_PARAMS_MIN_SAMPLES_SHIFT	16
#define	BRF6150_SET_AFH_CLASSIFICATION_PARAMS_MIN_GOOD			GENMASK(31, 24)	 // Minimum good samples per channel (%)
#define	BRF6150_SET_AFH_CLASSIFICATION_PARAMS_MIN_GOOD_SHIFT	24

/* Override test mode power control */
#define	BRF6150_OVERRIDE_POWER									0xFE05

/* Select protocol mode */
#define	BRF6150_SET_PROTOCOL_MODE								0xFE06

/* Configure the ISLAND2 audio codec interface with a 14-byte record */
#define	BRF6150_WRITE_CODEC_CONFIG								0xFE08
#define	BRF6150_WRITE_CODEC_CONFIG_CLOCK_KHZ					GENMASK(15, 0)	 // PCM clock in kHz
#define	BRF6150_WRITE_CODEC_CONFIG_CLOCK_KHZ_SHIFT				0
#define	BRF6150_WRITE_CODEC_CONFIG_SLAVE						BIT(16)			 // Selects PCM slave mode (FFFFA5C8 bit 11, required by RESET_PCM_INTERFACE)
#define	BRF6150_WRITE_CODEC_CONFIG_UNK17						BIT(17)			 // Copied to FFFFA5C8 bits 12 and 13
#define	BRF6150_WRITE_CODEC_CONFIG_UNK24						GENMASK(28, 24)	 // Passed shifted left by 3 to the PCM clock setup at 0x24544
#define	BRF6150_WRITE_CODEC_CONFIG_UNK24_SHIFT					24

/* Set the completed packet acknowledgement threshold */
#define	BRF6150_SET_ACK_THRESHOLD								0xFE0A

/* Switch the RF profile and request recalibration if the selection changed */
#define	BRF6150_SET_RF_PROFILE									0xFE0B

/* Set five 32-bit settling times in microseconds, rounded up to slow clock ticks */
#define	BRF6150_SET_SETTLING_TIME								0xFE0C

/* Run ISLAND2 RF calibration in test mode */
#define	BRF6150_RF_CALIBRATION									0xFE0D

/* Write an I2C register */
#define	BRF6150_WRITE_I2C_REGISTER								0xFE0E

/* Read an I2C register */
#define	BRF6150_READ_I2C_REGISTER								0xFE0F

/* Configure synchronous audio connections */
#define	BRF6150_WRITE_SCO_CONFIG								0xFE10

/* Read synchronous audio connection settings */
#define	BRF6150_READ_SCO_CONFIG									0xFE11

/* Configure ISLAND2 power management */
#define	BRF6150_SET_POWER_MANAGEMENT							0xFE12

/* Read power consumption */
#define	BRF6150_READ_CONSUMPTION								0xFE13

/* Configure power consumption measurement, first part */
#define	BRF6150_SET_CONSUMPTION_1								0xFE14

/* Configure the general interface unit */
#define	BRF6150_CONFIGURE_GIU									0xFE15

/* Write ISLAND2 pull resistors for group 1 */
#define	BRF6150_SET_PULL_GROUP_1								0xFE16

/* Write ISLAND2 pull resistors for group 2 */
#define	BRF6150_SET_PULL_GROUP_2								0xFE17

/* Read ISLAND2 pull resistor settings */
#define	BRF6150_READ_PULL_RESISTORS								0xFE18

/* Run the RF bit error rate self-test */
#define	BRF6150_RF_BER_SELF_TEST								0xFE19

/* Enable maximum likelihood sequence estimation */
#define	BRF6150_ENABLE_MLSE										0xFE1A

/* Set the MLSE threshold */
#define	BRF6150_SET_MLSE_THRESHOLD								0xFE1B

/* Set crystal oscillator current levels */
#define	BRF6150_SET_XTAL_CURRENT								0xFE1C

/* Read the 20-byte controller status block */
#define	BRF6150_GET_SYSTEM_STATUS								0xFE1F
#define	BRF6150_GET_SYSTEM_STATUS_SW_MAJOR						GENMASK(7, 0)	 // Controller software major version
#define	BRF6150_GET_SYSTEM_STATUS_SW_MAJOR_SHIFT				0
#define	BRF6150_GET_SYSTEM_STATUS_SW_MINOR						GENMASK(15, 8)	 // Controller software minor version
#define	BRF6150_GET_SYSTEM_STATUS_SW_MINOR_SHIFT				8
#define	BRF6150_GET_SYSTEM_STATUS_CHIP_REV						GENMASK(23, 16)	 // Hardware revision
#define	BRF6150_GET_SYSTEM_STATUS_CHIP_REV_SHIFT				16
#define	BRF6150_GET_SYSTEM_STATUS_CHIP_MODE						GENMASK(31, 24)	 // Controller operating mode
#define	BRF6150_GET_SYSTEM_STATUS_CHIP_MODE_SHIFT				24
#define	BRF6150_GET_SYSTEM_STATUS_CHIP_MODE_PALAU				0x0
#define	BRF6150_GET_SYSTEM_STATUS_CHIP_MODE_TI					0x1000000
#define	BRF6150_GET_SYSTEM_STATUS_CHIP_MODE_BORNEO				0x4000000
#define	BRF6150_GET_SYSTEM_STATUS_CHIP_MODE_CAYMAN				0x5000000

/* Update two three-bit RF trim fields and their common low bit */
#define	BRF6150_SET_RF_TRIM										0xFE20

/* Adjust the controller temperature estimate */
#define	BRF6150_SET_TEMPERATURE_TRIM							0xFE21
#define	BRF6150_SET_TEMPERATURE_TRIM_OFFSET						GENMASK(15, 0)	 // Signed trim before scaling
#define	BRF6150_SET_TEMPERATURE_TRIM_OFFSET_SHIFT				0

/* Set MLSE automatic frequency control detector parameters */
#define	BRF6150_SET_MLSE_AFC									0xFE22

/* Configure H5 deep sleep */
#define	BRF6150_H5_DEEP_SLEEP									0xFE25

/* Configure H5 transport parameters */
#define	BRF6150_H5_PARAMETERS									0xFE26

/* Configure PCM loopback */
#define	BRF6150_SET_PCM_LOOPBACK								0xFE27

/* Enable or disable PCM loopback */
#define	BRF6150_ENABLE_PCM_LOOPBACK								0xFE28

/* Configure controller pins and interrupt routing */
#define	BRF6150_CONFIGURE_PIN_ROUTING							0xFE29

/* Configure the 0 dBm power level */
#define	BRF6150_CONFIGURE_0_DBM									0xFE2A

/* Set scheduler parameters including the reserved slot divisor */
#define	BRF6150_SET_SLOT_BUDGET									0xFE2B
#define	BRF6150_SET_SLOT_BUDGET_DIVISOR							GENMASK(23, 16)	 // Reserve 1600/N slots, N in 1..50
#define	BRF6150_SET_SLOT_BUDGET_DIVISOR_SHIFT					16

/* Set the minimum sleep duration */
#define	BRF6150_SET_MIN_SLEEP_TIME								0xFE2C

/* Run the second ISLAND2 calibration in test mode */
#define	BRF6150_RF_CALIBRATION_2								0xFE2D

/* Limit simultaneous voice connections */
#define	BRF6150_SET_MAX_VOICE_CONNECTIONS						0xFE2F
#define	BRF6150_SET_MAX_VOICE_CONNECTIONS_COUNT					GENMASK(7, 0)	 // Voice links, clamped to two
#define	BRF6150_SET_MAX_VOICE_CONNECTIONS_COUNT_SHIFT			0

/* Select power vectors by temperature and process, then refresh all eight links */
#define	BRF6150_SET_POWER_VECTOR								0xFE30
#define	BRF6150_SET_POWER_VECTOR_PROCESS						GENMASK(7, 0)	 // Process index from 0 to 2
#define	BRF6150_SET_POWER_VECTOR_PROCESS_SHIFT					0
#define	BRF6150_SET_POWER_VECTOR_TEMPERATURE					GENMASK(15, 8)	 // Temperature index from 0 to 4
#define	BRF6150_SET_POWER_VECTOR_TEMPERATURE_SHIFT				8
#define	BRF6150_SET_POWER_VECTOR_VECTOR							GENMASK(23, 16)	 // Power vector number from 1 to 15
#define	BRF6150_SET_POWER_VECTOR_VECTOR_SHIFT					16
#define	BRF6150_SET_POWER_VECTOR_TABLE							GENMASK(31, 24)	 // Power table selection
#define	BRF6150_SET_POWER_VECTOR_TABLE_SHIFT					24
#define	BRF6150_SET_POWER_VECTOR_TABLE_FIRST					0x0
#define	BRF6150_SET_POWER_VECTOR_TABLE_SECOND					0x1000000
#define	BRF6150_SET_POWER_VECTOR_TABLE_BOTH						0x2000000

/* Update extended self-test parameters */
#define	BRF6150_SET_SELF_TEST_PARAMS							0xFE31

/* Run the extended self-test */
#define	BRF6150_RUN_LONG_SELF_TEST								0xFE32

/* Configure power consumption measurement, second part */
#define	BRF6150_SET_CONSUMPTION_2								0xFE33

/* Limit simultaneous ACL connections */
#define	BRF6150_SET_MAX_ACL_LINKS								0xFE34
#define	BRF6150_SET_MAX_ACL_LINKS_COUNT							GENMASK(7, 0)	 // ACL links, clamped to seven
#define	BRF6150_SET_MAX_ACL_LINKS_COUNT_SHIFT					0

/* Report reference clock drift */
#define	BRF6150_REPORT_FREF_DRIFT								0xFE35

/* Report reference clock drift over temperature */
#define	BRF6150_REPORT_FREF_TEMP								0xFE36

/* Check the controller software version before patch download */
#define	BRF6150_START_VS_LOCK									0xFE37
#define	BRF6150_START_VS_LOCK_SW_MAJOR							GENMASK(7, 0)	 // Controller software major version
#define	BRF6150_START_VS_LOCK_SW_MAJOR_SHIFT					0
#define	BRF6150_START_VS_LOCK_SW_MINOR							GENMASK(15, 8)	 // Controller software minor version
#define	BRF6150_START_VS_LOCK_SW_MINOR_SHIFT					8

/* End the vendor command sequence */
#define	BRF6150_STOP_VS_LOCK									0xFE38

/* Reset controller hardware */
#define	BRF6150_HW_RESET										0xFE39

/* Calculate the ROM checksum */
#define	BRF6150_ROM_CHECKSUM									0xFE3A

/* Start a version-locked command package */
#define	BRF6150_START_LOCK_PACKAGE								0xFE3B

/* Configure counter thresholds and timers for AFH reassessment */
#define	BRF6150_SET_AFH_TRIGGER_PARAMS							0xFE3C
#define	BRF6150_SET_AFH_TRIGGER_PARAMS_WINDOW_A					GENMASK(7, 0)	 // Updates per window A
#define	BRF6150_SET_AFH_TRIGGER_PARAMS_WINDOW_A_SHIFT			0
#define	BRF6150_SET_AFH_TRIGGER_PARAMS_LIMIT_A					GENMASK(15, 8)	 // Trigger count for window A
#define	BRF6150_SET_AFH_TRIGGER_PARAMS_LIMIT_A_SHIFT			8
#define	BRF6150_SET_AFH_TRIGGER_PARAMS_WINDOW_B					GENMASK(23, 16)	 // Updates per window B
#define	BRF6150_SET_AFH_TRIGGER_PARAMS_WINDOW_B_SHIFT			16
#define	BRF6150_SET_AFH_TRIGGER_PARAMS_LIMIT_B					GENMASK(31, 24)	 // Trigger count for window B
#define	BRF6150_SET_AFH_TRIGGER_PARAMS_LIMIT_B_SHIFT			24

/* Configure UART transport */
#define	BRF6150_UART_CONFIGURATION								0xFE3D

/* Synchronize scanning with the host */
#define	BRF6150_SCAN_SYNC_TO_HOST								0xFE3E

/* Adjust the signed three-bit trim in RF register 0x65 */
#define	BRF6150_ADJUST_RF_TRIM									0xFE3F

/* Select chip mode 5 (Cayman) and post event 0x493 */
#define	BRF6150_SET_CAYMAN_MODE									0xFE40

/* Read the link byte at offset 0x8C by connection handle */
#define	BRF6150_READ_LINK_STATE									0xFE41

/* Update a pair of ACL slot limits for the selected slot budget */
#define	BRF6150_SET_ACL_FREE_MAX_SLOTS_PARAMS					0xFE42
#define	BRF6150_SET_ACL_FREE_MAX_SLOTS_PARAMS_BUDGET			GENMASK(15, 8)	 // Available slots (4, 6, 8 or 10)
#define	BRF6150_SET_ACL_FREE_MAX_SLOTS_PARAMS_BUDGET_SHIFT		8
#define	BRF6150_SET_ACL_FREE_MAX_SLOTS_PARAMS_MAX_SLOTS			GENMASK(23, 16)	 // Maximum packet slots (1, 3 or 5)
#define	BRF6150_SET_ACL_FREE_MAX_SLOTS_PARAMS_MAX_SLOTS_SHIFT	16
#define	BRF6150_SET_ACL_FREE_MAX_SLOTS_PARAMS_FIRST				GENMASK(31, 24)	 // First of two slot limits
#define	BRF6150_SET_ACL_FREE_MAX_SLOTS_PARAMS_FIRST_SHIFT		24

/* Update eight power levels, preserving entries set to 0xFF */
#define	BRF6150_WRITE_POWER_VECTOR								0xFE43

/* Reset the PCM interface in slave mode and restore channel enables */
#define	BRF6150_RESET_PCM_INTERFACE								0xFE44

/* Configure AFH pattern detection, thresholds and timing for HV1 voice links */
#define	BRF6150_SET_AFH_HV1_PARAMS								0xFE45
#define	BRF6150_SET_AFH_HV1_PARAMS_ENABLE						GENMASK(7, 0)	 // Nonzero enables pattern detection
#define	BRF6150_SET_AFH_HV1_PARAMS_ENABLE_SHIFT					0
#define	BRF6150_SET_AFH_HV1_PARAMS_SPAN							GENMASK(15, 8)	 // Distance between bad channels
#define	BRF6150_SET_AFH_HV1_PARAMS_SPAN_SHIFT					8
#define	BRF6150_SET_AFH_HV1_PARAMS_MAX_GOOD						GENMASK(23, 16)	 // Maximum good channels in the span
#define	BRF6150_SET_AFH_HV1_PARAMS_MAX_GOOD_SHIFT				16
#define	BRF6150_SET_AFH_HV1_PARAMS_MARGIN						GENMASK(31, 24)	 // Margin in channels around the span
#define	BRF6150_SET_AFH_HV1_PARAMS_MARGIN_SHIFT					24

/* Select chip mode 4 (Borneo) and configure the requested GPIO paths */
#define	BRF6150_SET_BORNEO_MODE									0xFEA1

/* Read a hardware register */
#define	BRF6150_READ_HW_REGISTER								0xFF00
#define	BRF6150_READ_HW_REGISTER_ADDRESS						GENMASK(31, 0)	 // Hardware register address
#define	BRF6150_READ_HW_REGISTER_ADDRESS_SHIFT					0

/* Write a 16-bit value to a hardware register */
#define	BRF6150_WRITE_HW_REGISTER								0xFF01
#define	BRF6150_WRITE_HW_REGISTER_ADDRESS						GENMASK(31, 0)	 // Hardware register address
#define	BRF6150_WRITE_HW_REGISTER_ADDRESS_SHIFT					0

/* Read a byte, halfword or word from controller memory */
#define	BRF6150_READ_MEMORY										0xFF02
#define	BRF6150_READ_MEMORY_ADDRESS								GENMASK(31, 0)	 // Source in controller memory
#define	BRF6150_READ_MEMORY_ADDRESS_SHIFT						0

/* Write a byte, halfword or word to controller memory */
#define	BRF6150_WRITE_MEMORY									0xFF03
#define	BRF6150_WRITE_MEMORY_ADDRESS							GENMASK(31, 0)	 // Destination in controller memory
#define	BRF6150_WRITE_MEMORY_ADDRESS_SHIFT						0

/* Read a counted block from controller memory */
#define	BRF6150_READ_MEMORY_BLOCK								0xFF04
#define	BRF6150_READ_MEMORY_BLOCK_ADDRESS						GENMASK(31, 0)	 // Source in controller memory
#define	BRF6150_READ_MEMORY_BLOCK_ADDRESS_SHIFT					0

/* Write the specified byte count from a padded block to controller memory */
#define	BRF6150_WRITE_MEMORY_BLOCK								0xFF05
#define	BRF6150_WRITE_MEMORY_BLOCK_ADDRESS						GENMASK(31, 0)	 // Destination in controller memory
#define	BRF6150_WRITE_MEMORY_BLOCK_ADDRESS_SHIFT				0

/* Set frequency hopping or fixed frequencies */
#define	BRF6150_SET_FREQUENCY_MODE								0xFF06

/* Read frequency hopping or fixed frequencies */
#define	BRF6150_GET_FREQUENCY_MODE								0xFF07

/* Set data whitening mode */
#define	BRF6150_SET_WHITENING_MODE								0xFF0A

/* Configure sleep and deep sleep */
#define	BRF6150_SET_SLEEP_MODE									0xFF0C
#define	BRF6150_SET_SLEEP_MODE_SLEEP							GENMASK(7, 0)	 // Sleep mode
#define	BRF6150_SET_SLEEP_MODE_SLEEP_SHIFT						0
#define	BRF6150_SET_SLEEP_MODE_SLEEP_OFF						0x0
#define	BRF6150_SET_SLEEP_MODE_SLEEP_ON							0x1
#define	BRF6150_SET_SLEEP_MODE_DEEP_SLEEP						GENMASK(15, 8)	 // Deep sleep mode
#define	BRF6150_SET_SLEEP_MODE_DEEP_SLEEP_SHIFT					8
#define	BRF6150_SET_SLEEP_MODE_DEEP_SLEEP_OFF					0x0
#define	BRF6150_SET_SLEEP_MODE_DEEP_SLEEP_ON					0x100

/* Set the receive timer */
#define	BRF6150_SET_RX_TIMER									0xFF0E

/* Configure listen before talk */
#define	BRF6150_SET_LBT											0xFF0F

/* Start the continuous transmit test */
#define	BRF6150_CONTINUOUS_TX									0xFF11

/* Start the continuous receive test */
#define	BRF6150_CONTINUOUS_RX									0xFF12

/* Queue the eight-byte packet test request */
#define	BRF6150_PACKET_TEST										0xFF13

/* Stop the active radio test */
#define	BRF6150_STOP_RF_TEST									0xFF14

/* Send an LMP frame */
#define	BRF6150_SEND_LMP_FRAME									0xFF16

/* Configure link manager bypass */
#define	BRF6150_SET_LM_BYPASS									0xFF18

/* Configure controller ARM I/O pins */
#define	BRF6150_CONFIGURE_ARM_IO								0xFF1A

/* Write an ARM I/O port */
#define	BRF6150_WRITE_ARM_IO_PORT								0xFF1B

/* Read an ARM I/O port */
#define	BRF6150_READ_ARM_IO_PORT								0xFF1C

/* Select a power level by slot, connection handle or all links */
#define	BRF6150_SET_LINK_POWER									0xFF1D

/* Read the trap mask, software version, patch package and build */
#define	BRF6150_READ_PATCH_VERSION								0xFF22
#define	BRF6150_READ_PATCH_VERSION_TRAPS						GENMASK(11, 0)	 // Enabled patch traps
#define	BRF6150_READ_PATCH_VERSION_TRAPS_SHIFT					0
#define	BRF6150_READ_PATCH_VERSION_SW_MAJOR						GENMASK(23, 16)	 // Software major version
#define	BRF6150_READ_PATCH_VERSION_SW_MAJOR_SHIFT				16
#define	BRF6150_READ_PATCH_VERSION_SW_MINOR						GENMASK(31, 24)	 // Software minor version
#define	BRF6150_READ_PATCH_VERSION_SW_MINOR_SHIFT				24

/* Set the link key type */
#define	BRF6150_SET_LINK_KEY_TYPE								0xFF23

/* Read encryption key parameters */
#define	BRF6150_GET_ENCRYPTION_KEY_PARAMS						0xFF24

/* Set encryption key parameters */
#define	BRF6150_SET_ENCRYPTION_KEY_PARAMS						0xFF25

/* Set the supported feature mask */
#define	BRF6150_SET_SUPPORTED_FEATURES							0xFF26

/* Configure the beacon train, access windows and unpark addressing */
#define	BRF6150_SET_PARK_PARAMS									0xFF27
#define	BRF6150_SET_PARK_PARAMS_WINDOWS							GENMASK(7, 0)	 // Number of access windows
#define	BRF6150_SET_PARK_PARAMS_WINDOWS_SHIFT					0
#define	BRF6150_SET_PARK_PARAMS_BEACON_GAP						GENMASK(15, 8)	 // Minimum spacing of beacon slots
#define	BRF6150_SET_PARK_PARAMS_BEACON_GAP_SHIFT				8
#define	BRF6150_SET_PARK_PARAMS_WINDOW_SIZE						GENMASK(23, 16)	 // Window rounded up to even slots
#define	BRF6150_SET_PARK_PARAMS_WINDOW_SIZE_SHIFT				16
#define	BRF6150_SET_PARK_PARAMS_UNPARK							GENMASK(31, 24)	 // Unpark address for one or two links
#define	BRF6150_SET_PARK_PARAMS_UNPARK_SHIFT					24
#define	BRF6150_SET_PARK_PARAMS_UNPARK_PM_ADDR					0x0
#define	BRF6150_SET_PARK_PARAMS_UNPARK_BD_ADDR					0x1000000

/* Read the fixed pairing PIN */
#define	BRF6150_GET_FIXED_PIN_CODE								0xFF2A

/* Set the fixed pairing PIN */
#define	BRF6150_SET_FIXED_PIN_CODE								0xFF2B

/* Set the HCI driver acknowledgement period */
#define	BRF6150_SET_HCID_ACK_PERIOD								0xFF30

/* Set the long sleep timer */
#define	BRF6150_SET_BIG_SLEEP_TIMER								0xFF31

/* Configure debug pins */
#define	BRF6150_SET_DBG_PINS									0xFF32

/* Set the quality of service interval */
#define	BRF6150_SET_QOS_INTERVAL								0xFF33

/* Set the HCI UART baud rate after Command Complete */
#define	BRF6150_UPDATE_UART_BAUD								0xFF36
#define	BRF6150_UPDATE_UART_BAUD_BAUD							GENMASK(31, 0)	 // UART speed in bits per second
#define	BRF6150_UPDATE_UART_BAUD_BAUD_SHIFT						0

/* Read self-test results */
#define	BRF6150_SELF_TEST_RESULT								0xFF37

/* Configure adaptive frequency hopping */
#define	BRF6150_SET_AFH_MODE									0xFF39

/* Configure channel classification requests */
#define	BRF6150_SET_CLASSIFICATION_REQ							0xFF3A

/* Suspend the controller data path */
#define	BRF6150_SUSPEND_DATA_PATH								0xFF3B

/* Configure AFH RSSI scan timing and channel classification thresholds */
#define	BRF6150_SET_AFH_RSSI_SCAN_PARAMS						0xFF3C
#define	BRF6150_SET_AFH_RSSI_SCAN_PARAMS_SCAN_COUNT				GENMASK(7, 0)	 // Number of scans in a sampling cycle
#define	BRF6150_SET_AFH_RSSI_SCAN_PARAMS_SCAN_COUNT_SHIFT		0
#define	BRF6150_SET_AFH_RSSI_SCAN_PARAMS_INTERVAL				GENMASK(23, 8)	 // Twice the delay for timer 0x1A0
#define	BRF6150_SET_AFH_RSSI_SCAN_PARAMS_INTERVAL_SHIFT			8
#define	BRF6150_SET_AFH_RSSI_SCAN_PARAMS_THRESHOLD				GENMASK(31, 24)	 // Per-channel sample count threshold
#define	BRF6150_SET_AFH_RSSI_SCAN_PARAMS_THRESHOLD_SHIFT		24

/* Detect groups of bad channels in the AFH RSSI map */
#define	BRF6150_SET_AFH_RSSI_PATTERN_PARAMS						0xFF3D
#define	BRF6150_SET_AFH_RSSI_PATTERN_PARAMS_ENABLE				GENMASK(7, 0)	 // Nonzero enables pattern detection
#define	BRF6150_SET_AFH_RSSI_PATTERN_PARAMS_ENABLE_SHIFT		0
#define	BRF6150_SET_AFH_RSSI_PATTERN_PARAMS_SPAN				GENMASK(15, 8)	 // Distance between bad channels
#define	BRF6150_SET_AFH_RSSI_PATTERN_PARAMS_SPAN_SHIFT			8
#define	BRF6150_SET_AFH_RSSI_PATTERN_PARAMS_MAX_GOOD			GENMASK(23, 16)	 // Maximum good channels in the span
#define	BRF6150_SET_AFH_RSSI_PATTERN_PARAMS_MAX_GOOD_SHIFT		16
#define	BRF6150_SET_AFH_RSSI_PATTERN_PARAMS_MARGIN				GENMASK(31, 24)	 // Margin in channels around the span
#define	BRF6150_SET_AFH_RSSI_PATTERN_PARAMS_MARGIN_SHIFT		24

/* Select when to request Hold on eligible ACL links */
#define	BRF6150_SET_AUTO_HOLD									0xFF56
#define	BRF6150_SET_AUTO_HOLD_MODE								GENMASK(7, 0)	 // Automatic Hold request policy
#define	BRF6150_SET_AUTO_HOLD_MODE_SHIFT						0
#define	BRF6150_SET_AUTO_HOLD_MODE_OFF							0x0
#define	BRF6150_SET_AUTO_HOLD_MODE_ENABLED						0x1
#define	BRF6150_SET_AUTO_HOLD_MODE_SINGLE_ACL_WITH_VOICE		0x2
#define	BRF6150_SET_AUTO_HOLD_MODE_CENTRAL_ONLY					0x3

/* Read an RF register */
#define	BRF6150_READ_RF_REGISTER								0xFF60

/* Write an RF register with a 16-bit value and two control bytes */
#define	BRF6150_WRITE_RF_REGISTER								0xFF61
#define	BRF6150_WRITE_RF_REGISTER_REGISTER						GENMASK(7, 0)	 // RF register address
#define	BRF6150_WRITE_RF_REGISTER_REGISTER_SHIFT				0
#define	BRF6150_WRITE_RF_REGISTER_VALUE							GENMASK(23, 8)	 // Register value
#define	BRF6150_WRITE_RF_REGISTER_VALUE_SHIFT					8

/* Set the inquiry scan mode */
#define	BRF6150_SET_INQUIRY_SCAN_MODE							0xFF65

/* Replace an enabled entry in the eight-level power table */
#define	BRF6150_WRITE_POWER_LEVEL								0xFF66

/* Measure controller CPU idle time */
#define	BRF6150_MEASURE_CPU_IDLE_TIME							0xFF67

/* Enable protocol tracing */
#define	BRF6150_ENABLE_PROTOCOL_VIEWER							0xFF68

/* Set the wake-up timer */
#define	BRF6150_SET_WAKEUP_TIMER								0xFF6C

/* Enable CDC */
#define	BRF6150_CDC_ENABLE										0xFF71

/* Set the RF link manager timer */
#define	BRF6150_SET_RF_LINK_TIMER								0xFF76

/* Call a controller function with four 32-bit arguments */
#define	BRF6150_GOTO_ADDRESS									0xFF83
#define	BRF6150_GOTO_ADDRESS_ADDRESS							GENMASK(31, 0)	 // Entry point including the Thumb bit
#define	BRF6150_GOTO_ADDRESS_ADDRESS_SHIFT						0

/* Read a stream from an I2C EEPROM */
#define	BRF6150_I2C_READ_STREAM									0xFF84

/* Write a stream to an I2C EEPROM */
#define	BRF6150_I2C_WRITE_STREAM								0xFF85

/* Change profile parameters for the selected process type */
#define	BRF6150_SET_RF_PROFILE_PARAMS							0xFF88

/* Update nine RF calibration parameters and reload the process profile */
#define	BRF6150_SET_RF_CAL_PARAMS								0xFF89
#define	BRF6150_SET_RF_CAL_PARAMS_ACTION						GENMASK(7, 6)	 // Treatment of each parameter byte
#define	BRF6150_SET_RF_CAL_PARAMS_ACTION_SHIFT					6
#define	BRF6150_SET_RF_CAL_PARAMS_ACTION_KEEP					0x40
#define	BRF6150_SET_RF_CAL_PARAMS_ACTION_DEFAULT				0x80

/* Set the calibration mask and trigger or schedule RF calibration */
#define	BRF6150_RF_CALIBRATION_CONTROL							0xFF90
#define	BRF6150_RF_CALIBRATION_CONTROL_INTERVAL					GENMASK(7, 0)	 // Period in 8000 ticks or operation
#define	BRF6150_RF_CALIBRATION_CONTROL_INTERVAL_SHIFT			0
#define	BRF6150_RF_CALIBRATION_CONTROL_INTERVAL_TRIGGER			0x0
#define	BRF6150_RF_CALIBRATION_CONTROL_INTERVAL_MASK_ONLY		0xFE
#define	BRF6150_RF_CALIBRATION_CONTROL_INTERVAL_STOP			0xFF
#define	BRF6150_RF_CALIBRATION_CONTROL_MASK						GENMASK(22, 8)	 // Calibration steps to run
#define	BRF6150_RF_CALIBRATION_CONTROL_MASK_SHIFT				8
#define	BRF6150_RF_CALIBRATION_CONTROL_KEEP_MASK				BIT(23)			 // Preserve the current mask

/* Configure error statistics */
#define	BRF6150_CONFIGURE_ERROR_STATS							0xFF92

/* Read error statistics */
#define	BRF6150_READ_ERROR_STATS								0xFF93
