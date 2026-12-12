#!/usr/bin/env python3
import struct
import time

import usb.core

OPERATIONS = {
    0: "Waiting for AT",
    0x30: "BSL loader",
    0xA5: "Waiting for Chaos",
    ord("I"): "Phone information",
    ord("R"): "Read",
    ord("F"): "Flash request",
    ord("A"): "Connected",
    ord("T"): "Blank check",
    ord("C"): "CRC",
}

device = usb.core.find(idVendor=0x1209, idProduct=1, bcdDevice=0x0100)
if not device or not (device.product == "USB CDC ACM" or (device.product or "").endswith(" V-Klay")):
    raise SystemExit("Recovery CDC ACM is not connected")

previous = None
try:
    while True:
        status = bytes(device.ctrl_transfer(0xC0, 1, 0, 0, 20, timeout=1000))
        if status != previous:
            command, address, length, done, elapsed = struct.unpack("<5I", status)
            operation = OPERATIONS.get(command, "Unknown")
            rate = done * 1000 / elapsed / 1024 if elapsed else 0
            print(f"{operation:18} {address:08X}  {done}/{length} bytes  {rate:.1f} KiB/s", flush=True)
            previous = status
        time.sleep(0.1)
except KeyboardInterrupt:
    pass
except usb.core.USBError as error:
    raise SystemExit(f"Recovery status unavailable: {error}")
