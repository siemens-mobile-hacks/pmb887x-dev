#pragma once

#include "bt.h"

#define OBJECT_TRANSFER 0x10

bool inquiry_start(const struct bt_address *host, uint8_t duration);
