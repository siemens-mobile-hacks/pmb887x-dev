# Peripheral tests

Run a test on real hardware:

```sh
./run.sh <test>
```

The runner streams the entire output and succeeds only after the final TAP
result is `PASS (0 failed)`. The `scu-reset` and `scu-wdt-reset` tests intentionally
reset the phone without emitting that result; `run.sh` cannot confirm their
success.

## Tests

| Test | Coverage |
| --- | --- |
| `stm` | System timer registers and counter views |
| `dmac` | DMA transfers, requests, linked lists, arbitration, and interrupts |
| `eeprom-parser` | Siemens X65/X85 EELITE and EEFULL layouts, inline blocks, entry states, duplicates, and metadata |
| `dsp-lle-core` | Communication flags, firmware command handshake, shared RAM access widths, MCU/DSP interrupt requests, and reset |
| `dsp-lle-irqs` | Real DSP-generated INT_TOMCU requests, VIC routing, and acknowledgement for all four DSP SRC lines |
| `dsp-lle-interrupt-functional` | DSP interrupt masking, acknowledgement, simultaneous priority, nested arbitration, and repeat delivery |
| `dsp-lle-interrupt-block-repeat` | Independent block-repeat state across interrupt preemption |
| `dsp-lle-modulo-update` | Modulo addressing after immediate ST2, CFGI, and CFGJ writes |
| `dsp-lle-interrupt-repeat` | Single-instruction repeat preemption, nested repeats, and abandoned repeat resume |
| `dsp-lle-interrupt-window` | Interrupt acceptance inside straight-line windows opened and closed by IE, IM0, and IM2 writes |
| `dsp-lle-pc-write` | Words executed after every program-counter write form, the reached target, and the stack pointer |
| `dsp-lle-block-repeat-control` | ICR LP aborts of nested block repeats, branches around the loop end, and lc reads |
| `dsp-lle-block-repeat-limits` | Hardware behavior of block-repeat sequences that the specification forbids |
| `dsp-lle-self-modifying` | Program words rewritten by movd: pipeline distance, executed subroutines, block-repeat bodies, and calla targets |
| `dsp-lle-repeat-contents` | Single-instruction repeat of push, pop, movp, movd, icr writes, dint, and break inside a block repeat |
| `dsp-lle-core-time` | Speed of the DSP program while it changes communication flags, read and unread by the MCU |
| `dsp-lle-data-map` | Repeats of the block RAMs in the DSP data space, PMB8876 |
| `dsp-lle-clock-domains` | DSP core, Timer 2, Shared RAM, and command-interface behavior under CGU and CLC controls |
| `dsp-lle-interrupt-sources` | All documented DSP interrupt-unit source bits, line routing, masking, coalescing, and acknowledgement |
| `dsp-lle-irq-shared-benchmark` | DSP interrupt entry and round-trip latency plus DSP/ARM Shared RAM throughput |
| `dsp-lle-interface-concurrency` | MCU Shared RAM, communication flag, semaphore, and interrupt access while the DSP executes |
| `dsp-lle-mask-rom-commands` | PMB8875/PMB8876 Mask ROM boot commands, one user command, and built-in runtime commands |
| `dsp-hle-runtime-firmware` | PMB8876 runtime startup, command transport, and platform-specific command behavior |
| `dsp-hle-runtime-semaphores` | Runtime command traffic, MCU semaphore ownership, and DSP-reset interaction |
| `dsp-hle-runtime-idle` | Runtime IDLE acknowledgement, DSP clock status, wakeup, and command recovery |
| `dsp-lle-i2s1-clock-select`, `dsp-lle-i2s2-clock-select` | I2S clock selection, divider and word-width rates, transmit start load, and interrupt addresses |
| `dsp-hle-i2s-playback` | Three-second 440 Hz PCM playback through the original User ROM and board I2S route |
| `dsp-hle-afe-playback` | Three-second 440 Hz PCM playback through the original User ROM and the EL71 AFE line output to the loudspeaker |
| `dsp-lle-mcs-functional` | Communication flags, all-semaphore arbitration, queued transfer, and DSP-reset behavior |
| `dsp-lle-peripheral-map` | Reset-isolated, read-only PMB8876 DSP data-space capture for the candidate `DE00`-`DEFF` peripheral window |
| `dsp-lle-peripherals-registers` | Direct TeakLite reads of documented status, counter, pointer, semaphore, and ID registers without peripheral control writes |
| `dsp-lle-instructions` | TeakLite I instruction results, including external-register writes, captured from PMB8876 Mask ROM 0801 hardware |
| `dsp-lle-opcode-aliases` | Noncanonical variants of every documented TeakLite I don't-care opcode field and reserved encodings, with PMB8875 and PMB8876 hardware goldens |
| `dsp-lle-opcode-probe` | Resumable diagnostic sweep of raw TeakLite first-word opcodes with reset and timeout isolation |
| `dsp-lle-opcode-map` | Every TeakLite first-word opcode compared with the PMB8876 hardware outcome map |
| `dsp-lle-expansion-probe` | Resumable sweep of expansion words for all documented two-word TeakLite I encoding rows |
| `dsp-lle-expansion-map-0`…`dsp-lle-expansion-map-18` | Every expansion word of one two-word TeakLite family compared with PMB8876 hardware map hashes per 256 words |
| `dsp-lle-control-functional` | DSP control, Program/Data ROM mapping and banking, reset, and power-state behavior |
| `dsp-lle-program-banks` | Mask-specific Program ROM page selection, exact instruction reads, and same-PC execution |
| `dsp-lle-modulator-clock` | PMB8876 digital modulator: reads from address 0 on MSWACT, one RAM word per four GMSK symbols |
| `dsp-lle-baseband-window` | Words, interrupts, and edges of the Baseband receive windows opened by TPU events, with PMB8875 and PMB8876 delays |
| `dsp-lle-tpu-events` | PMB8876 TPU Timer RAM decoder values 0–9 and 15–31 observed through Baseband, modulator, and DSP interrupt state |
| `dsp-lle-tpu-bb-events` | Hardware timing, counts, status, and DSP interrupts for repeating TPU MONON events |
| `dsp-hle-gsm-channel-scan` | Multiband MON scan using DSP firmware 0801 and auto-discovered EELITE AFC calibration, followed by FCCH detection |
| `dsp-lle-boot-state` | Autonomous Mask ROM execution after DSP reset and interrupt-gated boot-command dispatch |
| `dsp-lle-rom-dump` | PMB8875/PMB8876 DSP boot-mode PREAD dump of Program Mask ROM in Intel HEX format |
| `dsp-lle-data-rom-dump` | PMB8875/PMB8876 DSP boot-mode DREAD dump of fixed and banked Data Mask ROM in Intel HEX format |
| `mod` | Common CLC, SRC, and SRB register blocks |
| `mod-byte-access` | Byte and halfword access to 16-bit registers of USART, SSC, DIFv1 and CAPCOM |
| `mod-clc` | Register access of every module with a disabled clock and the clock state after a software reset, validated on EL71 and CX75; CIF, FCDP and IRDA fail in QEMU because it has no models of them |
| `scu` | CPU identification, watchdog protection, mode transitions, counter, and status |
| `scu-reset` | Intentional software reset using the firmware reset-control sequence |
| `scu-wdt-reset` | Intentional watchdog reset; reaching the failure message means the reset did not occur |
| `adc` | ADC registers, conversion, interrupts, and battery voltage measurement |
| `afc` | AFC reference value, output enable, write mask, and firmware-safe nominal value |
| `cgu-*` | Functional timing of CGU clock sources and dividers, PLL lock state, and interrupt routing |
| `rtc` | RTC registers, synchronous/asynchronous operation, timer chain, interrupt sub-node, and `ISNRC` flag commands |
| `vic` | VIC pending state, arbitration, priority masking, acknowledge, IRQ, and FIQ routing |
| `gptu` | Both GPTU instances, T0/T1 concatenation, T2 split mode, reload, and service requests |
| `sccu` | GSM sleep timer, ARM WFI, DSP power-down, standby-clock calibration, and wakeup interrupt |
| `tpu` | TDMA counter clock, modulo overflow, compare interrupts, correction, offset, and frame skip |
| `tpu-ram` | TPU RF/Timer RAM partitioning, widths, timing events, and address pointers |
| `tpu-rf-ssc` | TPU RF SSC direct transfers, formats, clocks, strobe selection, and completion interrupt |
| `tcm` | ITCM and DTCM region registers, memory access, remap, and overlay behavior |
| `usb` | sci-worx USB core and wrapper reset values, BROM start sequence, and interrupt enable masks |
| `usb-ep0` | SETUP, data and status stages, 32-byte packet boundaries and recovery from control STALL |
| `usb-bulk` | IN and OUT from 0 to 513 bytes, FIFO refill, READY, DONE, ARM, COMMIT and terminating ZLP |
| `usb-irq` | Separate READY and DONE masks in both banks, VIC routing and both W1C orders |
| `usb-bus` | SOF, 11-bit frame wrap, host reset, FIFO retention and re-enumeration |
| `usb-stall` | Short IN retries, STALL, CLEAR_FEATURE and restart with DATA0 |
| `usb-fifo` | Shared buffer RAM, FIFO start units, alignment and aliasing |
| `usb-endpoints` | Concurrent EP7 IN and EP8 OUT, independent payloads and DONE acknowledgement |
| `usb-dma-irq` | DMA interrupt groups, EP3 and EP4 masks, packed status and selective W1C across banks |
| `usb-cdc-acm` | CDC ACM port switching and bidirectional bulk DMA |
| `i2c-v1` | I2Cv1 registers, hardware bits, direct flag writes, IRQ transfers, and PMIC SMBus reads |
| `i2c-v1-lib-read` | Every library read in a long series reports its end |
| `i2c-v2` | I2Cv2 registers, IRQ transfers, SMBus, FIFO modes, and bus scan |
| `i2c-v2-dma` | I2Cv2 SMBus transfers through DMA |
| `bt-init` | BRF6150 patch, startup commands, features, buffer sizes and HCI Reset |
| `bt-power` | Hardware reset, CTS and HCI startup with VRF3_EN set and clear |
| `bt-settings` | Device class, scan settings, inquiry access codes, name and temporary address |
| `bt` | Classic Bluetooth inquiry for a discoverable peer advertising Object Transfer |
| `bt-host` | Inquiry cancellation, address filtering and inquiry results with RSSI |
| `bt-hcill` | Sleep, host and controller wake, and rejection of an incoming connection |
| `bt-incoming` | Incoming ACL connection, role discovery and disconnect |
| `bt-acl` | Outgoing ACL connection, disconnect and rejection of the released handle |
| `bt-remote` | Remote version, features, name, RSSI and AFH channel map |
| `bt-policy` | Link supervision timeout, sniff interval and return to active mode |
| `bt-auth` | Link key and PIN requests, pairing refusal and authentication status |
| `bt-pair` | Temporary BlueZ pairing, link key reuse and encryption after reconnecting |
| `bt-sco` | Separate SCO handle, audio packets on the host and independent disconnect |
| `bt-flow-control` | ACL transmit credits across eight fragments and six controller buffers |
| `bt-host-flow-control` | Receive window exhaustion and single-packet credit return |
| `bt-l2cap` | Bidirectional SDUs of 335, 336 and 672 bytes with packet boundaries preserved |
| `bt-rfcomm` | Channel negotiation, modem signals and 2048 bytes each way across credit windows |
| `i2c-fm-radio` | E71 TEA5761UK identification, direct register transfer, and readback |
| `pmic-interrupt` | Dialog PASIC charger interrupt through `PM_INT` and its edge selection; the phone needs a serial cable whose DTR line switches the charger supply |
| `cfi-intel-buffer-abort` | Destructive Intel/ST E8/E9 cross-block buffered-program abort and recovery |
| `ssc` | SSC loopback, serial formats, FIFO modes, interrupts, and errors |
| `ssc-status` | SSC error flags and `WHBCON`, FIFO overflow order, and the moments of the TX and RX requests |
| `ssc-dma` | SSC full-duplex FIFO DMA, bursts, LLI, widths, statuses, and interrupts |
| `dif-v1` | DIFv1 loopback, FIFO modes, interrupts, errors, and complete 32-to-16 BMREG matrix |
| `dif-v1-status` | DIFv1 error flags and `WHBCON`, FIFO overflow order, and the moments of the TX and RX requests |
| `dif-v1-dma` | DIFv1 full-duplex FIFO DMA, bursts, LLI, widths, statuses, and interrupts |
| `usart` | USART loopback, frame modes, FIFO, interrupts, and timeout |
| `usart-requests` | Moments of the USART TX, TB and RX requests, with and without FIFO |
| `usart-line-control` | `CON_R`, `REN` and `BG` changed inside a character, synchronous spacing and IrDA pulses |
| `usart-errors` | Overrun, framing and parity flags against their enable bits; the host sends the bad characters |
| `usart-dma` | USART loopback transfers through DMA |
| `usart-autobaud` | Host-driven baud and frame detection, controls, rejection, echo, and normal-RX handoff |
| `usart-host-rx` | Host receive gating and pseudorandom payload integrity at representative baud rates |
| `usart-irq-rx` | Firmware-style bounded RX FIFO draining and software IRQ retrigger |
| `usart-flow-control` | Loopback CTS gating and automatic RTS threshold; on hardware also physical GPIO levels and the CTS level that the host drives, before and after a software reset (needs a cable with RTS and CTS) |
| `sim-card-dma` | Complete hardware T=0 SELECT through DMA, including data, T0END, and SW1/SW2 |
| `sim-card-timers` | Hardware T=0 character timeout; BWT is skipped without a T=1 card |
| `dif-v2` | DIFv2 IRQ loopback, serial modes, FIFO alignment and bursts, BSCONF, LCD reads, and conversion |
| `dif-v2-dma` | DIFv2 DMA flows, FIFO alignment and bursts, BSCONF, parallel LCD reads, and recovery |
| `dif-v2-clock` | DIFv2 parallel bus clock source: AHB_PER sources and dividers versus FPI1 and AHB |
| `dif-v2-timings` | DIFv2 parallel bus time per byte for every LCDTIM field, firmware profiles, lane formats, and RMC |
| `dif-v2-lcd` | DIFv2 reset values and LCD controller checks: detection, pixel formats, address modes, windows, BGR, visible pattern |
| `ebu-flash` | NOR write protection for CPU and DMA accesses through CS0 and its CS4 alias |
| `cfi-amd-errors` | CF75 S29WS256N buffer abort, program failure, DYB and erase-suspend recovery |
| `cfi-intel` | Safe Intel/ST CFI discovery, identification, geometry, and read commands |
| `cfi-intel-rw` | Intel/ST CFI program, erase, lock, and suspend/resume operations |
| `cfi-intel-regions` | Intel M18 0089:887E main-array program region errors and buffer wrap |
| `cfi-st-regions` | ST M58PR512 0020:8819 program region, lock, command sequence, and erase suspend errors |
| `cfi-intel-efa-rw` | Intel/ST extended flash array program and erase operations |
| `cfi-intel-otp-rw` | Irreversible Intel/ST OTP program and freeze operations; a frozen group is only checked for rejection |
| `s1d-memory` | Epson S1D graphics chip: SRAM blocks at the start, across a 64 KiB page and at the end, and a single word between its neighbours |
| `s1d-i2c` | Epson S1D camera I2C: failed access to an absent slave, sensor identification, and sensor register writes read back; fails in QEMU because the model is incomplete |
| `s1d13732-host` | S1D13732 host protocol: identification, hardware and software reset, held chip select, burst on one register, and interrupted commands; fails in QEMU because the model is incomplete |
| `s1d13732-memory-port` | S1D13732 SRAM port: address latch, increment and wrap, access against the selected direction, rectangles, DMA, and power save; fails in QEMU because the model is incomplete |
| `s1d13732-clock` | S1D13732 PLL, system and pixel clock dividers measured by the panel frame time, power save, and operation from the input clock; fails in QEMU because the model is incomplete |
| `s1d13732-irq` | S1D13732 interrupt line: every manual request with its mask, memory read error, and panel frame event; fails in QEMU because the model is incomplete |
| `s1d13732-gpio` | S1D13732 GPIO outputs in power save and in operation, software reset, and input pull-down; fails in QEMU because the model is incomplete |
| `s1d13732-bypass` | S1D13732 parallel panel bypass sampled on FPDAT0: command and data frames, 16 and 18 bpp streams, and register access after a stream; fails in QEMU because the model is incomplete |
| `s1d13732-serial-bypass` | S1D13732 panel words sent with the panel chip select do not reach or disturb the registers |
| `s1d13732-lcd-if` | S1D13732 panel interface: frame time of parallel and serial data formats, busy and completion flags, pixel data on FPDAT0, and synchronization input; fails in QEMU because the model is incomplete |
| `s1d13732-display` | S1D13732 main and PIP+ windows read back through the capture path: start address, mirror, rotation, pixel doubling, overlay functions and their priority, and look-up table indexes; fails in QEMU because the model is incomplete |
| `s1d13732-resizer` | S1D13732 capture and view resizers: trimming, reduction, and horizontal averaging; fails in QEMU because the model is incomplete |
| `s1d13732-yuv` | S1D13732 YUV/RGB converters in both directions with every transfer mode, output formats, rectangular write, and double buffering; fails in QEMU because the model is incomplete |
| `s1d13732-bitblt` | S1D13732 BitBLT operations, every raster operation, completion interrupt, and operation time; fails in QEMU because the model is incomplete |
| `s1d13732-jpeg` | S1D13732 JPEG codec: encoder output compared byte by byte, inserted marker, size limit, quantization table scaling, decoding of every sampling format, pause after the header, restart marker errors, and FIFO levels; fails in QEMU because the model is incomplete |
| `s1d13732-i2c` | S1D13732 I2C master: acknowledge, START and STOP on the bus lines, transfer enable, and transfer time at every speed used; fails in QEMU because the model is incomplete |
| `s1d13732-camera` | S1D13732 camera port: frame period, capture control and interrupt, scaled frame in SRAM, and JPEG snapshot; fails in QEMU because the model is incomplete |
| `ati-host` | ATI host window: config registers, status port, auto-increment, BAM byte/word/dword/pre-fetch, MM halfword writes, soft reset, CIF_CNTL byte swapping, address increment/sustain/wrap modes for channels A and B, rectangle access, SEL_BE byte writes, BUS_CNTL bit 2 parameter capture, channel B writes and reads, SCRATCH config field, SRAM and unmapped chip memory |
| `ati-clock` | ATI PLL32 and PLL2 setup with VCO calibration, VCLK source and divider, timer rate, clock-test counts, and the STATUS power mode |
| `ati-power` | ATI firmware standby modes 3 and 6: PWM and the 2D engine keep running; wake by an index access and a dummy write |
| `ati-gpio` | ATI GPIO output, receiver enable, and input on the pins the board leaves unconnected; PWM channel 4 period and duty on GPIO19 |
| `ati-i2c` | ATI I2C master: reset values, bus held low by the unpowered camera, NACK from an absent address, prescale timing, camera sensor ID read, VIPCLKO gating |
| `ati-cp-me` | ATI CP microengine: ME RAM, packet input, call/return, type-3 dispatch, and hardware goldens for every ALU, index/base, flow, and output field code |
| `ati-cp-ring` | ATI CP ring with the firmware microcode: type-0/1/2/3 packets, ring wrap and size, WAIT_FOR_INTERRUPT, and WAIT_UNTIL conditions |
| `ati-irq` | ATI `MM_INT0` open-drain output, masking, acknowledgement, and polarity; `MM_INT1` not driven by GEN_INT sources |
| `ati-timing` | ATI engine timing at the reset clocks: `RD_DATA_RDY` latency, 16 bpp solid fill, SRCCOPY, E2 add, blend and scale time per pixel, the E2 hang with DP_DST_DATATYPE 0 and start latency, CP time per type-2 ring dword, CP microengine instruction time, `RD_DATA_RDY` per BAM |
| `ati-2d` | ATI 2D engine: default scissor, solid fills, ROP3 (all 256 codes), DP_WRITE_MSK, scissor, POLYLINE and POLYLINE_SEGMENT lines, SRCCOPY with directions, source clipping, all eight orientations (one with a source colour key), E2 add and subtract with and without clamping, global alpha add, subtract and blends (with SRCBLEND_INV and DSTBLEND weights), ARGB4444/1555 source and destination alpha blends, the LF_SRC2, SRC1_4BPPCPYWEXP and DELTA opcodes, E2 arithmetic on 8 bpp grey and ARGB, E2 nearest and linear scaling (also on 8 bpp grey), PM4 BITBLT_MULTI (colour and monochrome), mono and colour host data, ROP4 with a host data mask, and the HOSTDATA_BLT packet, 8x8 mono and colour brushes, DP_BRUSH_NONE, opaque and transparent 32x1 pens (in lines starting at BRUSH_X), solid-colour and 4 bpp grey sources, linear memory and byte-aligned host data source trajectories, colour compare in copies and fills (including FLIPONEQ, CLR_CMP_MSK and 8 bpp), HILITE colour swap, per-pixel 4 bpp alpha from host data with brush or memory SRC2 and the NEXT_CHAR, TRANS_BITBLT, SET_SCISSORS, PAINT, BITBLT (overlap direction), SMALLTEXT, POLYSCANLINES and PLY_NEXTSCAN packets |
| `ati-display` | ATI display and overlay latches, CRTC frame period and PCLK divider, TFT-CLI frame transfer with the board display mode (control pads, frame time, `TFT_CLI_FRAME_STAT`, channel bytes on the bus per `LCD_TYPE`, engine enable), and `WAIT_UNTIL` `WAIT_VSYNC` and `WAIT_DB_BUF_UPDATE` released by frames |
| `ati-cli` | ATI GEN_INT_STATUS and CLI transfer completion (even, nonzero byte counts), byte time and start latency, byte time against `CLI_PORT_CNTL` `LCD_BUS_WIDTH` and `RGB_FORMAT`, length bits 22, 29 and 31 |
| `ati-bypass` | ATI LCD pads as GPIO (panel detection, bit-banged panel ID) and CLI bypass control through the board bypass pin |
| `ati-tft-cli` | ATI TFT-CLI port in the firmware CPU mode on the board panel: bus bytes of data words for every `RGB_FORMAT` with `LCD_BUS_WIDTH` 2, triggered and continuous frames from chip memory in the panel GRAM, command bytes reach the panel, data bytes are not executed, `COMMAND_IMAGE_PHASE_INVERT`, `RESET_CLI` on LCDD16 |
| `ati-vip` | ATI VIP capture from the board camera sensor (one-frame and continuous capture, plane and pitch layout, frame count, frame period against sensor blanking, routing to the JPEG path), RTDMA channel status and start, buffer ownership with four buffers, the FIFO of finished buffers, JPEG encode (byte-exact streams of known images, camera frame structure), JPEG block YUV scaling |
| `ati-media` | ATI media DSP semaphores; boot of the firmware JPEG codec on media DSP 1, its powerup message, interrupt, and echo reply; decoding of a 64x32 4:2:0 JPEG by that codec, compared with a floating-point decoder |
| `ati-vadsp` | Boot of the firmware audio kernel on media DSP 0 from the in-package SDRAM: address windows, queued memory and register writes, wake-up from sleep, pause and resume |
| `ati-audio-decoder` | Firmware AAC and MP3 decoders on media DSP 0 with streams longer than the input ring, compared with reference PCM |
| `ati-audio` | ATI audio buffers: receive ring (fill, finished entries and time stamps, release, overrun, reset), transmit queue (level, buffer time against the bit clock, reset, timed start) |
| `ati-audio-input` | Tones of the audio processor received by the ATI: sample rate, sample layouts, byte and channel swap, route gates |
| `ati-audio-microphone` | Host tone from the microphone and the PMIC ADC through the ATI to the processor, closed route gates; on hardware the host speaker or headphones must be near the phone |
| `ati-audio-output` | Words that the ATI sends to the audio processor: returned words, transmitter, slots per frame, route gates; reception on the clock that the PMIC drives through the ATI |
| `ati-audio-route` | Loudspeaker sound through the ATI: tone of the audio processor, tone of the ATI transmitter, silent routes; on hardware check the sound with a microphone |
| `ati-dsp-boot` | ATI media DSP reset, `RUN` and `HALT`, reset vector, and special registers after reset |
| `ati-dsp-memory` | ATI media DSP address decoder, window bases, access widths, own and foreign register blocks, unmapped addresses, code fetch from every window |
| `ati-dsp-control` | ATI media DSP mailboxes, semaphores and their read-bus side effect, doorbell, host interrupt latch, `MM_INT0`, access events |
| `ati-dsp-irq` | ATI media DSP software and timer interrupts, levels, masks, priority, and `waiti` |
| `ati-dsp-isa` | Xtensa base instructions of the ATI media DSP on boundary values |
| `ati-dsp-exceptions` | ATI media DSP exception causes, vectors, saved state, absent instructions, returns, and `break` |
| `ati-dsp-flow` | ATI media DSP register windows with overflow and underflow for direct and register calls, `movsp`, and zero-overhead loops |
| `ati-dsp-cache` | ATI media DSP region attributes and TLB probes, cache write-back and invalidation by address and by index, lock, unlock and prefetch, code written by the host, by the core, and by the other core |
| `ati-dsp-timing` | ATI media DSP cycles of cached instructions, memory and register accesses, and `CCOUNT` against SCLK |
| `ati-dsp-hifi` | Every HiFi instruction of the ATI media DSP on random vectors against the C model `ati/dsp/hifi-model.c`, with memory |
| `ati-dsp-benchmark` | Fixed load of the ATI media DSP for speed comparison: CRC-32, windowed recursion, HiFi multiply-accumulate |
| `ati-dsp-opcode-map` | Legal and illegal codes of the ATI media DSP: every 24-bit and 16-bit code that does not leave the scanner, HiFi included |
| `ati-dsp-instructions` | Xtensa arithmetic, memory, branch, call, exception and synchronization instructions of the ATI media DSP on boundary operands: the complete core state after them |
| `ati-dsp-hifi-instructions` | Every HiFi instruction of the ATI media DSP on boundary operands in every relevant mode: the complete core state after it |
| `ati-dsp-windows` | ATI media DSP instructions with registers in every quarter of the window, calls, `entry`, `retw` and `movsp` at every `WINDOWBASE` with many `WINDOWSTART` values; `rotw`, `rfwo`, `rfwu`; HiFi instructions, `rur` and `wur` that overflow the window |
| `ati-dsp-loops` | Zero-overhead loops of the ATI media DSP: counts, last instructions of different kinds, alignment, branches in and out, exceptions in the body, loop registers written directly |
| `ati-dsp-special-registers` | `rsr`, `wsr` and `xsr` of the special registers of the ATI media DSP that a program can change safely, their side effects, and absent numbers; `rur` and `wur` of every user register number |
| `ati-dsp-debug` | `ICOUNT`, `IBREAK`, `DBREAK` and `break` of the ATI media DSP, their levels, order, and combinations |
| `ati-dsp-sequences` | Random programs of the ATI media DSP with loops, branches, memory, and HiFi instructions |
| `ati-dsp-self-modifying` | ATI media DSP code that changes itself: distance to the change, loop bodies, call targets, branch distances |
| `ati-dsp-interrupt-points` | A timer interrupt at the instruction boundaries of ATI media DSP programs: the state equals the state `ICOUNT` stops at, and the resumed program gives the same result |
| `ati-dsp-reach` | Longest jumps, calls, branches, and literal loads of the ATI media DSP; a changed instruction that lies in two pages |

`ebu-flash` uses CFI query and read-array commands without programming or erasing flash.
On the CF75 and E71, either writable window accepts commands where CS0 and CS4 coincide.
On the E71, a narrower writable CS4 leaves the rest of CS0 protected. A wider CS4 keeps its usual priority below CS1 outside CS0. A DMA write to a protected window completes without reaching the chip.
The `ebu` test checks that writable CS5 permits SDRAM writes over protected CS1.
With CS5 mapped separately, DMA completes without error and changes SDRAM only when CS5 is writable.

The self-refresh probe runs from SRAM with interrupts masked until SDRMREF0.SELFREXST confirms that SDRAM is accessible again.
At 26 MHz the test warms up the polling loop, then uses STM_TIM0 to time three batches of 128 iterations.
The idle batch writes the configuration without issuing commands, the calibration batch forces one extra status poll per iteration, and the last batch enters and exits self-refresh.
Subtracting the idle time from both other batches gives the cost of the extra poll and the observed overhead of the transitions.
These differences were 3436 and 3270 STM ticks on the E71, 3447 and 3258 on the EL71.
The test accepts half to one and a half extra polls per transition on average, with the boundaries halfway between zero, one and two extra polls.
This checks for an observable wait and includes software polling costs.

In a separate E71 experiment with ARM and EBU at 26 MHz, the first read after SELFREX showed SELFRENST with zero to two ARM NOPs and SELFREXST with three.
Two NOPs still showed SELFRENST with EBU at 96 MHz, but showed SELFREXST with ARM at 13 MHz and EBU at 26 MHz.
Selecting powered-down PHASE1 before SELFREX still allowed the exit to complete after the first read.
Writing CGU_CON2 during exit gave the same result with the original oscillator selection and with PHASE1 at 96 MHz.
The command sequence follows the Infineon TC11IB System Units manual V2.0, section 14.11.10 and pages 14-105 to 14-106.

`cfi-amd-errors` programs and erases one blank sector outside the first bank, checks the cleanup erase and restores the original DYB.
A second blank sector in the same bank supplies only the address for the confirm cycle.
The CF75 (0001:227E:2230:2200) accepted 29h there and programmed the original page despite the sector restriction in Spansion S29WS-N_00_G0, pp. 31–32.

Table 7.24 distinguishes DQ1 buffer abort from DQ5 program failure.
Tables 7.23–7.24 specify no DQ2 toggling during word programming and leave DQ2 unspecified for buffer status.
On the CF75, DQ2 stayed high while DQ6 toggled during word and buffer programming, buffer abort and DQ5 failure, including after program resume.
On CF75, writing AAAAh over 5555h always left 0000h after reset, but only some attempts raised DQ5.
On hardware the test checks the data after every attempt and skips the DQ5 checks if it cannot observe the failure in 16 attempts.
The suspend case polls another sector in the same bank and checks DQ5 after program resume.
With DQ5 set, the CF75 ignored a word write whose program command came from another bank.
Two consecutive F0h resets left both target words erased.
QEMU reports failure whenever a loaded word would require a zero-to-one transition.
Unloaded words do not participate in verification.

Both region tests select a locked block in a blank 1 MiB range on CS0.
They require a successful blank check before unlocking and verify the entire block and its protection after cleanup.

The Intel test follows Numonyx M18 309823-10, sections 9.5–9.6 and table 38.
The E71 loads the count from D[8:0] as shown in the buffered programming flowchart, despite the overflow warning on page 89.
Count 0200h accepts one word and FE01h accepts two.
An extra data word instead of confirmation returns 0x00B0 and leaves the region erased.
On an E71 with 0089:887E, a nine-word object write starting two bytes into an erased region succeeded despite the alignment caution in section 9.6.
A two-word write starting at byte 1022 put the second word at byte zero of the same region.
A single word with zero bits in a B half returned 0x0390, including in an object region.

The ST test passes on EL71.
The chip differs from the M58PR512LE datasheet: a single word in a B half also sets SR8, and an unaligned object program succeeds.

`cfi-intel-buffer-abort` uses a detected blank, non-lock-down erase block and the geometry reported by that flash. It
unlocks the block for the test, verifies the affected write buffer, cross-block word, and both full-block CRCs, then
restores the original lock state. It skips destructive access if no suitable block or Intel/ST buffered-program command
set is found.
