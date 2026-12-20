# E2E tests

Tests over the AT interface of the running phone firmware.

- Test `NAME`: `NAME/NAME.ts` or `NAME/NAME.py`, arguments: one serial port per phone.
- `phones = N` in `tests.toml` starts N emulators with random IMSIs; the number of a phone is the last 9 IMSI digits (`AT+CIMI`).
  `PMB887X_PHONES` holds a JSON array with the `microphone` and `speaker` WAV paths of each phone (8 kHz mono).
  Append PCM to `microphone` in real time; the runner keeps the files of a failed run.
- Shared code: `lib/`.

```sh
./run.sh gsm-ppp [SERIAL]                                                          # phone
tools/unit.py -d siemens-el71 -f EL71.bin -u e2e/gsm-ppp                                 # emulator, built-in network
tools/unit.py -d siemens-el71 -f EL71.bin -u e2e/gsm-ppp -- --gsm-trxmux 127.0.0.1:5750  # emulator, network from bts/
```

| Test | Checks |
| --- | --- |
| `gsm-creg` | Network registration and signal level |
| `gsm-ppp` | Network registration, GPRS attach, PPP, ping to 1.1.1.1 |
| `standby` | The phone stays on and registered for 60 s without the data cable, when its firmware sleeps. On the phone start it with the cable unplugged and plug it in after the message |
| `gsm-call` | Two phones call each other through the `bts/` network: AT-only dial and answer, the call stays active while three Harvard sentences pass each way, speech correlation, level and dropouts (emulator only) |
| `gprs-operator-proxy` | WAP and MMS through operator HTTP proxies, WAP gateways and MMS centers in the `bts/` network (emulator only) |
