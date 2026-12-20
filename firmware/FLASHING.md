# Wiring and flashing the custom PCB

This guide covers the PCB revision with a lithium battery connector and an LDO regulator,
programmed over SWD through the DEBUG OUT connector of a Nordic DK.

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

## Choosing a probe

Use the **DEBUG OUT** connector of a Nordic DK (10-pin, 1.27 mm), not DEBUG IN/TRACE. The DK's
on-board debugger then programs the external board instead of its own chip.

| DK | Result | Notes |
|---|---|---|
| **nRF5340 DK** (PCA10095) | Works | Recommended. Its own chip is an nRF5340, so an nRF54L15 answering can only be the PCB |
| nRF54L15-DK (PCA10156) | Did not switch to the PCB | See below |

On the nRF54L15-DK, pin 3 of DEBUG OUT is not a ground but `SELECT`, which must be tied to ground
on the external board (a standard Cortex adapter does this through its pin 3 `GND`). Even with
`SELECT` grounded, its VDD set to 1.8 V and SWD enabled in the Board Configurator, the
nRF54L15-DK kept talking to its own chip. Its J-Link also reports `VTref=3.300V` whatever the
target, so that reading cannot tell you which chip is connected.

A J-Link or another external SWD probe plugged into the same cable should also work.

## What you need

| Item | Type | Connects |
|---|---|---|
| Ribbon cable | "Cortex Debug" IDC cable, 10 pins (2x5), 1.27 mm pitch, female to female, keyed, wired straight through. The red stripe is pin 1 | DK DEBUG OUT to the adapter |
| Adapter | Cortex 10-pin 1.27 mm to ARM JTAG 20-pin (2x10) 2.54 mm, with the signals printed on it. A 2x5 1.27 mm to 2.54 mm breakout also works | Ribbon cable to the jumper wires |
| 5 jumper wires | Dupont, female to female, 2.54 mm | Adapter to the PCB header |

Keep the whole run from the DK to the board as short as you can: Nordic asks for 10 cm at most.

## Wiring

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

The DK needs a ground on pin 3 of its connector (`SELECT` on the nRF54L15-DK) and, on the nRF5340
DK, on pin 9 (`GND DETECT`). A standard adapter ties those pins to its `GND`. Check it with a
continuity tester between the adapter's `GND` and pins 3 and 9 of its 10-pin connector.

### With a 10-pin (1.27 mm) breakout

| 10-pin cable | Cortex signal | nRF54L15-DK DEBUG OUT | PCB header |
|---|---|---|---|
| 1 | VTref | VTG | `VDD` |
| 2 | SWDIO | SWDIO | `IO` |
| 3 | GND | `SELECT` | `GND` |
| 4 | SWDCLK | SWDCLK | `CLK` |
| 5 | GND | GND | `GND` |
| 9 | GND detect | not connected | `GND` |
| 10 | nRESET | RESET | `RST` |

If the signal names printed on your adapter disagree with these tables, trust the adapter.

## Building

The application uses MCUboot, so it must be built with **sysbuild**. Run west from the NCS
installation, inside its toolchain, and point it at this application:

```sh
cd /opt/nordic/ncs/v3.4.1
nrfutil toolchain-manager launch --ncs-version v3.4.1 -- \
  west build --sysbuild -p -d <repo>/firmware/build -s <repo>/firmware \
  -b nrf54l15dk/nrf54l15/cpuapp -- -DFILE_SUFFIX=minewsemi
```

Running west from the NCS installation matters if this repository sits inside another west
workspace, for example a plain Zephyr checkout in a parent directory. west would then pick up that
workspace instead, and build the application alone, without MCUboot. The image would not boot.

A good build has `mcuboot/`, `firmware/` and `matter_factory_data/` directories under `build/`.

## Flashing

With the board powered and wired, check which chip the probe reaches:

```sh
nrfutil device list
nrfutil device device-info --serial-number <probe serial>
```

`device-info` must report an `nRF54L15`. To be sure it is the PCB and not the DK's own chip,
unplug the board's battery and run it again: it must now fail. If it still answers, the DK is
talking to its own chip.

> [!CAUTION]
> `--recover` erases the whole chip the probe is connected to. Run it only once the test above
> shows that the probe reaches the PCB, or you will erase the DK instead.

Then flash, from the NCS installation as for the build. Use `--recover` the first time, because
the module ships with protected firmware. It erases the whole chip, including any Matter
commissioning data:

```sh
nrfutil toolchain-manager launch --ncs-version v3.4.1 -- \
  west flash -d <repo>/firmware/build --recover --dev-id <probe serial>
```

`west flash` programs three images in turn: MCUboot, the Matter factory data and the signed
application. Each one ends with "flashed successfully". Later flashes do not need `--recover`.

## Troubleshooting

If the probe cannot reach the board, check in this order:

1. The board is powered: battery in `Batt1`, or a supply on `5V`. Measure 2.2 V between `GND`
   and `VDD`.
2. `VREF` on the adapter reads the same 2.2 V: the jumper wire from `VDD` is good.
3. The DK's pin 3 (and pin 9 on the nRF5340 DK) is grounded through the adapter.
4. The cable is the right way round at the DK and at the adapter: pin 1 is the red stripe.
5. The cable is plugged into DEBUG OUT, not DEBUG IN/TRACE, and the whole run is under 10 cm.
6. On an nRF54L15-DK, if all of the above is right and the DK still answers with its own chip,
   use an nRF5340 DK or an external J-Link.

Note that `JLinkExe` may update a DK's debugger firmware the first time it connects.

## Notes

- The schematic labels `U3` as a 1.8 V MCP1700, but the BOM lists an MCP1700T-2202E (2.2 V). On
  an assembled board, `VDD` measured 2.2 V with the battery fitted, which matches the BOM.
- Some boards carry an ME54BS03, the variant with a U.FL antenna connector. You can flash it
  without an antenna, but Thread needs one to work properly.
- With the LDO in the supply path, the SAADC's internal VDD input reads the regulated rail, not
  the battery voltage.
