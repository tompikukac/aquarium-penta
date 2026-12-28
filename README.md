# Aquarium light controller

Controls a 5-string aquarium LED lamp with a [QuinLED An-Penta-Plus](https://quinled.info/quinled-an-penta-plus/) running [ESPHome](https://esphome.io). It simulates sunrise, midday, sunset and a blue evening light. Everything runs on the controller: no cloud, no server, no Home Assistant.

**Status:** first version for desk testing. It has not run on the controller or been connected to the lamp yet.

## Wiring

![Wiring diagram](docs/wiring.svg)

### Outputs

| Output | GPIO | String | Group |
|---|---|---|---|
| L1 | 33 | 54 W (suggested) | to be decided |
| L2 | 32 | 40 W (suggested) | to be decided |
| L3 | 12 | smaller | to be decided |
| L4 | 4 | smaller | to be decided |
| L5 | 2 | to be identified | **blue** |

GPIOs come from the [official pinout guide](https://quinled.info/quinled-an-penta-plus-pinout-guide/). If the blue string turns out to be the 54 W or 40 W one, it still goes on L5: every channel is rated for 10 A. The two poles of the L1 terminal are the same channel, and so are the two poles of L2.

### Before connecting the lamp

1. **Measure the supply voltage** at the input of the old TC421 timer. The controller accepts 12–48 V, but it passes the supply voltage straight to the LEDs.
2. **Check the positive wires of the lamp.** The diagram assumes a separate + wire for each string. If the lamp has only **one shared + wire**, do not connect it to a single red output slot: at 12 V, 150 W is 12.5 A, and each slot has an 8 A fuse. At 24 V it is 6.3 A, which fits.
3. **Find out which string is which** and note the groups in the table above.

| Load | at 12 V | at 24 V |
|---|---|---|
| 54 W string | 4.5 A | 2.3 A |
| 40 W string | 3.3 A | 1.7 A |
| All strings, 150 W | 12.5 A | 6.3 A |

### Rules

- Disconnect the power before touching any wire, and check the polarity before switching on.
- The negative wires of the strings go **only** to L1–L5, never to the negative of the power supply. The light could not be dimmed or switched off otherwise.
- Do not leave the TC421 connected to the strings together with the new controller.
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
| Manual | One slider per output, for testing and for identifying the strings |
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
