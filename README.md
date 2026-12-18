# Multi-Node XIAO ESP32-S3 IoT Platform Client & HTTPS OTA

![MCU](https://img.shields.io/badge/MCU-Seeed%20XIAO%20ESP32--S3-blue)
![Protocol](https://img.shields.io/badge/Protocol-TLS%20MQTT%20(8883)-brightgreen)
![OTA](https://img.shields.io/badge/OTA-HTTPS%20Firmware%20Update-orange)
![Sensors](https://img.shields.io/badge/Sensor-BMP280%20I2C-informational)
![License](https://img.shields.io/badge/License-MIT-green)

Production-style multi-node **IoT device firmware** for **Seeed Studio XIAO ESP32-S3**, demonstrating **TLS-encrypted MQTT telemetry**, **desired-state actuator synchronization**, **RPC command handling with NTP expiry checks**, **Event-Condition-Action (ECA) cross-device rule validation**, and **HTTPS Over-The-Air (OTA) firmware updates** (`v1.0.0` → `v1.1.0`).

---

## Multi-Node Architecture

```mermaid
flowchart TB
    subgraph N1["Node 1: Sensor & Local Actuators (USB Powered)"]
        BMP["BMP280 (I2C 0x76/0x77)<br/>Temp, Pressure, Altitude"] --> ESP1["XIAO ESP32-S3<br/>v1.0.0 -> OTA v1.1.0"]
        ESP1 --> LEDS["Red LED (D0) & Green LED (D1)"]
    end

    subgraph N2["Node 2: Remote Alert Unit (1S LiPo Battery)"]
        ESP2["XIAO ESP32-S3<br/>v1.0.0"] --> BUZ["Active Buzzer (D0)"]
        ESP2 --> LAMP["Onboard LED (GPIO 21)"]
    end

    ESP1 <-->|"MQTT TLS :8883<br/>ISRG Root X1 CA"| BROKER["IoT Platform<br/>Telemetry, Desired, RPC, OTA, ECA Rules"]
    ESP2 <-->|"MQTT TLS :8883<br/>ISRG Root X1 CA"| BROKER
    BROKER -->|"HTTPS Binary Download"| ESP1
```

---

## Key Capabilities

- **TLS-Secured MQTT (`8883`) + LWT**: Uses `WiFiClientSecure` pinned with Let's Encrypt **ISRG Root X1 CA** and Last Will & Testament (`online` / `offline` status heartbeat).
- **HTTPS Over-The-Air (OTA) Updates**:
  - Refuses insecure `http://` binaries when `USE_TLS` is enabled.
  - Reports granular lifecycle states (`DOWNLOADING` percentage every 10%, `DOWNLOADED`, `VERIFIED`, `UPDATING`, `FAILED`) back to the platform before restarting into the new partition.
  - Upgrade delta (`v1.0.0` → `v1.1.0`): adds barometric `altitude` telemetry, increases sampling cadence (`3s` → `2s`), and displays a 3x alternating LED boot sequence.
- **Desired-State Synchronization**: Reconciles retained `desired` topics (`led_red`, `led_green`, `buzzer`, `lamp`) and echoes telemetry back so platform shadow state stays `In sync`.
- **NTP-Protected RPC Commands**: Synchronizes time via NTP (`pool.ntp.org`) to reject stale/expired `ota`, `blink`, `beep`, and `ping` commands.
- **ECA Rule Acknowledgement**: Validates incoming rule JSON payloads against the node's own Wi-Fi MAC address and publishes `/rules/<id>/ack`.

---

## Hardware Wiring

### Node 1 (`firmware/node1_v1_0_0/` & `firmware/node1_v1_1_0_ota/`)

| Module | Signal | XIAO ESP32-S3 Pin |
| :--- | :--- | :--- |
| **BMP280** | `VCC` / `GND` | `3V3` / `GND` |
| **BMP280** | `SDA` / `SCL` | `D4` (`GPIO 5`) / `D5` (`GPIO 6`) |
| **Red LED (`led_red`)** | Anode via `220–330Ω` resistor | `D0` (`GPIO 1`, Active HIGH) |
| **Green LED (`led_green`)** | Anode via `220–330Ω` resistor | `D1` (`GPIO 2`, Active HIGH) |

### Node 2 (`firmware/node2_battery/`, 1S LiPo via `BAT+`/`BAT-`)

| Module | Signal | XIAO ESP32-S3 Pin |
| :--- | :--- | :--- |
| **Active Buzzer (`buzzer`)** | `S` / `-` | `D0` (`GPIO 1`, Active HIGH) / `GND` |
| **Onboard LED (`lamp`)** | `LED_BUILTIN` | `GPIO 21` (Active LOW) |

---

## Repository Structure

```text
xiao-esp32s3-iot-platform-ota/
├── firmware/
│   ├── node1_v1_0_0/          # Initial Node 1 firmware (Temp + Pressure)
│   ├── node1_v1_1_0_ota/      # Upgraded Node 1 firmware for OTA (.bin export)
│   └── node2_battery/         # Battery-powered Node 2 actuator firmware
├── examples/
│   └── mqtt_pubsub_basic/     # Minimal ESP32 JSON MQTT pub/sub starter sketch
├── LICENSE
└── README.md
```

---

## Build & OTA Workflow (Arduino IDE 2.x)

1. Copy `secrets.h.example` to `secrets.h` inside each sketch folder and enter your Wi-Fi credentials, MQTT host, and device `ACCESS_TOKEN`.
2. Install required libraries: `PubSubClient`, `ArduinoJson` (v7), and `Adafruit BMP280 Library`.
3. Configure Arduino IDE **Tools** for **Seeed Studio XIAO ESP32S3**:
   - **Board**: `XIAO_ESP32S3` (`esp32` by Espressif Systems)
   - **USB CDC On Boot**: `Enabled`
   - **Partition Scheme**: `Default with spiffs (3MB APP/1.5MB SPIFFS)` *(OTA partition required; do not select `No OTA`)*
4. Flash `node1_v1_0_0.ino` and `node2_battery.ino` over USB.
5. In `node1_v1_1_0_ota.ino` (keeping the exact same Wi-Fi credentials), run **Sketch → Export Compiled Binary** and upload the resulting `*.ino.bin` (not `merged.bin`) to your IoT platform OTA endpoint.

---

## License

Licensed under the [MIT License](LICENSE).
