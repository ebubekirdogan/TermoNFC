**🇬🇧 English** | [🇹🇷 Türkçe](README.tr.md)

# ❄️ TermoNFC

### IoT-Based Multi-Point Cold Chain Monitoring and Alert System

A low-cost temperature monitoring system for pharmacy medicine fridges, vaccine cabinets and restaurant cold storage that can be **monitored and controlled over the internet**.

> Sakarya University · BSM 313 Internet of Things semester project · December 2026

![Node-RED dashboard](docs/gorseller/dashboard-normal.png)

## Key features

- 🌡️ **Continuous measurement at 3 points:** ESP32 boards for the cooling cabinet and the storage/shelf, a NodeMCU for the ambient reading and the alert panel
- ☁️ **Secure cloud communication:** MQTT on EMQX Cloud with TLS (8883) and username/password authentication
- 📊 **Live web dashboard:** Node-RED Dashboard with gauges, a 1-hour history chart and status information
- 🎛️ **Remote control:** Thresholds are changed from the dashboard, and the boards apply the new threshold instantly without reflashing
- 🚨 **Instant notifications:** A message is sent to a Telegram group on transition to ALARM, and the alarm can be muted remotely
- 📱 **NFC field checks:** Tapping a phone on a tag opens the live and historical data of that section, and the check is logged to Telegram
- 💡 **Local LED alerts:** Each node shows its status on LEDs even if the internet connection is lost

## System architecture

![Component diagram](docs/uml/component.png)

| Layer | Components |
|---|---|
| Sensing | 2 × ESP32 (cabinet, storage) + 1 × NodeMCU (panel), LM35 sensors, LEDs |
| Network & cloud | EMQX Cloud Serverless (MQTT broker, TLS) |
| Application | Node-RED: dashboard, rule engine, `/kontrol` HTTP endpoint |
| User | Web dashboard, Telegram Bot API, NFC tags |

### MQTT topics

| Topic | Direction | Payload |
|---|---|---|
| `sau-sz-ekip7/soguk/<node>/sicaklik` | Board → Cloud | Temperature (°C) every 5 seconds |
| `sau-sz-ekip7/soguk/<node>/durum` | Board → Cloud | `NORMAL` / `UYARI` (warning) / `ALARM`, only on change, retained |
| `sau-sz-ekip7/soguk/<node>/esik` | Cloud → Board | `"min,max"`, retained |

`<node>` values: `dolap` (cabinet), `depo` (storage), `panel`

### Status logic

- Temperature outside the threshold range → **ALARM**
- Within 1 °C of either limit → **UYARI** (warning)
- Otherwise → **NORMAL**

Status is published only when it changes. A Telegram message is sent only at the moment of transition to ALARM, which avoids unnecessary notifications.

## Hardware

| Node | Board | LM35 | LEDs (220 Ω) |
|---|---|---|---|
| Cooling cabinet | ESP32 | 5V, GPIO34, GND | GPIO25, GPIO26, GPIO27 |
| Storage / shelf | ESP32 | 5V, GPIO34, GND | GPIO25, GPIO26, GPIO27 |
| Alert panel | NodeMCU v3 | VIN, A0, GND | D1/D2 cabinet, D5/D6 storage, D7 ambient |

| ESP32 node | NodeMCU alert panel |
|---|---|
| ![ESP32 circuit](docs/gorseller/devre-esp32-dolap-depo.jpg) | ![NodeMCU circuit](docs/gorseller/devre-nodemcu-panel.jpg) |

### Physical model

![Physical model](docs/gorseller/maket.jpg)

## Screenshots

**Alarm state:** when the storage temperature drops below the threshold

![Alarm](docs/gorseller/dashboard-alarm.png)

**Telegram notifications and NFC check logs**

![Telegram](docs/gorseller/telegram-mesajlar.png)

**Pages opened on the phone after scanning the NFC tags**

![NFC](docs/gorseller/nfc-sayfalar.jpg)

**Node-RED flow**

![Node-RED flow](docs/gorseller/nodered-akis.png)

## UML diagrams

| Use case | Activity |
|---|---|
| ![Use case](docs/uml/usecase.png) | ![Activity](docs/uml/activity.png) |

**Sequence diagram:** measurement, alarm and remote control

![Sequence](docs/uml/sequence.png)

## Setup

1. Install the board packages in the **Arduino IDE**: `esp32` (Espressif) and `esp8266` (ESP8266 Community).
2. Install **PubSubClient** from the Library Manager.
3. Fill in your WiFi and MQTT credentials in `kod/esp32_dolap_depo/esp32_dolap_depo.ino`.
   - Set `#define DUGUM "dolap"` for the cabinet board and `#define DUGUM "depo"` for the storage board, then upload.
4. Upload `kod/nodemcu_panel/nodemcu_panel.ino` to the NodeMCU.
5. Install the `node-red-dashboard` add-on in Node-RED and configure the flow: MQTT inputs, dashboard, threshold publishing, Telegram and the `/kontrol` endpoint.
6. Write the addresses `http://<server-ip>:1880/kontrol?nokta=dolap|depo|panel` to the NFC tags.

> 🔒 WiFi credentials, MQTT username/password and the broker address have been removed from the code for security reasons.

## Business model and big data

- Business Model Canvas: target customers are pharmacies, family health centers, restaurants and hotels (details in the report)
- Proposed big data infrastructure: EMQX cluster → Apache Kafka → Spark Streaming / InfluxDB → data lake (S3 + Parquet) → Spark MLlib → Grafana. Details in Section 9 of the report.

![BMC](docs/gorseller/bmc.png)

## Cost

| Item | Qty | Total (TRY) |
|---|---|---|
| ESP32 node kit (board, LM35, LEDs, resistors, breadboard, jumpers, NFC) | 2 | 1,000 |
| NodeMCU node kit | 1 | 300 |
| Model materials (foam box, ice pack) | 1 | 350 |
| EMQX Cloud, Node-RED, Telegram Bot API | – | 0 |
| **Total** | | **1,650** |

## Documents

- 📄 [Project report (PDF, in Turkish)](docs/soguk-zincir-proje-raporu.pdf)
