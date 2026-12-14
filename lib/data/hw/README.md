# Hardware catalog

Run these commands from the BSP root. CI publishes both files alongside metadata.json.

```sh
perl tools/gen_chips.pl > chips.json
perl tools/gen_boards.pl chips.json > boards.json
```

With no argument, gen_boards.pl runs gen_chips.pl itself.

## Board files

Use the same filename as in lib/data/board. The slug joins the hardware and emulator
exports. For a CPU signal, look up the board in metadata.json and match the GPIO
by orig_name to obtain its alias. Keep GPIO configuration in the emulator board.

```toml
cpu = "D1000"

[chips]
D1000 = "pmb8876-bga293"
D5100 = "brf6150"

[pins.D1000]
include = ["siemens-sg2-pins.toml"]

[pins.D5100]
unused = ["IO4"]
tp = {
	HCI_RX = "SW_TP5100"
}
```

Each chip reference identifies one instance. A repeated designator on another sheet
gets a PDF page suffix, such as U101-p122. The chip type is a key in chips.json.
Only components with an identified map are listed. A schematic may show optional parts.

Use the chip's own signal names. A shared net may have different names at each end.
Place shared definitions in board/include with top-level `unused` and `tp` fields.
Includes apply in order, then the instance. Unused lists accumulate. A later test point
entry replaces the earlier entry for that signal. A value can be one name or an array.
An unused signal can still have a test point. Missing entries carry no connectivity claim.

The schematic survey covers the CPU and each mapped external component on the 27 boards.
An instance with no identified unused signal or test point has no pins section.
An open pin or a pin wired only to a test pad counts as unused. Links marked NA or
NOSTUFF may be absent from production boards. Check the TOML comments for series
resistors and assembly options. Test point labels can repeat on different sheets,
as on the KE850 memory and audio sheets. A shared label alone does not establish a net.

Leave unknown and reserved terminals out. A terminal named NC can have a test point
when the chip has a single numbered NC terminal and the schematic shows the connection.
For example, C65 Z1500 routes C1 to SW_TP1505.

In boards.json, boards[slug].cpu gives the CPU reference. Each entry under
boards[slug].chips has a type and optional pins. Each signal under pins may have
unused set to true, a test_points array, or both.
