# flasher89 protocol

flasher89 runs from RAM and reads and writes the CFI flash of the phone.
It uses USART0, or the DWD USB link when the boot loader left USB configured.
The device side is in `src/frame.c`, `src/protocol.h` and `src/commands/`.

All fields are little-endian.
XXH32 is xxHash32, with seed 0 unless stated otherwise.

## Frame

Both directions use the same frame.

| Offset | Size | Field | Meaning |
|---|---|---|---|
| 0 | 2 | `magic` | `0x8956` |
| 2 | 1 | `type` | command or answer code |
| 3 | 1 | `seq` | chosen by the host, copied into the answer |
| 4 | 4 | `size` | payload size, at most `0x10100` |
| 8 | `size` | payload | may be empty |
| 8 + `size` | 4 | `hash` | XXH32 of the payload, seeded with the XXH32 of the 8 header bytes |

A frame is corrupted when `hash` is wrong, `size` is too large or bytes stop for 100 ms.
The flasher then waits for 20 ms of silence and answers `NAK` with `seq` 0.

## Answers

| Code | Answer | Payload |
|---|---|---|
| `0x80` | `OK` | result of the command |
| `0x81` | `ERROR` | error record |
| `0x82` | `NAK` | none; the request was corrupted, send it again |
| `0x83` | `BUSY` | none; sent every 500 ms while a long command runs |

Error record:

| Offset | Size | Field | Meaning |
|---|---|---|---|
| 0 | 4 | `code` | see Error codes |
| 4 | 4 | `device_status` | flash status word, for `FLASH` |
| 8 | 4 | `address` | address the error refers to |

## Commands

| Code | Command | Request payload | `OK` payload |
|---|---|---|---|
| `0x01` | `HELLO` | protocol version (u32) | hello record |
| `0x02` | `PING` | any bytes | the same bytes |
| `0x03` | `SET_SPEED` | baud rate (u32) | none |
| `0x04` | `EXIT` | none | none |
| `0x05` | `FLASH_INFO` | none | chip list |
| `0x06` | `DUMP_CFI` | any address inside a chip (u32) | 16-bit words of the ID and CFI area: 384 for Intel, 256 for AMD |
| `0x10` | `READ` | range, at most `0x10000` bytes | encoding (u32), XXH32 of the data before encoding (u32), then data |
| `0x11` | `HASH` | range | MD5, 16 bytes |
| `0x12` | `BLANK_CHECK` | range | u32, non-zero when every byte is `0xFF` |
| `0x13` | `SEARCH` | search record, pattern, mask | match count (u32), then at most 64 match addresses (u32 each) |
| `0x21` | `WRITE_BEGIN` | write begin record | u32, non-zero when the block already has this content |
| `0x22` | `WRITE_DATA` | write data record, then data | none |
| `0x23` | `WRITE_END` | none | none |

Hello record:

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | protocol version, `5` |
| 4 | 4 | `SCU_CHIPID` |
| 8 | 4 | largest data chunk for `READ` and `WRITE_DATA`, `0x10000` |

Range:

| Offset | Size | Field | Meaning |
|---|---|---|---|
| 0 | 4 | `address` | chip address plus the offset inside the space |
| 4 | 4 | `size` | bytes |
| 8 | 1 | `space` | `0` main array, `1` EFA, `2` OTP |
| 9 | 3 | reserved | zero |

Search record:

| Offset | Size | Field | Meaning |
|---|---|---|---|
| 0 | 12 | range | where to search |
| 12 | 2 | `pattern_size` | pattern size in bytes, 1 to 512 |
| 14 | 2 | `alignment` | match addresses are multiples of it; a power of two |

The record is followed by `pattern_size` pattern bytes and `pattern_size` mask bytes.
A byte matches when it equals the pattern byte in every bit that is set in the mask byte.
The match count covers the whole range even when more than 64 matches exist.

Write begin record:

| Offset | Size | Field | Meaning |
|---|---|---|---|
| 0 | 4 | `address` | block address, as in a range |
| 4 | 4 | `size` | block size |
| 8 | 1 | `space` | `0` main array, `1` EFA |
| 9 | 3 | reserved | zero |
| 12 | 16 | `md5` | MD5 of the new block content |

Write data record:

| Offset | Size | Field | Meaning |
|---|---|---|---|
| 0 | 1 | `encoding` | `0` raw, `1` LZ4 block |
| 1 | 3 | reserved | zero |
| 4 | 4 | `offset` | offset inside the block |
| 8 | 4 | `size` | size of the data after decoding |

The encoding of a `READ` answer uses the same values.

## Chip list

`FLASH_INFO` answers with the chip count (u32) and one record per chip.
Each record is followed by its erase regions, 8 bytes each: block count (u32) and block size (u32).

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | address |
| 4 | 4 | size |
| 8 | 1 | EBU chip select |
| 9 | 1 | region count |
| 10 | 2 | CFI command set |
| 12 | 2 | vendor ID |
| 14 | 6 | device ID, three words; Intel chips use the first one |
| 20 | 4 | write buffer size |
| 24 | 4 | EFA size, zero when the chip has no EFA |
| 28 | 4 | EFA block size |
| 32 | 4 | OTP size |

## Writing a block

A block is written as a whole, in one session.

1. `WRITE_BEGIN` names an erase block of the main array or of the EFA and the MD5 of its new content.
   The flasher copies the current block into a buffer.
   If the MD5 already matches, it answers non-zero and opens no session.
2. `WRITE_DATA` patches the buffer; only the changed bytes need to be sent.
3. `WRITE_END` checks the MD5 of the buffer, erases the block if needed, programs it and compares the result.
   If the chip rejects programming without an erase, the flasher erases the block and programs it again: an M18 program region can read as blank and still refuse data.

Without a session `WRITE_DATA` and `WRITE_END` fail with `NO_WRITE_SESSION`.
A lost answer to `WRITE_END` is resolved by repeating `WRITE_BEGIN`: it then reports the block as unchanged.

## Error codes

| Code | Error | Meaning |
|---|---|---|
| 1 | `UNKNOWN_COMMAND` | unknown frame type |
| 2 | `INVALID_ARGUMENT` | wrong payload size, range outside the flash, or data that cannot be decoded |
| 3 | `FLASH` | the chip reported an error, see `device_status` |
| 4 | `TIMEOUT` | erase or program did not finish in time |
| 5 | `VERIFY` | the block differs from the data after programming |
| 6 | `PROTECTED` | the block could not be unlocked |
| 7 | `NOT_BLANK` | the block is not blank after erase |
| 8 | `NO_WRITE_SESSION` | no open write session |
| 9 | `HASH` | the buffer does not match the MD5 from `WRITE_BEGIN` |

## Session

1. The flasher starts and sends `OK` with `seq` 0.
2. `HELLO`, then optionally `SET_SPEED`.
3. Any commands.
4. `EXIT`.

`SET_SPEED` is answered at the old baud rate.
If no valid frame arrives at the new rate within 500 ms, the flasher returns to the old one.
On USB the command changes nothing.

`EXIT` is answered and then resets the CPU.
The flasher stops by itself after 5 s without a valid frame.
After this timeout it no longer serves the watchdog.
