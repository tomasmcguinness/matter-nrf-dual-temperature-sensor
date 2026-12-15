# Wiring and flashing the custom PCB

This guide covers the PCB revision with a lithium battery connector and an LDO regulator, using
an nRF54L15-DK as the SWD probe.

## The board

| Part | What it is |
|---|---|
| `U1` | MinewSemi ME54BS0x module (nRF54L15) |
| `U3` | MCP1700 LDO (SOT-23): converts the battery voltage to the module's supply rail |
| `Batt1` | 2-pin JST PH (2.00 mm) battery connector. The `+` pin is marked on the silkscreen |
| `Probe1`, `Probe2` | 2-pin JST PH connectors for the NTC thermistor probes |
| 6-pin header | SWD debug header (2.54 mm) |

The module runs from the LDO output, **not** directly from the battery.

> [!WARNING]
> Plug the battery into **`Batt1`**, never into `Probe1` or `Probe2`. A probe connector routes
> pin 2 straight to an analog input of the module, which will not survive the battery voltage.
>
> JST PH battery leads do not use a standard polarity. Check that the red wire lands on the `+`
> pin of `Batt1` before plugging the battery in.

### Debug header

From top to bottom, as printed on the silkscreen:

| Silkscreen | Signal | Notes |
|---|---|---|
| `GND` | Ground | |
| `RST` | nRESET | |
| `IO` | SWDIO | |
| `CLK` | SWDCLK | |
| `VDD` | LDO output (module supply) | Connect to the probe's **VTref** |
| `5V` | LDO input, tied to battery `+` | Supply input when no battery is fitted |

> [!CAUTION]
> Never connect `5V` to the probe's VTref: the probe would drive the SWD lines at battery
> voltage. And never feed `5V` from a supply while a battery is plugged into `Batt1`: it is wired
> straight to the battery's positive terminal.

## Powering the board

The SWD cable does not power the board: VTref only lets the probe sense the target voltage.
Choose **one** of these:

- **Battery** (recommended): a lithium cell in `Batt1`. Leave `5V` unconnected.
- **External supply**: no battery, and 3.3 V to 5 V on the `5V` pin (the MCP1700 accepts up to
  6 V). Do not inject a voltage directly on `VDD`: it would back-feed the LDO through its output.

## Wiring the nRF54L15-DK as a probe

Use the DK's **DEBUG OUT** connector (10-pin, 1.27 mm, marked "3.6V Max"), not DEBUG IN/TRACE.
The DK only switches its on-board debugger to the external target when it senses a voltage on
VTref, so the board must be powered.

### With a 10-pin (1.27 mm) to 20-pin (2.54 mm) ARM JTAG adapter

These adapters print the JTAG signal names next to the pins. Wire by those labels:

| Adapter label | SWD signal | PCB header |
|---|---|---|
| `VREF` | VTref | `VDD` |
| `TMS` | SWDIO | `IO` |
| `TCK` | SWCLK | `CLK` |
| `RESET` | nRESET | `RST` |
| `GND` | Ground | `GND` |

Leave every other pin unconnected, including `TDO` (SWO, only used for tracing). On some probes,
pins 2 and 19 can carry 5 V.

If your adapter has no labels, use the standard ARM 20-pin JTAG/SWD pinout. Pin 1 is `VREF`
(square pad or triangle), and the odd pins share its row:

```
 1  3  5  7  9  11 13 15 17 19
 2  4  6  8  10 12 14 16 18 20
```

`VREF` is pin 1, `TMS` pin 7, `TCK` pin 9 and `RESET` pin 15. Every even pin from 4 to 20 is `GND`.

### With a 10-pin (1.27 mm) cable directly

Standard ARM Cortex Debug pinout:

| 10-pin cable | Signal | PCB header |
|---|---|---|
| 1 | VTref | `VDD` |
| 2 | SWDIO | `IO` |
| 3 | GND | `GND` |
| 4 | SWDCLK | `CLK` |
| 10 | nRESET | `RST` |

If the signal names printed on your adapter disagree with these tables, trust the adapter.

## Building and flashing

From `firmware/`, inside the NCS toolchain shell:

```sh
west build -p -b nrf54l15dk/nrf54l15/cpuapp -- -DFILE_SUFFIX=minewsemi
```

With the board powered and wired, check that the probe can see it:

```sh
nrfutil device list
```

Then flash. Use `--recover` the first time, because the module ships with protected firmware. It
erases the whole chip, including any Matter commissioning data:

```sh
west flash --recover
```

Later flashes only need:

```sh
west flash
```

## Troubleshooting

If `west flash` reports that no target was found, check in this order:

1. The board is powered: battery in `Batt1`, or a supply on `5V`.
2. VTref is wired to `VDD`. Check what the probe actually sees: run `JLinkExe`, then `st`. The
   `VTref` it reports must match the voltage measured between `GND` and `VDD` on the board. If it
   does not, the DK is not sensing the board and is still talking to its own on-board chip. Do not
   run `--recover` until it matches, or you will erase the DK's chip instead. Note that
   `JLinkExe` may update the DK's debugger firmware the first time it connects.
3. The cable is the right way round at the DK and at the adapter: pin 1 is the red stripe.
4. The cable is plugged into DEBUG OUT, not DEBUG IN/TRACE.

## Notes

- The schematic labels `U3` as a 1.8 V MCP1700, but the BOM lists an MCP1700T-2202E (2.2 V). On
  an assembled board, `VDD` measured 2.2 V with the battery fitted, which matches the BOM.
- Some boards carry an ME54BS03, the variant with a U.FL antenna connector. You can flash it
  without an antenna, but Thread needs one to work properly.
- With the LDO in the supply path, the SAADC's internal VDD input reads the regulated rail, not
  the battery voltage.
