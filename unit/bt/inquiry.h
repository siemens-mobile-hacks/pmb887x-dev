#pragma once

#include "bt.h"

#define OBJECT_TRANSFER (HCI_CLASS_OBJECT_TRANSFER >> 16)

bool inquiry_start(const struct bt_address *host, uint8_t duration);
