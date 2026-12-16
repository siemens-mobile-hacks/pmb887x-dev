# E2E tests

Tests over the AT interface of the running phone firmware.

- Test `NAME`: `NAME/NAME.ts` or `NAME/NAME.py`, argument: serial port.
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
| `gprs-operator-proxy` | WAP and MMS through operator HTTP proxies, WAP gateways and MMS centers in the `bts/` network (emulator only) |
