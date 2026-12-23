# ATI media DSP cases

A case is a complete core state and a small program. The core runs it until the first exception, then the complete state is compared with the state captured on real hardware.

| File | Contents |
|---|---|
| `gen_CORPUS.pl` | The cases of a corpus, written with `add_case()` from `XtensaCases.pm` |
| `CORPUS-cases.inc` | Generated: initial states and assembled code |
| `CORPUS-golden.inc` | Imported: words that the programs change on hardware |
| `cases.c` | The test `ati-dsp-CORPUS` of every corpus |
| `check-cases.sh` | Runs a corpus on the C model of the core on the host and compares it with the golden; fails on any difference |

`interrupt-points` and `reach` have their own tests and no golden.

The generators need `xtensa-dc233c_zephyr-elf` binutils from the Zephyr SDK; `XTENSA_TOOLS` sets another prefix.

## Changing a corpus

```sh
./gen_instructions.pl                  # writes instructions-cases.inc
./gen_instructions.pl --clear-golden   # the test now prints the states
cd ../../.. && ./run.sh ati-dsp-instructions | tee capture1.log
./run.sh ati-dsp-instructions | tee capture2.log
ati/dsp/cases/gen_instructions.pl --import-hardware capture1.log capture2.log
ati/dsp/cases/check-cases.sh instructions
```

The import needs two equal captures with equal results of both cores. Study every difference between the golden and the model in the Xtensa manual before you change the model.
