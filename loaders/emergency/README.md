# Emergency Recovery

The regular `./build.sh` builds the Siemens EL71 recovery, boot stub and serial loader.
Initialize `third_party/fatfs` and `third_party/sieffs` in the BSP checkout before building.
All paths below are relative to `bsp/loaders/emergency`.

## ARM tests with serial TAP

Build the emulator with `tools/build.sh` from the emulator repository root.
Run a selected target from that root with the BSP runner. It reads the board and media arguments from
`bsp/unit/tests.toml` and uses the fullflash paths from `tools/unit.toml`.

```sh
tools/unit-all.py --no-build recovery-elf
tools/unit-all.py --no-build -d siemens-s75 recovery-ffs-disk
```

Each target links the Recovery sources, BSP drivers and `bsp/unit/test.c` for ARM.
The runner loads the binary into emulated SDRAM and reads TAP 13 over serial.
The guest reports failed prerequisites with the expression, source file and line.
SD tests require dosfstools and format a disposable 32 MiB FAT16 image in the board's build directory.
Tests that write media check the QEMU ID before accessing them. Keep the default read-only fullflash
backing so NOR writes stay in the emulator. FFS tests require formatted FFS_0 and FFS_1 partitions
and use plain TCG for repeated filesystem scans.

| Target | Board | Coverage |
| --- | --- | --- |
| `recovery-elf` | EL71 | Load ELF files from FAT, relocate, zero fill and validate segment and entry bounds |
| `recovery-sd` | EL71 | SDSC capacity, multi-block PIO through the last sector, recovery after an invalid read and power off |
| `recovery-flashing` | EL71 | Restore from SD, cancel at an erase boundary, verify MD5, apply VKP and check parser limits |
| `recovery-flash-disk` | S75 | Read and write across two CFI chips, preserve adjacent sectors and protect FAT metadata |
| `recovery-ffs-disk` | EL71, S75 | Write and remount ELKA and SGOLD2 volumes, reject corrupt chains, cache exhaustion and oversized files |
| `recovery-vkp` | EL71 | Compare parser validity and ordered write digests with a supplied patch corpus |

For `recovery-vkp`, run `python3 tools/vkp-compare.py /path/to/patches --limit 3` from this directory.
The tool prepares a temporary read-only NOR image of patches and reference results from `@sie-js/vkp`,
then invokes `tools/unit.py`. Only the guest executes the Recovery parser and compares the results.

## E71, EL71 and S68 in QEMU

Initialize both submodules from the BSP directory with `git submodule update --init third_party/fatfs third_party/sieffs`.
Install the BSP pnpm workspace once.
The scenarios need Node.js 22.12+, Python 3, ImageMagick 7, dosfstools, sfdisk and mtools.
For exFAT and backup verification, install `guestfish` from libguestfs with dosfstools and exfatprogs
available in its appliance.
Run these commands from `bsp/loaders/emergency`.

```sh
pnpm --dir ../.. install --frozen-lockfile
./build.sh
./tests/qemu.js EL71 restore -t cancel-everything --fullflash /path/to/EL71.bin
./tests/qemu.js E71 storage fullflash --fullflash /path/to/E71.bin
./tests/qemu.js S68 vklay backup --fullflash /path/to/S68.bin
```

Vitest runs one QEMU instance at a time. Use `-t` with a test name or regular expression to restrict a file.
The default dump is `~/Documents/Siemens/backup/emu/<model>.bin`.
The boot, restore, media and patch tests use known identities and layouts from those dumps.
The E71 warning case also needs the EL71 dump.
The VKP checks use the sibling `patches-src/emergency_menu/build/emergency_menu.vkp`
and `patches/patches/EL71v45/10773-BS_SM_Black_EL71sw45_fixed2.vkp` fixtures.

To filter by test name or select a reporter, run Vitest from `tests/`.
Direct runs default to EL71.
Set `RECOVERY_MODEL` and optionally `RECOVERY_FULLFLASH` to select the phone and source dump.

```sh
cd tests
pnpm exec vitest list
RECOVERY_MODEL=E71 pnpm exec vitest run qemu/vklay.test.ts -t BSL
pnpm typecheck
```

Use a 64 MiB image with a supported bootcore and formatted Siemens FFS.
Each scenario boots a temporary patched copy. Tests that require SD use a disposable partitioned card.
`guestfish` formats and populates the exFAT partition. After the phone stops, it opens the card read-only
to extract backups and run the filesystem checker on the partition.
TypeScript sends keys and captures PPM frames over the QEMU monitor.
`Screen.ts` matches bitmap columns against the regular and bold glyphs in `recovery/font.c`.
The display stays active inside the emulated phone even when QEMU hides the host window.
The runner talks directly to QEMU over loopback USB/IP.
It requires no kernel USB/IP attachment, privileged mount or physical phone.
Screenshots go to `build/usb-shots/<model>/<scenario>/`.
The images are temporary.

| Scenario | Checks |
| --- | --- |
| `boot` | Normal boot, service mode, missing or broken loader, identity and OTP, reboot. |
| `restore` | FAT16, FAT32, SDHC, SDXC, model and layout warnings, region selection, complete restore and cancellation. |
| `media` | Multiple backups, card full, cancellation, MD5 corruption, MMC and exFAT. |
| `patch` | Installed bootcore, VKP apply and revert, conflicts and progress. |
| `backup` | Select EELITE on the phone, wait for MD5 verification and compare the saved SD file with NOR. |
| `vklay` | Split BSL handshake, bad checksum and retry, DTR reconnect, VKD boot sequence, Chaos identification, read, blank check, full NOR CRC, rejected writes and 256 KiB programming. |
| `fullflash` | Read the entire FAT volume, run fsck.fat, compare FULLFLASH.bin and every BLOCKS file, write across an erase boundary and verify Bootcore protection, opt-in and automatic relocking. |
| `storage` | Read SD and all three FFS partitions, compare all exported files before and after remount, create, copy, move, grow, truncate and delete files, check attributes and timestamps, eject, remount and verify the backing images. |
| `sync` | BOT stalls, phase errors, sense clearing, reset during WRITE(10), retry and discard after failed FUA and eject, BSL timeout after switching to V-Klay, unchanged NOR. |

The storage tests use mtools on a local copy of each USB disk, send the changed sector ranges with WRITE(10) and read them back before and after SYNCHRONIZE CACHE.
SD and Fullflash also replay 32 sectors at LBA 0 and 129 sectors at LBA 1, reset with one packet outstanding, delay the final 64-byte packet and check the separate 13-byte status.
Scenarios check the USB identity, progress text and spinner, including during a 512-sector read.

Add a scenario as `tests/qemu/<name>.test.ts`.
Both Vitest and the launcher discover the file automatically.
Import `test` from the local fixture to get a fresh phone.
Select menu items by text so rearranging the menu does not change the scenario.
Call `await phone.stop()` before checking the backing images directly.
Otherwise the fixture stops QEMU after the test.

```ts
import { test } from "./fixture.ts";

test("opens phone information and returns to the main menu", async ({ phone }) => {
	await phone.select("Phone info");
	await phone.waitTitle("Phone info");
	await phone.shot("info");
	await phone.press("Back");
	await phone.waitTitle("Emergency Recovery");
});
```

**The regular Siemens build can erase and program NOR in all three modes.**
The Bootcore checkbox only affects the Fullflash mass storage session.
V-Klay uses the Chaos protocol independently.

## Recovery menu

Siemens recovery reports BenQ-Siemens as the USB manufacturer, the model and function as the product, and the IMEI as the serial number when available.
SCSI product names include the model and disk role.

* **Start V-Klay via USB** exposes a CDC ACM serial port.
  Select `tools/Recovery-64MiB.vkd` in V-Klay and connect normally, with loader upload enabled.
  Use the profile only with a running recovery.
  It sends a short marker instead of executable code.
  The port waits for `AT` and answers `C0`.
  After `30` it accepts a little-endian 16-bit length, that many bytes and their XOR.
  A failed checksum returns `1C` and requests another length, payload and checksum.
  A valid transfer returns `C1 A5`.
  Recovery discards the uploaded bytes and runs its built-in Chaos handler, starting with `A` → `R`.
  DTR alone produces no data.
  Use `python3 tools/chaos-status.py` during a manual session to inspect operation, address, byte count and speed via a vendor request on EP0.
  Binary transfers stay on the serial port.
  Memory reads are restricted to detected flash windows.
* **Mount Fullflash via USB** creates a FAT16 volume named after the model, such as `EL71`.
  Press **Start** to keep Bootcore protected.
  To allow writes to the first 256 KiB for this session, mark **Enable write to Bootcore** with the center key before pressing **Start**.
  The box resets on each entry.
  Any WRITE(10) overlapping protected bytes fails with DATA PROTECT before any part of that command reaches NOR.
  `FULLFLASH.bin` covers the entire image.
  `BLOCKS` contains `BCORE.bin`, `FIRMWARE.bin` and the regions detected in the image, including EEPROM and FFS partitions.
  These files map the same physical bytes.
  Edit one view at a time and remount before reading another view through a host filesystem cache.
  Open the existing file in place without truncation.
  Renaming, resizing and replacing files are unsupported.
  Each write preserves other bytes of the affected CFI erase blocks.
* **Mount SD & FFS via USB** releases the local SD filesystem and exposes the original SD sectors on LUN 0.
  No card is formatted.
  The filesystem label on the card is preserved.
  LUN 1 (e.g. `EL71 FFS`) exposes the Siemens partitions as `FFS_0`, `FFS_1` and `FFS_2` under one FAT root.
  A missing FFS returns SCSI NOT READY / MEDIUM NOT PRESENT.
  Eject the disks on the host before leaving the menu.

The ordinary Siemens restore and patch functions are separate from USB write protection.
