# Traktor – Pin Assignment Sheet

## Digital Outputs  (N-Channel MOSFET drivers, active HIGH)

| Pin | Signal      | Description              |
|-----|-------------|--------------------------|
| D3  | HUPE_OUT    | Horn PWM (Timer2B ~490 Hz) |
| D4  | VL          | Vorne Links              |
| D7  | VR          | Vorne Rechts             |
| D8  | HL          | Hinten Links             |
| D12 | HR          | Hinten Rechts            |
| D10 | PWR_OUT     | Always ON (power output), rev2 board |
| D13 | PWR_OUT     | Always ON (power output), rev1 board — firmware drives both D10 and D13 |

## Digital Inputs  (active LOW, internal pull-up — connect to GND when pressed)

Each input has a 1 kΩ series resistor + 5.6 V zener clamp, so an accidental 12 V on an input is survivable.

| Pin | Signal      | FSM function             |
|-----|-------------|--------------------------|
| D2  | HUPE_IN     | Horn button              |
| D5  | BL          | Blinker Links            |
| D6  | BR          | Blinker Rechts           |
| D9  | LICHT       | Lights on/off toggle     |

## Analog Input

| Pin | Signal | Description                      |
|-----|--------|----------------------------------|
| A0  | POT    | Horn volume (potentiometer 0–5 V)|

## Power

| Pin | Description        |
|-----|--------------------|
| VCC | 5 V supply         |
| GND | Ground             |
