# Smart House

A functional smart-home prototype built on the **ESP32** and **Arduino UNO R3**. It combines RFID access control, direction-aware intruder detection, automatic lighting and heating, a mobile control app, Telegram alerts, and over-the-air (OTA) firmware updates into a single system.

> Originally developed as a term paper for the *Microcontrollers* course at the Faculty of Electrical Engineering, University of Montenegro.

---

## Features

- **RFID access control** — an RFID-RC522 reader unlocks the door (simulated with a green LED) for authorized cards stored in the microcontroller's memory.
- **Direction-aware intruder detection** — two optocoupler beams on the Arduino UNO detect the *direction* of movement through the doorway. An unauthorized entry triggers a buzzer alarm and a Telegram alert; entering shortly after a valid card scan does not.
- **Automatic & manual lighting** — a photoresistor drives automatic mode (light on when dark, off in daylight); lighting can also be toggled manually from the app.
- **Automatic & manual heating** — a DHT11 sensor measures temperature; in automatic mode the heating (simulated with a red LED) switches on below 23 °C. Manual override is available from the app.
- **Mobile app (MIT App Inventor)** — switches lighting and heating between automatic and manual, and displays the live temperature, all over MQTT.
- **Telegram alerts** — intruder warnings are pushed to the user through a Telegram bot.
- **OTA firmware updates** — new firmware can be flashed remotely by publishing a firmware URL over MQTT.

---

## System architecture

```
[2x optocouplers] --> [Arduino UNO R3] --(direction signal, via voltage divider)--> [ESP32]
                                                                                      |
        RFID-RC522 · DHT11 · photoresistor · buzzer · LEDs  <------------------------ +
                                                                                      |
                                          Wi-Fi / MQTT  <----> [Mobile app + Telegram bot]
```

The **Arduino UNO** is dedicated to reading the two optocouplers and decoding the direction of passage. It reports the result to the **ESP32**, which acts as the central hub: it handles RFID access, the sensors and actuators, Wi-Fi/MQTT connectivity, Telegram notifications, and OTA updates.

---

## Hardware

- ESP32-WROOM-32D microcontroller
- Arduino UNO R3 microcontroller
- RFID-RC522 module
- DHT11 temperature and humidity sensor
- 2 × optocouplers
- Photoresistor
- Buzzer
- Resistors, LEDs, jumper wires
- 3 × breadboards

---

## Repository structure

| File | Description |
|------|-------------|
| `SmartHome.ino` | Main firmware for the **ESP32** — RFID access control, lighting, heating, alarm, Telegram alerts, MQTT, and OTA updates. |
| `DualChannel_Direction.ino` | Firmware for the **Arduino UNO R3** — reads the two optocouplers and determines the direction of movement, then signals the ESP32. |
| `pitches.h` | Note-frequency definitions used for the buzzer melodies; included by `SmartHome.ino`. |
| `SmartHome.pdf` | Full project report — working principle, app screenshots, KiCad schematic, and photos of the assembled circuit. |
| `Mobile App/` | The MIT App Inventor application — contains the editable `.aia` source and the installable `.apk` build. |

---

## Getting started

### Requirements

- [Arduino IDE](https://www.arduino.cc/en/software) with ESP32 board support installed
- Libraries: `MFRC522`, `PubSubClient`, `DHT sensor library`
  (`WiFi`, `HTTPClient`, and `Update` ship with the ESP32 core)

### Configuration

Before flashing, set your own values in `SmartHome.ino`:

- **Wi-Fi** — `ssid` and `password`
- **MQTT broker** — `mqttServer` / `mqttPort` (defaults to the public `broker.emqx.io`)
- **Telegram** — `botToken` and `chatID`
- **Authorized cards** — the RFID UIDs allowed to unlock the door

> **Keep your credentials private.** Store secrets (Wi-Fi password, Telegram bot token, chat ID) in a separate `secrets.h` file and add it to `.gitignore` so they are never committed to the repository.

### Flashing

1. Upload `DualChannel_Direction.ino` to the **Arduino UNO R3**.
2. Place `pitches.h` in the same folder as `SmartHome.ino`, then upload `SmartHome.ino` to the **ESP32**.
3. Wire the boards per the schematic in `SmartHome.pdf`, connecting the Arduino's direction outputs to the ESP32 inputs through the voltage divider.

---

## MQTT reference

The ESP32 subscribes to `esp32/input` (control) and `esp32/ota` (updates), and publishes to `esp32/output` (status/temperature).

| Topic | Payload | Action |
|-------|---------|--------|
| `esp32/input` | `auto` / `manual` | Lighting: automatic (photoresistor) or manual mode |
| `esp32/input` | `pali` / `gasi` | Lighting: turn on / off (manual mode) |
| `esp32/input` | `autoG` / `manualG` | Heating: automatic (temperature) or manual mode |
| `esp32/input` | `paliG` / `gasiG` | Heating: turn on / off (manual mode) |
| `esp32/ota` | firmware URL | Download and install new firmware over the air |
| `esp32/output` | temperature / status | Published by the device to the app |

---

## Documentation

The full project report — working principle, application screenshots, KiCad schematic, and photos of the assembled circuit — is available in [`SmartHome.pdf`](SmartHome.pdf).

---

## Mobile app

The control app was built with **MIT App Inventor** and communicates with the ESP32 over MQTT. Both files are in the `Mobile App/` folder:

- **`.aia`** — the editable project source. Open it in App Inventor via **Projects → Import project (.aia)** to view or modify the blocks and interface.
- **`.apk`** — the installable Android build, for running the app directly on a phone.

---

## Author

**Ognjen Piskulić** — Faculty of Electrical Engineering, University of Montenegro.

## Acknowledgements

The RFID access-control logic is adapted from an example by RandomNerdTutorials / FILIPEFLOP. Built with [MIT App Inventor](https://ai2.appinventor.mit.edu/) and [KiCad](https://www.kicad.org/).
