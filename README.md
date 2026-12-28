# Aquarium light controller

Controls a 5-channel aquarium LED lamp with a [QuinLED An-Penta-Plus](https://quinled.info/quinled-an-penta-plus/) running [ESPHome](https://esphome.io). It simulates sunrise, midday, sunset and a blue evening light. Everything runs on the controller: no cloud, no server, no Home Assistant.

**Status:** first version for desk testing. It has not run on the controller or been connected to the lamp yet.

## Wiring

![Wiring diagram](docs/wiring.svg)

### Outputs

| Output | GPIO | Strips | Group | Power | at 12 V | at 24 V |
|---|---|---|---|---|---|---|
| L1 | 33 | White, rails A + B | white | 54 W | 4.5 A | 2.3 A |
| L2 | 32 | Grow, rails A + B | grow | 38 W | 3.2 A | 1.6 A |
| L3 | 12 | White, rails C + D | white | 24 W | 2.0 A | 1.0 A |
| L4 | 4 | Grow, rails C + D | grow | 18 W | 1.5 A | 0.8 A |
| L5 | 2 | Blue, rails C + D | blue | 16 W | 1.3 A | 0.7 A |

GPIOs come from the [official pinout guide](https://quinled.info/quinled-an-penta-plus-pinout-guide/). The diagram shows each channel once, with a branch to its two rails. L1 and L2 have two poles each, already joined on the board, so rails A and B can use one pole each and need no external connector. L3, L4 and L5 have one pole each: join the wires of rails C and D before the terminal, for example with a lever connector.

### Positive wires

Each rail has one shared + wire, fed from one end. Every rail gets its own fused output slot:

| Slot | Rail | Power | at 12 V | at 24 V |
|---|---|---|---|---|
| +A1 | A | 46 W | 3.8 A | 1.9 A |
| +A2 | B | 46 W | 3.8 A | 1.9 A |
| +B1 | C | 29 W | 2.4 A | 1.2 A |
| +B2 | D | 29 W | 2.4 A | 1.2 A |

The total is 150 W: 12.5 A at 12 V. The wires between the power supply and the controller carry all of it. **Do not join the + wires of the rails** into one output slot, because each slot has an 8 A fuse.

### Before connecting the lamp

1. **Measure the supply voltage** at the input of the old TC421 timer. It is probably 12 V. The controller accepts 12–48 V, but it passes the supply voltage straight to the LEDs.
2. **Label the wires** of each rail (+, white, grow, blue) before disconnecting the TC421.

### Rules

- Disconnect the power before touching any wire, and check the polarity before switching on.
- The negative wires of the strips go **only** to L1–L5, never to the negative of the power supply. The light could not be dimmed or switched off otherwise.
- Do not leave the TC421 connected to the strips together with the new controller.
- The orange and blue terminals are not used.
- Keep the controller and the connections away from water and condensation, and leave a drip loop in the cables.

## Installation

```sh
pip3 install esphome
cp secrets.example.yaml secrets.yaml   # then fill in your own values
esphome run aquarium.yaml
```

Do the first upload over USB-C, with **no power supply and no lamp connected**. This replaces the factory WLED firmware. Later uploads go over WiFi.

Then open `http://aquarium-light.local`.

## Modes

| Mode | What it does |
|---|---|
| Automatic | Follows the simulated day |
| Party | Selected groups at 100% for the set time, then back to Automatic. The other groups follow the schedule |
| Manual | One slider per output, for testing |
| Off | Everything off until another mode is selected |

The mode and all settings survive a power outage. After a restart the light stays **off in every mode** until the controller gets the time from the internet.

An optional push button between button input 1 and GND steps through the modes. Holding it for 1 to 10 seconds, then releasing it, switches the light off.

## Settings

All of these are in the web interface. The defaults are starting points, not decisions.

| Setting | Default | Notes |
|---|---|---|
| Day start | 11:00 | Start of sunrise |
| Winter / summer day length | 10 h / 8 h | Sunrise to the end of sunset. Changes a little every day: longest in late December, shortest in late June. Equal values give a fixed length |
| Sunrise / sunset duration | 60 / 60 min | |
| Grow delay | 30 min | Grow rises this much after white, and sets this much before it |
| White / grow / blue midday peak | 80 / 80 / 30% | |
| Dawn blue level | 20% | Softens the sunrise |
| Evening blue level / duration | 30% / 2 h | Mood light after sunset |
| Party duration / fade | 3 h / 3 min | |
| Party white / grow / blue at 100% | on / on / off | |

The percentages are perceived brightness. With the default `gamma` of 2.0, 50% means a quarter of the full power.

Which output belongs to which group is set at the top of `aquarium.yaml` (`l1_group` … `l5_group`). Changing it needs a new upload.

## Remote control with curl

```sh
curl -X POST -d "" "http://aquarium-light.local/select/Mode/set?option=Party"
curl -X POST -d "" "http://aquarium-light.local/number/Party%20duration/set?value=4"
curl "http://aquarium-light.local/sensor/L1%20level"
```

The web interface has no password. Use it on the home network or through a VPN, and do not forward its port to the internet.

## Logging

Turn on **InfluxDB logging** in the web interface to write the five output levels and the mode to InfluxDB 2.x once a minute (measurement `aquarium_light`). The address and token are in `secrets.yaml`. The light keeps working if the server is unavailable.

## Files

| File | Purpose |
|---|---|
| `aquarium.yaml` | ESPHome configuration and control loop |
| `sun_profile.h` | The sun curve and seasonal day length |
| `tests/test_sun_profile.cpp` | Test for the curve; runs on a computer, command in the file |
| `secrets.example.yaml` | Template for `secrets.yaml` |
| `docs/wiring.svg` | Wiring diagram |
