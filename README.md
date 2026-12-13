# Traktor

Lights, indicators and horn for a ride-on tractor, built as an Arduino Uno shield.

![3D render of the Traktor shield](docs/images/traktor-3d-iso.png)

The shield drives four LED lamps through constant-current drivers, sounds a horn with adjustable volume, and switches a motor output. Four push buttons control everything: horn, left and right indicators (both together for hazard lights), and lights.

## Features

- **4 LED lamp channels** (front left/right, rear left/right): PT4115 buck LED drivers, about 500 mA each
- **Indicators and hazard lights:** about 90 flashes per minute, running on top of the normal lights
- **Lights:** a short press toggles them. Holding for 2 s flashes the front lights twice with two short honks.
- **Horn:** sounds while the button is held. Volume is set with the trimmer R25 on the board (PWM).
- **Motor / power output:** a low-side switch with five MOSFETs in parallel, on whenever the Arduino runs
- **Protection (rev2):** reverse-polarity diode, TVS on the supply, flyback diodes on horn and motor, series resistor and zener on every button input

## Repository layout

| Path | Contents |
|---|---|
| `src/main.cpp` | Firmware (PlatformIO, Arduino framework) |
| `platformio.ini` | Build configuration, environment `uno` |
| `Pinout.md` | Arduino pin assignment |
| `Traktor.kicad_sch`, `Traktor.kicad_pcb` | KiCad 10 schematic and 4-layer PCB |
| `production/` | Gerbers and drill files (zip), JLCPCB BOM and placement file |
| `docs/wiring-guide.html` | Wiring guide with diagram. Open it in a browser. |
| `docs/images/` | 3D renders of the PCB |

## Firmware

Requires [PlatformIO](https://platformio.org/).

```sh
pio run                                       # build
pio run -t upload                             # build and flash (auto-detects the port)
pio run -t upload --upload-port /dev/ttyUSB0  # or name the port explicitly
```

On Linux, Uno clones with a CH340 USB chip can be grabbed by the `brltty` service. If the port shows up and disappears again, remove it with `sudo apt remove brltty`.

### Pin map

| Pin | Function | Direction |
|---|---|---|
| D2 | Horn button | input, active low |
| D5 | Indicator left button | input, active low |
| D6 | Indicator right button | input, active low |
| D9 | Lights button | input, active low |
| D3 | Horn (PWM) | output |
| D4 / D7 / D8 / D12 | Lamp front left / front right / rear left / rear right | output (driver DIM) |
| D10 + D13 | Motor / power output (rev2 uses D10, rev1 uses D13) | output |
| A0 | Horn volume trimmer R25 | analog input |

The firmware drives both D10 and D13, so the same build runs on both board revisions. See `Pinout.md` for details.

## Hardware

| Top | Bottom |
|---|---|
| ![PCB top side](docs/images/traktor-3d-top.png) | ![PCB bottom side](docs/images/traktor-3d-bottom.png) |

### Board revisions

| | rev1 (first batch) | rev2 (this branch) |
|---|---|---|
| Flyback diodes horn / motor | none: add externally across each load | on board (D9, D10) |
| Reverse-polarity protection | none | D11 |
| Supply TVS | none | D12 (SMAJ15A) |
| Button inputs | must only be switched to GND | 1 kΩ + 5.6 V zener |
| Motor output pin | D13 (motor twitches during bootloader) | D10 |

The design assumes a **12 V battery**. The 20 V MOSFETs and the 15 V TVS are not suitable for 24 V systems.

### Wiring

Open [`docs/wiring-guide.html`](docs/wiring-guide.html) for the full diagram and checklist. In short, with pin 1 the left screw of each terminal block:

| Terminal | Pin 1 | Pin 2 | Pin 3 | Pin 4 |
|---|---|---|---|---|
| CN1 power | Battery + (fused) | GND | Horn − | Motor − |
| CN2 buttons | Horn | Indicator left | Indicator right | Lights |
| CN4 lamp + | Front left | Front right | Rear left | Rear right |
| CN3 lamp − | Front left | Front right | Rear left | Rear right |

- Buttons are momentary and switch to GND. CN2 has no GND pin, so take ground from CN1 pin 2 or battery −.
- Horn + and motor + go straight to the fused battery +. Only their − side goes to the board.
- Lamp − is **not** ground. Wire each lamp only between its CN4 and CN3 pin.
- The motor output switches on as soon as the Arduino boots.

### Manufacturing (JLCPCB)

1. Upload `production/Traktor_gerbers.zip`: 4 layers, 1.6 mm.
2. Choose PCB assembly on **both sides**, then upload `production/bom.csv` and `production/positions.csv`.
3. Check part stock and the placement preview, especially diode orientation.
4. J1–J4 (Arduino headers) have no LCSC part, so solder them yourself.

To regenerate the production files after changing the PCB, use the KiCad Fabrication Toolkit plugin, or export Gerbers and drill files with `kicad-cli`.

### 3D renders

The images in `docs/images/` are rendered with `kicad-cli` (KiCad 10). The JLCPCB part models are referenced through `${KICAD10_3RD_PARTY}`, so point that variable at your 3rd-party folder:

```sh
R="kicad-cli pcb render --quality high --background opaque -w 1600 -h 1100 -D KICAD10_3RD_PARTY=$HOME/.local/share/kicad/10.0/3rdparty"
$R --perspective --rotate '-40,0,30' --zoom 0.8 -o docs/images/traktor-3d-iso.png Traktor.kicad_pcb
$R --side top    -o docs/images/traktor-3d-top.png    Traktor.kicad_pcb
$R --side bottom -o docs/images/traktor-3d-bottom.png Traktor.kicad_pcb
```

With the Flatpak build of KiCad, use `flatpak run --command=kicad-cli --filesystem=home org.kicad.KiCad` in place of `kicad-cli`.

## License

© 2026 Timo Klein

| Part | License |
|---|---|
| Hardware (KiCad, Gerbers, production files), images, documentation | [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/), see [`LICENSE`](LICENSE) |
| Firmware (`src/`, `include/`, `lib/`, `test/`, `platformio.ini`) | [PolyForm Noncommercial 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0), see [`LICENSE-FIRMWARE`](LICENSE-FIRMWARE) |

You may build, modify and share this project, **but not use it commercially**. This includes selling boards, kits or finished assemblies. Whenever you share it, credit the author, for example:

> Traktor by Timo Klein, CC BY-NC 4.0, with a link to this project

Modified versions must be marked as modified. For commercial use, please ask the author.

**Contact:** [info@etechnik-klein.de](mailto:info@etechnik-klein.de)
