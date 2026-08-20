# Traktor – Pin Assignment Sheet

## Digital Outputs  (N-Channel MOSFET drivers, active HIGH)

| Pin | Signal      | Description              |
|-----|-------------|--------------------------|
| D3  | HUPE_OUT    | Horn PWM (Timer2B ~490 Hz) |
| D4  | VL          | Vorne Links              |
| D7  | VR          | Vorne Rechts             |
| D8  | HL          | Hinten Links             |
| D12 | HR          | Hinten Rechts            |
| D13 | PWR_OUT     | Always ON (power output) |

## Digital Inputs  (active LOW, internal pull-up — connect to GND when pressed)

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
