#include <pmb887x.h>
#include <string.h>

#include "usb.h"
#include "usb-cdc-acm.h"
#include "usb-descriptors.h"

#define EP0_OUT_SLOT 0
#define EP0_IN_SLOT 1
#define EP0_SIZE 32
#define EP0_FIFO_START 0x50

#define CDC_NOTIFY_SIZE 16
#define CDC_DATA_IN_FIFO_START 0x00

#define USB_STATUS_TIMEOUT_MS 50

#define USB_TYPE_MASK 0x60
#define CDC_CONTROL_LINE_DTR BIT(0)
#define CDC_ACM_LINE_CODING BIT(1)
#define USB_LANGID_EN_US 0x0409
#define USB_STRING_MAX_CHARS 31

enum usb_request_type {
	USB_TYPE_STANDARD = 0x00,
	USB_TYPE_CLASS = 0x20,
	USB_TYPE_VENDOR = 0x40,
};

enum msc_request {
	MSC_REQ_GET_MAX_LUN = 0xFE,
	MSC_REQ_RESET = 0xFF,
};

enum cdc_request {
	CDC_REQ_SET_LINE_CODING = 0x20,
	CDC_REQ_GET_LINE_CODING = 0x21,
	CDC_REQ_SET_CONTROL_LINE_STATE = 0x22,
	CDC_REQ_SEND_BREAK = 0x23,
};

enum usb_class {
	USB_CLASS_CDC = 0x02,
	USB_CLASS_STORAGE = 0x08,
	USB_CLASS_CDC_DATA = 0x0A,
};

enum cdc_subclass {
	CDC_SUBCLASS_ACM = 0x02,
};

enum cdc_protocol {
	CDC_PROTOCOL_AT = 0x01,
};

enum cdc_descriptor_subtype {
	CDC_DST_HEADER = 0x00,
	CDC_DST_CALL_MANAGEMENT = 0x01,
	CDC_DST_ACM = 0x02,
	CDC_DST_UNION = 0x06,
};

enum usb_string_index {
	USB_STRING_LANGID,
	USB_STRING_MANUFACTURER,
	USB_STRING_PRODUCT,
	USB_STRING_SERIAL,
};

enum cdc_interface {
	CDC_INTERFACE_CONTROL,
	CDC_INTERFACE_DATA,
};

struct cdc_header_descriptor {
	uint8_t bFunctionLength;
	uint8_t bDescriptorType;
	uint8_t bDescriptorSubtype;
	uint16_t bcdCDC;
} __attribute__((packed));
_Static_assert(sizeof(struct cdc_header_descriptor) == 5, "CDC header descriptor size");

struct cdc_call_management_descriptor {
	uint8_t bFunctionLength;
	uint8_t bDescriptorType;
	uint8_t bDescriptorSubtype;
	uint8_t bmCapabilities;
	uint8_t bDataInterface;
} __attribute__((packed));
_Static_assert(sizeof(struct cdc_call_management_descriptor) == 5, "CDC call management descriptor size");

struct cdc_acm_descriptor {
	uint8_t bFunctionLength;
	uint8_t bDescriptorType;
	uint8_t bDescriptorSubtype;
	uint8_t bmCapabilities;
} __attribute__((packed));
_Static_assert(sizeof(struct cdc_acm_descriptor) == 4, "CDC ACM descriptor size");

struct cdc_union_descriptor {
	uint8_t bFunctionLength;
	uint8_t bDescriptorType;
	uint8_t bDescriptorSubtype;
	uint8_t bControlInterface;
	uint8_t bSubordinateInterface0;
} __attribute__((packed));
_Static_assert(sizeof(struct cdc_union_descriptor) == 5, "CDC union descriptor size");

struct cdc_configuration {
	struct usb_configuration_descriptor configuration;
	struct usb_interface_descriptor control_interface;
	struct cdc_header_descriptor header;
	struct cdc_call_management_descriptor call_management;
	struct cdc_acm_descriptor acm;
	struct cdc_union_descriptor cdc_union;
	struct usb_endpoint_descriptor notify_endpoint;
	struct usb_interface_descriptor data_interface;
	struct usb_endpoint_descriptor data_out_endpoint;
	struct usb_endpoint_descriptor data_in_endpoint;
} __attribute__((packed));
_Static_assert(sizeof(struct cdc_configuration) == 67, "CDC configuration size");

struct cdc_line_coding {
	uint32_t dwDTERate;
	uint8_t bCharFormat;
	uint8_t bParityType;
	uint8_t bDataBits;
} __attribute__((packed));
_Static_assert(sizeof(struct cdc_line_coding) == 7, "CDC line coding size");

struct usb_string_descriptor {
	uint8_t bLength;
	uint8_t bDescriptorType;
	uint16_t wData[USB_STRING_MAX_CHARS];
} __attribute__((packed));

struct msc_configuration {
	struct usb_configuration_descriptor configuration;
	struct usb_interface_descriptor interface;
	struct usb_endpoint_descriptor out;
	struct usb_endpoint_descriptor in;
} __attribute__((packed));
_Static_assert(sizeof(struct msc_configuration) == 32, "MSC configuration size");

struct usb_control {
	const struct usb_identity *identity;
	const char *strings[USB_STRING_SERIAL + 1];
	const void *vendor_status;
	uint8_t vendor_size;
	bool storage;
	uint8_t max_lun;
	uint32_t generation;
	struct usb_device_descriptor device;
	const uint8_t *ep0_tx_data;
	size_t ep0_tx_left;
	bool ep0_tx_active;
	bool ep0_tx_zlp;
	bool line_coding_pending;
	bool configured;
	bool dtr;
	struct cdc_line_coding line_coding;
	struct usb_string_descriptor string;
};

static const struct usb_device_descriptor DEVICE_DESCRIPTOR = {
	.bLength = sizeof(struct usb_device_descriptor),
	.bDescriptorType = USB_DT_DEVICE,
	.bcdUSB = 0x0110,
	.bDeviceClass = USB_CLASS_CDC,
	.bMaxPacketSize0 = EP0_SIZE,
	.idVendor = USB_VID,
	.idProduct = USB_PID,
	.bcdDevice = 0x0100,
	.iManufacturer = USB_STRING_MANUFACTURER,
	.iProduct = USB_STRING_PRODUCT,
	.bNumConfigurations = 1,
};

static const struct cdc_configuration CONFIGURATION = {
	.configuration = {
		.bLength = sizeof(struct usb_configuration_descriptor),
		.bDescriptorType = USB_DT_CONFIGURATION,
		.wTotalLength = sizeof(struct cdc_configuration),
		.bNumInterfaces = 2,
		.bConfigurationValue = 1,
		.bmAttributes = USB_CONFIG_SELF_POWERED,
		.bMaxPower = 50,
	},
	.control_interface = {
		.bLength = sizeof(struct usb_interface_descriptor),
		.bDescriptorType = USB_DT_INTERFACE,
		.bInterfaceNumber = CDC_INTERFACE_CONTROL,
		.bNumEndpoints = 1,
		.bInterfaceClass = USB_CLASS_CDC,
		.bInterfaceSubClass = CDC_SUBCLASS_ACM,
		.bInterfaceProtocol = CDC_PROTOCOL_AT,
	},
	.header = {
		.bFunctionLength = sizeof(struct cdc_header_descriptor),
		.bDescriptorType = USB_DT_CS_INTERFACE,
		.bDescriptorSubtype = CDC_DST_HEADER,
		.bcdCDC = 0x0110,
	},
	.call_management = {
		.bFunctionLength = sizeof(struct cdc_call_management_descriptor),
		.bDescriptorType = USB_DT_CS_INTERFACE,
		.bDescriptorSubtype = CDC_DST_CALL_MANAGEMENT,
		.bDataInterface = CDC_INTERFACE_DATA,
	},
	.acm = {
		.bFunctionLength = sizeof(struct cdc_acm_descriptor),
		.bDescriptorType = USB_DT_CS_INTERFACE,
		.bDescriptorSubtype = CDC_DST_ACM,
		.bmCapabilities = CDC_ACM_LINE_CODING,
	},
	.cdc_union = {
		.bFunctionLength = sizeof(struct cdc_union_descriptor),
		.bDescriptorType = USB_DT_CS_INTERFACE,
		.bDescriptorSubtype = CDC_DST_UNION,
		.bControlInterface = CDC_INTERFACE_CONTROL,
		.bSubordinateInterface0 = CDC_INTERFACE_DATA,
	},
	.notify_endpoint = {
		.bLength = sizeof(struct usb_endpoint_descriptor),
		.bDescriptorType = USB_DT_ENDPOINT,
		.bEndpointAddress = USB_ENDPOINT_IN | CDC_NOTIFY_EP,
		.bmAttributes = USB_ENDPOINT_INTERRUPT,
		.wMaxPacketSize = CDC_NOTIFY_SIZE,
		.bInterval = 255,
	},
	.data_interface = {
		.bLength = sizeof(struct usb_interface_descriptor),
		.bDescriptorType = USB_DT_INTERFACE,
		.bInterfaceNumber = CDC_INTERFACE_DATA,
		.bNumEndpoints = 2,
		.bInterfaceClass = USB_CLASS_CDC_DATA,
	},
	.data_out_endpoint = {
		.bLength = sizeof(struct usb_endpoint_descriptor),
		.bDescriptorType = USB_DT_ENDPOINT,
		.bEndpointAddress = CDC_DATA_OUT_EP,
		.bmAttributes = USB_ENDPOINT_BULK,
		.wMaxPacketSize = CDC_DATA_SIZE,
	},
	.data_in_endpoint = {
		.bLength = sizeof(struct usb_endpoint_descriptor),
		.bDescriptorType = USB_DT_ENDPOINT,
		.bEndpointAddress = USB_ENDPOINT_IN | CDC_DATA_IN_EP,
		.bmAttributes = USB_ENDPOINT_BULK,
		.wMaxPacketSize = CDC_DATA_SIZE,
	},
};

static const struct msc_configuration STORAGE = {
	.configuration = {
		.bLength = sizeof(struct usb_configuration_descriptor),
		.bDescriptorType = USB_DT_CONFIGURATION,
		.wTotalLength = sizeof(struct msc_configuration),
		.bNumInterfaces = 1,
		.bConfigurationValue = 1,
		.bmAttributes = USB_CONFIG_SELF_POWERED,
		.bMaxPower = 50,
	},
	.interface = {
		.bLength = sizeof(struct usb_interface_descriptor),
		.bDescriptorType = USB_DT_INTERFACE,
		.bNumEndpoints = 2,
		.bInterfaceClass = USB_CLASS_STORAGE,
		.bInterfaceSubClass = 0x06,
		.bInterfaceProtocol = 0x50,
	},
	.out = {
		.bLength = sizeof(struct usb_endpoint_descriptor),
		.bDescriptorType = USB_DT_ENDPOINT,
		.bEndpointAddress = CDC_DATA_OUT_EP,
		.bmAttributes = USB_ENDPOINT_BULK,
		.wMaxPacketSize = CDC_DATA_SIZE,
	},
	.in = {
		.bLength = sizeof(struct usb_endpoint_descriptor),
		.bDescriptorType = USB_DT_ENDPOINT,
		.bEndpointAddress = USB_ENDPOINT_IN | CDC_DATA_IN_EP,
		.bmAttributes = USB_ENDPOINT_BULK,
		.wMaxPacketSize = CDC_DATA_SIZE,
	},
};

static struct usb_control usb = {
	.line_coding = { .dwDTERate = 115200, .bDataBits = 8 },
};

static uint32_t usb_slot_get_count(uint32_t slot) {
	return USB_EP_COUNT_LOW(slot) | ((USB_EP_COUNT_HIGH(slot) & USB_EP_COUNT_HIGH_VALUE) << 8);
}

static void usb_endpoint_set_fifo(uint32_t endpoint, uint32_t start, uint32_t size_code, uint32_t max_packet) {
	USB_EP_FIFO_START(endpoint) = start;
	USB_EP_FIFO_SIZE(endpoint) = size_code << USB_EP_FIFO_SIZE_SIZE_SHIFT;
	USB_EP_MAX_PACKET_LOW(endpoint) = max_packet & USB_EP_MAX_PACKET_LOW_VALUE;
	USB_EP_MAX_PACKET_HIGH(endpoint) = max_packet >> 8;
}

static void usb_ep0_ack(void) {
	USB_EP_CONFIG(EP0_IN_SLOT) |= USB_EP_CONFIG_ZLP;
	USB_EP_CONFIG(EP0_IN_SLOT) &= ~(USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
}

static void usb_ep0_write_chunk(void) {
	if (!usb.ep0_tx_left) {
		usb.ep0_tx_active = false;
		usb_ep0_ack();
		return;
	}
	uint32_t free_bytes = usb_slot_get_count(EP0_IN_SLOT);
	size_t size = MIN(usb.ep0_tx_left, free_bytes);

	for (size_t index = 0; index < size; index++)
		USB_EP_DATA(EP0_IN_SLOT) = *usb.ep0_tx_data++;
	usb.ep0_tx_left -= size;
	USB_EP_MAX_PACKET_LOW(0) = size;
	USB_EP_MAX_PACKET_HIGH(0) = 0;
	USB_EP_CONFIG(EP0_IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_NAK);
	if (usb.ep0_tx_left != 0)
		return;

	if (size == EP0_SIZE && usb.ep0_tx_zlp)
		return;
	USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_COMMIT;
	usb.ep0_tx_active = false;
}

static void usb_ep0_send(const void *data, size_t length, uint16_t requested) {
	usb.ep0_tx_data = data;
	usb.ep0_tx_left = MIN(length, requested);
	usb.ep0_tx_zlp = length < requested;
	usb.ep0_tx_active = true;
	usb_ep0_write_chunk();
}

static void usb_ep0_stall(void) {
	USB_EP_CONFIG(EP0_IN_SLOT) |= USB_EP_CONFIG_STALL;
}

static void usb_set_address(uint32_t address) {
	usb_ep0_ack();
	stopwatch_t start = stopwatch_get();
	while (!(USB_EP_CONFIG(EP0_IN_SLOT) & USB_EP_CONFIG_NAK)) {
		if (stopwatch_elapsed_ms(start) >= USB_STATUS_TIMEOUT_MS)
			return;
	}
	USB_DEVICE_ADDRESS = USB_DEVICE_ADDRESS_ENABLE | address;
}

static void usb_configure_in_endpoint(uint32_t endpoint) {
	uint32_t slot = endpoint + 1;
	USB_EP_CONFIG(slot) = (USB_EP_CONFIG(slot) & ~USB_EP_CONFIG_TOGGLE) | USB_EP_CONFIG_NAK;
	USB_EP_CONTROL(slot) |= USB_EP_CONTROL_FLUSH | BIT(2) | USB_EP_CONTROL_IN_ENABLE;
	USB_EP_CONTROL(slot) &= ~USB_EP_CONTROL_COMMIT;
	USB_EP_CONTROL(slot) |= USB_EP_CONTROL_ARM;
}

static void usb_configure_out_endpoint(uint32_t endpoint) {
	uint32_t slot = endpoint + 1;
	USB_EP_CONFIG(slot) |= USB_EP_CONFIG_TOGGLE | USB_EP_CONFIG_NAK;
	USB_EP_CONTROL(slot) |= USB_EP_CONTROL_OUT_ENABLE;
	USB_EP_CONTROL(slot) &= ~USB_EP_CONTROL_COMMIT;
	USB_EP_CONTROL(slot) |= USB_EP_CONTROL_ARM;
}

static void usb_set_configuration(void) {
	USB_EP_ENABLE_LOW = BIT(0) | BIT(CDC_DATA_IN_EP) | BIT(CDC_DATA_OUT_EP);
	usb_endpoint_set_fifo(CDC_DATA_IN_EP, CDC_DATA_IN_FIFO_START, CDC_FIFO_SIZE_CODE, CDC_DATA_SIZE);
	usb_endpoint_set_fifo(CDC_DATA_OUT_EP, CDC_DATA_OUT_FIFO_START, CDC_FIFO_SIZE_CODE, CDC_DATA_SIZE);
	usb_configure_in_endpoint(CDC_DATA_IN_EP);
	usb_configure_out_endpoint(CDC_DATA_OUT_EP);
	if (!usb.storage) {
		USB_EP_ENABLE_LOW |= BIT(CDC_NOTIFY_EP);
		usb_endpoint_set_fifo(CDC_NOTIFY_EP, CDC_NOTIFY_FIFO_START, 1, CDC_NOTIFY_SIZE);
		usb_configure_in_endpoint(CDC_NOTIFY_EP);
	}
	usb.generation++;
	usb.configured = true;
}

static void usb_send_string(uint32_t index, uint16_t requested) {
	if (index == USB_STRING_LANGID) {
		usb.string.bLength = 4;
		usb.string.wData[0] = USB_LANGID_EN_US;
	} else if (index < ARRAY_SIZE(usb.strings) && usb.strings[index]) {
		const char *name = usb.strings[index];
		size_t length = MIN(strlen(name), USB_STRING_MAX_CHARS);
		for (size_t i = 0; i < length; i++)
			usb.string.wData[i] = name[i];
		usb.string.bLength = 2 + length * 2;
	} else {
		usb_ep0_stall();
		return;
	}
	usb.string.bDescriptorType = USB_DT_STRING;
	usb_ep0_send(&usb.string, usb.string.bLength, requested);
}

static void usb_handle_get_descriptor(const struct usb_setup *setup) {
	switch (setup->wValue >> 8) {
		case USB_DT_DEVICE:
			usb_ep0_send(&usb.device, sizeof(usb.device), setup->wLength);
			break;

		case USB_DT_CONFIGURATION:
			if (usb.storage) {
				usb_ep0_send(&STORAGE, sizeof(STORAGE), setup->wLength);
			} else {
				usb_ep0_send(&CONFIGURATION, sizeof(CONFIGURATION), setup->wLength);
			}
			break;

		case USB_DT_STRING:
			usb_send_string(setup->wValue & 0xFF, setup->wLength);
			break;

		default:
			usb_ep0_stall();
			break;
	}
}

static void usb_handle_standard_request(const struct usb_setup *setup) {
	static const uint8_t STATUS[2][2] = { { 0, 0 }, { 1, 0 } };
	bool bulk_in = setup->wIndex == (USB_ENDPOINT_IN | CDC_DATA_IN_EP);
	bool bulk_out = setup->wIndex == CDC_DATA_OUT_EP;
	uint32_t slot = (bulk_in ? CDC_DATA_IN_EP : CDC_DATA_OUT_EP) + 1;
	static const uint8_t CONFIGURATION_VALUES[2] = { 0, 1 };

	switch (setup->bRequest) {
		case USB_REQ_GET_DESCRIPTOR:
			usb_handle_get_descriptor(setup);
			break;

		case USB_REQ_SET_ADDRESS:
			usb_set_address(setup->wValue & USB_DEVICE_ADDRESS_ADDRESS);
			break;

		case USB_REQ_SET_CONFIGURATION:
			if (setup->wValue == CONFIGURATION.configuration.bConfigurationValue) {
				usb_set_configuration();
			} else if (setup->wValue == 0) {
				USB_EP_ENABLE_LOW = BIT(0);
				usb.generation++;
				usb.configured = false;
				usb.dtr = false;
			} else {
				usb_ep0_stall();
				return;
			}
			usb_ep0_ack();
			break;

		case USB_REQ_GET_CONFIGURATION:
			usb_ep0_send(&CONFIGURATION_VALUES[usb.configured], 1, setup->wLength);
			break;

		case USB_REQ_GET_STATUS: {
			bool active = setup->bmRequestType == 0x80;
			if (setup->bmRequestType == 0x82 && (bulk_in || bulk_out))
				active = (USB_EP_CONFIG(slot) & USB_EP_CONFIG_STALL) != 0;
			usb_ep0_send(STATUS[active], 2, setup->wLength);
			break;
		}

		case USB_REQ_GET_INTERFACE:
			usb_ep0_send(STATUS[0], 1, setup->wLength);
			break;

		case USB_REQ_CLEAR_FEATURE:
		case USB_REQ_SET_FEATURE:
			if (setup->bmRequestType != 2 || setup->wValue || (!bulk_in && !bulk_out)) {
				usb_ep0_stall();
				return;
			}
			if (setup->bRequest == USB_REQ_SET_FEATURE) {
				USB_EP_CONFIG(slot) |= USB_EP_CONFIG_STALL;
			} else {
				USB_EP_CONFIG(slot) = USB_EP_CONFIG_NAK | (bulk_out ? USB_EP_CONFIG_TOGGLE : 0);
				USB_EP_CONTROL(slot) &= ~USB_EP_CONTROL_COMMIT;
				USB_EP_CONTROL(slot) |= USB_EP_CONTROL_FLUSH | USB_EP_CONTROL_ARM;
			}
			usb_ep0_ack();
			break;

		case USB_REQ_SET_INTERFACE:
			usb_ep0_ack();
			break;

		default:
			usb_ep0_stall();
			break;
	}
}

static void usb_handle_storage_request(const struct usb_setup *setup) {
	if (setup->wIndex || setup->wValue || !usb.configured) {
		usb_ep0_stall();
		return;
	}
	if (setup->bRequest == MSC_REQ_GET_MAX_LUN && setup->bmRequestType == 0xA1 && setup->wLength == 1) {
		usb_ep0_send(&usb.max_lun, 1, 1);
	} else if (setup->bRequest == MSC_REQ_RESET && setup->bmRequestType == 0x21 && !setup->wLength) {
		USB_EP_ENABLE_LOW = BIT(0);
		USB_EP_CONTROL(CDC_DATA_IN_EP + 1) = USB_EP_CONTROL_FLUSH;
		USB_EP_CONTROL(CDC_DATA_OUT_EP + 1) = USB_EP_CONTROL_FLUSH;
		usb_set_configuration();
		usb_ep0_ack();
	} else {
		usb_ep0_stall();
	}
}

static void usb_handle_class_request(const struct usb_setup *setup) {
	switch (setup->bRequest) {
		case CDC_REQ_SET_LINE_CODING:
			if (setup->wLength != sizeof(usb.line_coding)) {
				usb_ep0_stall();
				return;
			}
			usb.line_coding_pending = true;
			break;

		case CDC_REQ_GET_LINE_CODING:
			usb_ep0_send(&usb.line_coding, sizeof(usb.line_coding), setup->wLength);
			break;

		case CDC_REQ_SET_CONTROL_LINE_STATE:
			usb.dtr = (setup->wValue & CDC_CONTROL_LINE_DTR) != 0;
			usb_ep0_ack();
			break;

		case CDC_REQ_SEND_BREAK:
			usb_ep0_ack();
			break;

		default:
			usb_ep0_stall();
			break;
	}
}

static void usb_handle_setup(void) {
	uint8_t bytes[sizeof(struct usb_setup)];
	for (size_t index = 0; index < sizeof(bytes); index++)
		bytes[index] = USB_SETUP_PACKET(index);
	struct usb_setup setup;
	memcpy(&setup, bytes, sizeof(setup));

	USB_EP_CONTROL(EP0_OUT_SLOT) |= USB_EP_CONTROL_FLUSH;
	USB_EP_CONFIG(EP0_OUT_SLOT) &= ~(USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_FLUSH;
	USB_EP_CONFIG(EP0_IN_SLOT) &= ~(USB_EP_CONFIG_ZLP | USB_EP_CONFIG_STALL);
	usb.ep0_tx_active = false;
	usb.line_coding_pending = false;

	switch (setup.bmRequestType & USB_TYPE_MASK) {
		case USB_TYPE_STANDARD:
			usb_handle_standard_request(&setup);
			break;

		case USB_TYPE_VENDOR:
			if (setup.bmRequestType == 0xC0 && setup.bRequest == 1 && usb.vendor_status && !usb.storage) {
				usb_ep0_send(usb.vendor_status, usb.vendor_size, setup.wLength);
			} else {
				usb_ep0_stall();
			}
			break;

		case USB_TYPE_CLASS:
			if (usb.storage) {
				usb_handle_storage_request(&setup);
			} else {
				usb_handle_class_request(&setup);
			}
			break;

		default:
			usb_ep0_stall();
			break;
	}
}

static void usb_handle_ep0_out_data(void) {
	if (!usb.line_coding_pending)
		return;
	usb.line_coding_pending = false;
	if (usb_slot_get_count(EP0_OUT_SLOT) != sizeof(usb.line_coding)) {
		usb_ep0_stall();
		return;
	}

	uint8_t bytes[sizeof(usb.line_coding)];
	for (size_t index = 0; index < sizeof(bytes); index++)
		bytes[index] = USB_EP_DATA(EP0_OUT_SLOT);
	memcpy(&usb.line_coding, bytes, sizeof(bytes));

	USB_EP_CONTROL(EP0_OUT_SLOT) |= USB_EP_CONTROL_FLUSH;
	USB_EP_CONFIG(EP0_OUT_SLOT) &= ~(USB_EP_CONFIG_NAK | USB_EP_CONFIG_STALL);
	usb_ep0_ack();
}

static void usb_handle_ep0_out(void) {
	uint32_t config = USB_EP_CONFIG(EP0_OUT_SLOT);
	if (!(config & USB_EP_CONFIG_SETUP)) {
		usb_handle_ep0_out_data();
		return;
	}
	if (config & USB_EP_CONFIG_STALL) {
		USB_EP_CONFIG(EP0_OUT_SLOT) &= ~USB_EP_CONFIG_STALL;
		return;
	}
	usb_handle_setup();
}

static void usb_bus_reset(void) {
	usb.generation++;
	usb.configured = false;
	usb.dtr = false;
	usb.ep0_tx_active = false;
	usb.line_coding_pending = false;
}

struct usb_cdc_status usb_cdc_poll(void) {
	uint32_t status = USB_GLOBAL_INT_STATUS;

	if (status & USB_GLOBAL_INT_STATUS_EP0_OUT) {
		USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EP0_OUT;
		USB_EVENT_INT_STATUS = USB_EVENT_INT_STATUS_SETUP;
		usb_handle_ep0_out();
	}

	if (status & USB_GLOBAL_INT_STATUS_EP0_IN) {
		USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EP0_IN;
		if (usb.ep0_tx_active)
			usb_ep0_write_chunk();
	}

	if (status & USB_GLOBAL_INT_STATUS_EVENT) {
		USB_GLOBAL_INT_STATUS = USB_GLOBAL_INT_STATUS_EVENT;
		uint32_t events = USB_EVENT_INT_STATUS;
		USB_EVENT_INT_STATUS = events;
		if (events & USB_EVENT_INT_STATUS_RESET)
			usb_bus_reset();
	}

	return (struct usb_cdc_status) {
		.configured = usb.configured,
		.generation = usb.generation,
		.dtr = usb.dtr,
		.baud_rate = usb.line_coding.dwDTERate,
	};
}

void usb_set_identity(const struct usb_identity *identity) {
	usb.identity = identity;
}

static bool usb_control_start(void) {
	const struct usb_identity *identity = usb.identity;
	const char *product = usb.storage ? "Recovery Storage" : "USB CDC ACM";
	usb.strings[USB_STRING_MANUFACTURER] = identity ? identity->manufacturer : "pmb887x";
	usb.strings[USB_STRING_PRODUCT] = identity ? identity->product : product;
	usb.strings[USB_STRING_SERIAL] = identity ? identity->serial : NULL;
	if (usb.strings[USB_STRING_SERIAL])
		usb.device.iSerialNumber = USB_STRING_SERIAL;

	if (!usb_device_init())
		return false;
	usb_bus_reset();
	usb_endpoint_set_fifo(0, EP0_FIFO_START, 1, EP0_SIZE);
	USB_EP_ENABLE_LOW = BIT(0);
	USB_EP_ENABLE_HIGH = 0;
	USB_EP_CONFIG(EP0_OUT_SLOT) = 0;
	USB_EP_CONTROL(EP0_OUT_SLOT) |= USB_EP_CONTROL_ARM | BIT(2) | BIT(5);
	USB_EP_CONTROL(EP0_IN_SLOT) |= USB_EP_CONTROL_FLUSH | BIT(4);

	USB_GLOBAL_INT_ENABLE = USB_GLOBAL_INT_ENABLE_EP0_OUT |
		USB_GLOBAL_INT_ENABLE_EP0_IN |
		USB_GLOBAL_INT_ENABLE_EVENT;
	USB_EVENT_INT_ENABLE = USB_EVENT_INT_ENABLE_RESET | USB_EVENT_INT_ENABLE_SETUP;
	USB_GLOBAL_INT_STATUS = UINT8_MAX;
	USB_EVENT_INT_STATUS = UINT8_MAX;
	USB_DEVICE_ADDRESS = USB_DEVICE_ADDRESS_ENABLE;

	return usb_device_attach();
}

void usb_cdc_set_status(const void *data, uint8_t size) {
	usb.vendor_status = data;
	usb.vendor_size = size;
}

bool usb_cdc_start(void) {
	usb.storage = false;
	usb.device = DEVICE_DESCRIPTOR;
	return usb_control_start();
}

bool usb_msc_start(uint8_t max_lun) {
	usb.storage = true;
	usb.max_lun = max_lun;
	usb.device = DEVICE_DESCRIPTOR;
	usb.device.bDeviceClass = 0;
	usb.device.bcdDevice = 0x0200;
	return usb_control_start();
}
