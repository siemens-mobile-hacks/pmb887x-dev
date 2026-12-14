# Chip pinouts

Run `perl tools/gen_chips.pl > chips.json` from the BSP root. CI publishes the same file.
Each entry under `chips` uses the TOML filename without its extension as the identifier.
CPU maps come from the existing CPU pinout files and use the CPU and package as the identifier.

- `name` preserves the part number or schematic label. Generic labels do not establish an ordering code.
- `package` gives the known package or the family inferred from a PCB drawing. It can be omitted when unknown.
  For surface-mount parts with no specific outline code, `SMD` may include the terminal count or body dimensions.
  See [package evidence](packages.md) for sources, footprint comparisons and unresolved variants.
- `pins` maps pin numbers or ball coordinates to signal names. Repeated signal names are valid.
  A question mark means the function is unknown. NC and RESERVED retain their explicit meanings.
- `grouped` contains ranges printed without individual coordinates.
- `unnumbered` lists contacts without known numbers. Array order carries no physical meaning.

These maps describe schematic symbols. Check package completeness before using a map for a footprint.
PMB6812 variants preserve the two names for pad 49. NLAS5223BMNR2G has conflicting symbols for pins 6 and 7.
The standard map follows https://www.onsemi.com/pdf/datasheet/nlas5223b-d.pdf#page=1.
The reversed map records the conflicting schematic labels.

SN74AUC1G08YZPR uses A, B and Y for the YZP terminals A1, B1 and C2 as listed on page 3 of
https://www.ti.com/lit/ds/symlink/sn74auc1g08.pdf. The two inputs can have different test points.
