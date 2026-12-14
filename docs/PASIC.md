# PASIC PMIC families

PASIC is the common register superset for the Dialog Mozart and ST Twigo4 PMIC families. The register map was
reconstructed from the EL71 firmware and the reset dumps in `qemu/hw/arm/pmb887x/i2c/d1094xx.c`.

The common model is intentionally a superset. A register present in `D1094XX.cfg` is not necessarily implemented by
every physical chip.

## Identification

`pasic_init` at `0xA04FA504` reads register `0x00`. The completion path decodes it as follows before
`pasic_init_registers` at `0xA057C960` applies family-specific initialization:

```c
model = id & 0x07;
revision = id >> 3 & 0x0f;
vendor = id >> 7;
signature = id & 0x87;
```

| Signature | Vendor | Model | Firmware family |
|---:|---|---:|---:|
| `0x84` | Dialog Mozart | 4 | 0 |
| `0x04` | ST Twigo4 | 4 | 1 |
| `0x85` | Dialog Mozart | 5 | 2 |
| `0x05` | ST Twigo4 | 5 | 3 |
| `0x86` | Dialog Mozart | 6 | 4 |
| `0x06` | ST Twigo4 | 6 | 5 |
| Other | Unknown | - | 15 |

The firmware uses the signature to select behavior. Revision remains a separate value and affects some D1094xx
register locations.

## Firmware API

The reconstructed high-level API names are kept in the Ghidra project and `lib/data/trace/EL71_errors.json`.

| Area | Functions |
|---|---|
| Initialization | `pasic_init` (`0xA04FA504`), `pasic_init_registers` (`0xA057C960`) |
| Generic access | `PASIC_SetRegister` (`0xA04FA434`), `PASIC_ReadReg` (`0xA04FCF44`) |
| Power | `PASIC_SetSupply` (`0xA04F9274`), `PASIC_SetVoltage` (`0xA04FB3E4`), `PASIC_PowerOff` (`0xA04FD51C`) |
| Status | `PASIC_ReadTurnoffReason` (`0xA04FD4E8`), `PASIC_ReadIrqStatus` (`0xA04FD6D4`), `PASIC_ReadChargeStatus` (`0xA01ABD78`) |
| Charger | `PASIC_SetChargeEnabled` (`0xA04FB79C`), `PASIC_SetChargeCurrent` (`0xA04FB884`) |
| Light and vibra | `PASIC_SetLightControl` (`0xA04FB628`), `PASIC_SetLight` (`0xA04FBA84`), `PASIC_SetSliMode` (`0xA04FB458`), `PASIC_SetVibra` (`0xA04FBC84`) |
| Audio levels | `PASIC_SetAmplifierGain` (`0xA04FBE78`), `PASIC_SetAdcSampleRate` (`0xA04FC7C0`), `PASIC_SetDacSampleRate` (`0xA04FC8D0`) |
| Audio routing | `PASIC_ControlPushPullAmplifier` (`0xA04FC06C`), `PASIC_SwitchMux` (`0xA04FC6B8`), `PASIC_SetMuxInput` (`0xA04FCB10`) |
| Audio paths | `PASIC_MonoControl` (`0xA04FCBA8`), `PASIC_StereoControl` (`0xA04FCCD0`), `PASIC_AdcControl` (`0xA04FCE14`), `PASIC_DacControl` (`0xA04FCEAC`) |
| Audio interfaces | `PASIC_ConfigureStereoMode` (`0xA04FC9E0`), `PASIC_I2sRxControl` (`0xA04FBD48`), `PASIC_I2sTxControl` (`0xA04FBDE0`), `PASIC_SetAuxAudioControl` (`0xA04FCA78`) |
| Tone | `PASIC_ClickControl` (`0xA04FC42C`) |
| Other blocks | `PASIC_DdpsControl` (`0xA04FCFCC`), `PASIC_SetOutportMode` (`0xA04FD084`), `PASIC_ControlResource` (`0xA04FD31C`) |

The direct register accesses group as follows:

| API path | Registers |
|---|---|
| Initialization | `00-0C`, `10`, `14-19`, `40-5A` |
| Generic register access | `00-19`, `3F-5D` |
| Supply control | `06-0B`, `14`, `4D` |
| Charger control and status | `10`, `11` |
| Interrupt handling | `01-04` |
| Light and vibra | `0C`, `12-19`, `47` |
| Audio | `40-5D` |
| DDPS | `20` |
| OUTPORT | `58` |

`PASIC_ReadReg` returns the firmware shadow byte without starting an I2C read. `pasic_write_reg` performs masked
updates where the firmware must preserve protected bits, notably in registers `0x03`, `0x0A`, and `0x10`.

## Known parts and dumps

| Part | ID | Model | Revision | Vendor | Firmware family |
|---|---:|---:|---:|---|---:|
| D1094BB | `0x9C` | 4 | 3 | Dialog Mozart | 0 |
| D1094DB | `0xFC` | 4 | 15 | Dialog Mozart | 0 |
| D1094EC | `0x94` | 4 | 2 | Dialog Mozart | 0 |
| D1094ED | `0x85` | 5 | 0 | Dialog Mozart | 2 |
| D1094ED | `0x25` | 5 | 4 | ST Twigo4 | 3 |
| D1601AA | `0x86` | 6 | 0 | Dialog Mozart | 4 |

IDs `0x04`, `0x05`, and `0x06` are recognized by the firmware, but no complete reset dumps for these exact IDs
are currently available. ID `0x25` was observed on hardware; it is not one of the saved emulator dumps.

Only registers which differ between the available 128-byte reset dumps are listed below.

| Register | D1094EC | D1094ED | D1601AA | D1094DB | D1094BB |
|---:|---:|---:|---:|---:|---:|
| `0x00` | `0x94` | `0x85` | `0x86` | `0xFC` | `0x9C` |
| `0x01` | `0x00` | `0x00` | `0x00` | `0x00` | `0x04` |
| `0x05` | `0x08` | `0x20` | `0x04` | `0x01` | `0x00` |
| `0x0A` | `0x0E` | `0x06` | `0x06` | `0x0E` | `0x0E` |
| `0x10` | `0x00` | `0x00` | `0x00` | `0x00` | `0x20` |
| `0x14` | `0x22` | `0x22` | `0x22` | `0x22` | `0x02` |
| `0x1D` | `0xA5` | `0xB3` | `0x82` | `0x77` | `0x7A` |
| `0x1E` | `0x44` | `0x80` | `0x45` | `0xD1` | `0x4A` |
| `0x1F` | `0x0C` | `0x0C` | `0x0C` | `0x04` | `0x00` |

## Interrupts

`pasic_irq_init` at `0xA04FA29C` installs a rising-edge handler on the PMIC interrupt input. The handler schedules
a high-level callback, and `PASIC_ReadIrqStatus` at `0xA04FD6D4` reads both status bytes:

| Register | Bit | Firmware interpretation |
|---:|---:|---|
| `IRQ_STATUS_1` (`0x01`) | 0 | Charger event, state 1 |
| | 2 | PMIC overtemperature |
| | 3 | Read `CHARGE_STATUS` |
| | 5 | Audio regulator A undervoltage |
| `IRQ_STATUS_2` (`0x02`) | 0 | SIM regulator A undervoltage |
| | 1 | Supply short circuit |
| | 2 | Unexpected charging |
| | 3 | Unknown event 4 |
| | 4 | Charger event, state 2 |
| | 5 | Battery overvoltage |

`IRQ_MASK_1` and `IRQ_MASK_2` use one mask bit per status bit; a set bit masks the corresponding interrupt.
`PASIC_ReadChargeStatus` temporarily unmasks `IRQ_STATUS_1.3`, reads register `0x11`, then restores the mask and
clears the cached status bit.

Both status registers are read for each interrupt. A set bit may therefore be a previously latched event rather
than the source of the current interrupt.

## Family differences

The D1094xx and D1601xx maps share the regulator, charger, light, audio, OUTPORT, and DDPS registers currently
known to the firmware. Confirmed differences are:

| Feature | D1094xx | D1601xx |
|---|---|---|
| VBOOST | Supply control at `0x07.2` | Integrated converter controlled at `0x07.2` |
| LED pattern bytes `0x15-0x19` | Not used by the firmware | Available |
| VLPREG enable | `0x07.4` on legacy revisions, otherwise `0x4D.6` | `0x4D.6` |

The EL71 firmware selects the legacy D1094xx VLPREG location for:

- family 0, revisions 9 and 15;
- family 1, revisions below 3.

All other recognized variants use `SWITCH_MUX_2.VLPREG_EN` at `0x4D.6`.

Families 4 and 5 support the five-byte LED1/LED2 pattern block. The observed firmware modes are:

| Mode | `LIGHT_CONTROL[1:0]` | `15 16 17 18 19` |
|---:|---:|---|
| 0 | `0` | `00 00 00 00 00` |
| 1 | `1` | `00 00 00 00 00` |
| 2 | `3` | `01 00 00 00 00` |
| 3 | `3` | `00 01 00 01 00` |

The bit order and timing of the pattern bytes are unknown. Dialog family 4 writes the pattern block during
initialization; ST family 5 initializes the shadow bytes without sending that write.

## Charge status

The firmware treats `CHARGE_STATUS` (`0x11`) as one raw byte:

```c
current_ma = raw < 0x1f ? 0 : ((raw >> 5) + 1) * 200;
```

This conversion does not establish a hardware bit-field boundary. Values `0x00-0x1E` and the unused low bits for
higher values remain undocumented.

## Metadata

`lib/data/peripheral/pmic/D1094XX.cfg` is the shared register map for the D1094XX and D1601XX families.
QEMU uses the same key-click generator and watchdog for both families.
The revision selects the initial register dump.

## D1601AA measurements

The connected phone reported BENQ-SIEMENS E71 in flash, PMB8876 revision 10 and
Dialog ID 0x86 over I2C. The following measurements apply to this specimen.
The EL71 board definition selects a different part (D1094ED). EL71v45 in Ghidra
provided the register sequence, not a measurement of that part.

### Key click

`PASIC_ClickControl` (0xA04FC42C) writes 0x44 and 0x46. `key_click_play`
(0xA06E2886) sets MONO_CONTROL bit 3 before restoring gain path 2. The factory
sequence 44=79, 46=67, 42=08, 44=62 produces seven cycles at about 2881 Hz.
It works even though the path is muted when the counter starts.

| Code | 0x44 bits 7:6, measured Hz | 31 cycles, ms | 0x46 bits 6:5, inferred duty |
|---:|---:|---:|---:|
| 0 | 1460 | 21.23 | 1/8 |
| 1 | 2881 | 10.76 | 2/8 |
| 2 | 4377 | 7.08 | 3/8 |
| 3 | 5762 | 5.38 | 4/8 |

The columns describe independent controls. Microphone capture at 48 kHz shows
a harmonic series consistent with rectangular pulses. For harmonic k, changing
duty from 1/8 to d scales the magnitude by abs(sin(kπd)/sin(kπ/8)).
Comparing the same harmonic at the same frequency cancels the speaker and
microphone response. At 2881 Hz the first three measured ratios were
1.84/1.41/0.76, 2.39/0.99/0.42 and 2.58/0.00/1.08. The measurement does not
resolve electrical polarity, DC offset, absolute voltage or edge shape.
Increasing 0x44 bits 5:0 from 0x1C to 0x22 attenuated the fundamental by
8.2–8.7 dB, close to the firmware gain scale of 1.5 dB per code. 0x39 mutes.

* 0x46 bits 4:0 load the number of cycles on start. Zero gives no sustained tone
  and bit 3 is clear by the first read. Bit 7 of 0x46 reads zero.
* The first start after boot adds about 2.5 ms before the audible burst.
  The delay returned after 1000 ms idle and was absent after 900 ms. Results
  varied at 950 ms. The regression uses 850 and 1100 ms away from the boundary.
* 0x42 bit 3 reads high while active and clears on completion. Writing one again
  while high leaves the original end time. Writing zero stops the sound, and
  setting it again starts a full burst.
* Replacing 31 with 2 or 15 at 6 ms does not shorten that burst. Changing the
  frequency from 1460 to 2881 Hz at 6 ms shortens it to about 14 ms, consistent
  with counting the remaining cycles at the new rate. Changing modulation
  changes the spectrum within a burst. Muting cuts sound without stopping the timer.

Run from the emulator root with a microphone next to the phone. Stop recording
after the test. The audio check needs a quiet room and unclipped 48 kHz PCM.

```sh
parec --channels=1 --rate=48000 --format=s16le --file-format=wav /tmp/click.wav &
mic=$!
(cd bsp/unit && BOARD=siemens-e71 ./run.sh pmic-click) | tee /tmp/click.log
kill -INT "$mic"
wait "$mic"
python tools/audio_check.py /tmp/click.wav /tmp/click.log
```

The register checks start two I2C reads around each warm deadline, 530 µs
before and 60 µs after it. A read takes about 460 µs. The first must see a
busy generator and the second an idle one. Cold starts have a separate window.

The BSP reports each start time relative to the STM epoch, both programmed
bytes and the action in AUDIO-EXPECT lines. The analyzer aligns this schedule
with the recording and checks all 16 frequency/duty pairs. It estimates the
cycle count of each long burst from the separation of the spectral nulls
around the fundamental. It compares harmonics above the noise floor at each
frequency. At 5762 Hz only the fundamental was strong enough on this microphone.
Additional slots exercise gain, mute, zero length, late unmute, cancellation,
retrigger, frequency and duty changes, and a mute interval inside a burst.
The rest of the recording must stay quiet, allowing isolated switching transients.
Use `tools/unit.py -d siemens-e71 -u pmic-click --audio-capture` for QEMU.

### PM_WADOG

Both transitions service the external watchdog. Rewriting the same level
halfway through the period does not extend it. With automatic BSP servicing
suppressed and the CPU watchdog off, the last complete STM timestamp sent
over UART before power loss was as follows.

| POWER bits 1:0 | Last timestamp, µs | Approximate deadline, s |
|---:|---:|---:|
| 0 | 2953494 | 2.954 |
| 1 | 5908232 | 5.908 |
| 2 | 11816531 | 11.817 |
| 3 | 23632106 | 23.632 |

The final UART samples were about 0.37–0.39 ms apart. They give lower bounds,
not exact electrical shutdown times. Finer repeated code 0 runs ended near
2.9537–2.9541 s. A practical model is 2954 ms times 2^code.

The minimum interval stayed near 372 ms for all four codes.
Descending sweeps tripped at 371.25–371.90 ms.
In fixed trains, 372.2 ms survived ten transitions, 371.8 ms failed on the fourth and 371 ms failed on the first.
The measurements do not establish a single microsecond threshold.
The next boot repeatedly read `TURNOFF_REASON` bit 2 (0x04) after early service and bit 1 (0x02) after expiry.

TURNOFF_REASON clears on read. Without clearing a pending late event we
observed 0x06 on the next boot after early service. Each test drains the
previous reason and checks that a second read returns zero before starting.

Run from `bsp/unit` with `BOARD=siemens-e71 ./run.sh NAME`.

| Name | Check |
|---|---|
| `pmic-watchdog-min-0`, `pmic-watchdog-min-3` | Alternate at 373 ms and finish with opposite early edges at 369 ms. |
| `pmic-watchdog-0` through `pmic-watchdog-3` | Require expiry within (2954 ± 10) ms times 2^code. Rewrite the same GPIO level halfway through. |
| `pmic-watchdog-change-0`, `pmic-watchdog-change-1` | Change 0 to 1 or 1 to 0 at 800 ms. The new deadline is relative to the last edge. |

Each test uses two boots.
BOOT_STAGE exchanges the stage number before the timed section.
EXPECT_REBOOT announces the lower bound without waiting for a host response.
Execution beyond the upper bound prints an error.
The host allows a zero byte at power loss and requires the BootROM to accept the same payload again.
Only the second boot can report success, after reading the expected reason (0x04 for early service, 0x02 for expiry).
With `-W`, a watchdog trip returns the emulator to serial boot on the same UART and preserves the pending reason.
Without `-W`, the board requests power-off and QEMU exits.
