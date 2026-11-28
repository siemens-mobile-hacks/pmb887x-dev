# Preloader protocol

The preloader is the first stage loaded by the boot ROM.
It sets up SDRAM, writes a payload into memory and starts it.
`preloader` speaks this protocol over USART0, `dwd-usb-preloader` over the DWD USB link.
The definitions live in `lib/common/preloader/protocol.h`, the host side in `host/src/Preloader.ts`.

All fields are little-endian.
CRC32 is the zlib one: polynomial `0xEDB88320`, initial value and final XOR `0xFFFFFFFF`.

## Request

A request is one sync byte, a 24-byte header and the payload.

| Offset | Size | Field | Meaning |
|---|---|---|---|
| 0 | 1 | sync | `0x89` |
| 1 | 1 | `command` | see Commands |
| 2 | 1 | `encoding` | `0` raw, `1` LZ4 block |
| 3 | 2 | `payload_size` | payload bytes that follow the header |
| 5 | 4 | `address` | memory address the command works on |
| 9 | 4 | `memory_size` | size of the memory range at `address` |
| 13 | 4 | `memory_crc` | CRC32 that the memory range must have |
| 17 | 4 | `argument` | entry point for `GO`, baud rate for `SET_SPEED` |
| 21 | 4 | `crc` | CRC32 of the 20 header bytes before it |
| 25 | `payload_size` | payload | data for `WRITE` |

A request with a wrong sync byte, a wrong header CRC, a payload larger than the advertised limit or a 200 ms gap between bytes is dropped without an answer.
The host repeats it after a timeout.

## Commands

| Code | Command | Action | Answer |
|---|---|---|---|
| `H` `0x48` | `HELLO` | none | info |
| `W` `0x57` | `WRITE` | decode the payload to `address`, then check `memory_crc` | status |
| `S` `0x53` | `SET_SPEED` | switch USART0 to `argument` baud | none |
| `G` `0x47` | `GO` | check `memory_crc` over the loaded image, then jump to `argument` | status |

`WRITE` is safe to repeat.
`GO` is sent once: after `OK` the preloader is gone.
`SET_SPEED` has no answer; the host switches its own baud rate and confirms the link with `HELLO`.
An unknown command is answered with `NAK`.

## Answers

Status is a single byte.

| Value | Status | Meaning |
|---|---|---|
| `0xC1` | `OK` | command done |
| `0x1C` | `NAK` | memory does not match `memory_crc`, payload cannot be decoded, or the command is unknown |

Info is sent once at start and as the answer to `HELLO`.

| Offset | Size | Field | Meaning |
|---|---|---|---|
| 0 | 1 | `version` | protocol version, `2` |
| 1 | 1 | `features` | bit 0: LZ4 payloads, bit 1: `SET_SPEED` |
| 2 | 2 | `max_payload_size` | largest accepted `payload_size` |
| 4 | 4 | `crc` | CRC32 of the 4 bytes before it |

## Session

1. The boot ROM starts the preloader, which sends info.
2. Optional: `SET_SPEED`, then `HELLO` at the new baud rate.
3. `WRITE` for every block of the image, at most `max_payload_size` bytes each.
4. `GO` with the address, size and CRC32 of the whole image and its entry point.

The image starts only when the CRC32 of the memory it was loaded into matches.

## Variants

| | `preloader` | `dwd-usb-preloader` |
|---|---|---|
| Link | USART0 | DWD USB |
| `max_payload_size` | `0x1000` | `0x400` |
| Features | LZ4, `SET_SPEED` | none |
| Payload | received into a buffer, then decoded to `address` | received straight to `address` |
| On error | drops the request or answers `NAK` | answers `NAK` and resets the CPU |
| Without requests | stops serving the watchdog | resets the CPU after about 5 s |
