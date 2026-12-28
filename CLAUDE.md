# Aquarium lighting: QuinLED An-Penta-Plus + ESPHome

Planning so far took place in a claude.ai conversation (December 2026). This file summarizes the decisions so work can continue from here.

## Language
All code, comments, documentation, UI labels and commit messages in this project must be in English.

## Goal
The aquarium LED lighting has so far been controlled by a TC421 WiFi timer (5 channels, half-hour/hour steps, closed app). It is being replaced by a **QuinLED An-Penta-Plus** running **ESPHome** firmware. The controller has arrived but is not wired in yet. The TC421 stays in service until then.

## Hardware
- **Controller:** QuinLED An-Penta-Plus (ESP32, 5 analog PWM channels, 10 A each, approx. 30 A total; WiFi and Ethernet; USB-C programming via a CH340 USB-serial chip). It ships with WLED, which will be replaced with ESPHome.
- **Lamp:** common positive (common anode), 5 strings. The largest is approx. 54 W, the next approx. 40 W, the rest are smaller; approx. 150 W total at most.
- **Power supply:** built into the lamp or the lid. The voltage is unknown, either 12 V or 24 V. **It must be measured with a multimeter before wiring**, at the TC421 input. Also check whether it connects with a DC plug or screw terminals. The Plus has a screw-terminal power input, so a plug would require a DC jack → screw terminal adapter.
- **Connectors** (source: https://quinled.info/quinled-an-penta-plus-board-terminals):
  - Front: power input (red +, black −, 7.62 mm); green 5-pole: 3 button inputs, GND, 3.3 V; USB-C; RP-SMA antenna; Ethernet; I²C (Stemma QT/Qwiic, JST SH 1.0 mm).
  - Back: 2 red 2-pole positive outputs (each location with an 8 A fuse); black L1, L2 and L3–L5 dimmed outputs; orange and blue (buck converter and addressable LED, not used).
  - The + wires of the strings must be distributed between the red outputs according to load (the 54 W string should go on a separate one). The − wires go to L1–L5.
  - The two poles of the L1 connector are the same channel (split from one MOSFET), and likewise for L2.
  - **To verify:** whether the lamp has a separate + wire per string or one shared + wire. One shared wire at 12 V (12.5 A) would exceed the 8 A fuse of a single output slot.
- **GPIO mapping:** per the official pinout guide: https://quinled.info/quinled-an-penta-plus-pinout-guide/: L1 = 33, L2 = 32, L3 = 12, L4 = 4, L5 = 2; buttons 36, 39, 34; I²C SDA 15, SCL 16.
- **RTC module (DS3231):** none for now. If one is added later, buy a version with a Stemma QT/Qwiic connector for the I²C port.
- **Water temperature:** a separate project with its own ESP32 and DS18B20, **out of scope here**.

## Functional requirements
1. **Channel groups:** white, grow (plant light) and blue (evening mood light). L5 is blue. **OPEN:** whether L1–L4 are white or grow (`aquarium.yaml` contains placeholders).
2. **Mode selector:** Automatic, Party, Manual (sliders, for testing), Off.
3. **Automatic mode (sun simulation):**
   - Sunrise, noon, sunset, night (blue light), compressed into a few hours.
   - White rises earlier and sets later than grow. At dawn and in the evening a little blue softens the transition; after sunset the blue mood light is on.
   - Smooth transitions (recalculated every few seconds, no steps).
   - Parameters adjustable in the web interface without recompiling, and persistent across power outages (`restore_value`): start of day, sunrise and sunset duration, midday peak per group, intensity and duration of the evening blue light.
   - **Seasonal day length, derived automatically from the date:** two parameters, winter and summer day length. It changes smoothly between them from day to day: longest at the end of December, shortest at the end of June, because there is more natural light in summer. Equal values give a fixed day length.
   - Time zone: Europe/Budapest (daylight saving time is handled automatically).
4. **Party mode:** NOT an effect or flashing. The selected groups run at **100% for X hours** (X is adjustable), can be switched off at any time, and return to automatic on their own when the time expires. Switching on and off uses a gentle fade of a few minutes (adjustable). **OPEN:** whether blue should also go to 100%.
5. **Off mode:** everything off, and it stays off until switched back on.
6. **After a power outage:** the last mode is retained. The light must stay off until valid time is available (SNTP).
7. **Physical button** (optional) on the green button input: a short press changes the mode, a long press switches off.

## Control and logic
- All logic runs on the controller, without cloud, server or Home Assistant.
- ESPHome `web_server`: browser interface, and REST calls with curl (for example `/select/.../set?option=...`, `/number/.../set?value=...`).
- Remote access through the existing Tailscale setup, no port forwarding.
- Home Assistant can discover it automatically later (`api:`), but there is currently no HA.

## Logging
- Directly to InfluxDB 2.8 (running in Docker on the Synology, already used for other projects) with ESPHome `http_request`: POST to `/api/v2/write`, with an `Authorization: Token ...` header, in line protocol format. No external component is needed.
- What: the current value of the channels or groups, and the mode. Visualized in Grafana.
- A logging failure (for example, the NAS being unreachable) must not affect light control.

## Workflow
- Compiling and uploading happen on the Mac: `pip3 install esphome`, `esphome run aquarium.yaml`. The first upload is over USB-C, then OTA (WiFi).
- Secrets (WiFi, InfluxDB token, OTA password) may only be stored in `secrets.yaml`, which must not be put under version control.
- Test on the desk first, on USB power only (interface, modes, timing), and only then wire in the lamp.
- The YAML must be readable and commented, because it is the "original" program that gets backed up to the NAS. (The old TC421 program could not be read out; this must not happen again.)

## Open questions
- Power supply voltage (12 V or 24 V) and connection type (plug or screw).
- Assignment of L1–L4 to white or grow (L5 = blue is decided).
- Whether the lamp has one shared + wire or one per string.
- Start of day, winter and summer day length, duration of the blue light.
- Whether blue should also go to 100% in Party mode.
