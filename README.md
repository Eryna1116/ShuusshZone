# ShuusshZone — Noise Level Monitor

Arduino Uno → USB → Raspberry Pi (bridge.py) → MariaDB → Grafana.

The MAX4466 mic measures loudness swing (never records audio), maps it to a
colour on an RGB LED, and sends one dB reading per second over **USB serial**
to the Pi. The Pi files each reading in MariaDB; Grafana draws the graph.

## Architecture

Arduino Uno ──USB serial──► bridge.py (Pi) ──► MariaDB ──► Grafana


| Part | Job | Rule |
|---|---|---|
| Arduino Uno | Sends a dB reading every second | `Serial.println("... DB:xx.x ...")` at 9600 |
| `bridge.py` | Reads the serial line, inserts into DB | Must stay running |
| MariaDB | Stores time (UTC) + dB | User `qz` / `qz12345` |
| Grafana | Draws the graph | Reads DB, not serial |

**No WiFi shield.** The Uno has no network interface; USB serial to the Pi is
the data path. An ESP8266 shield was attempted earlier but abandoned.

## Hardware pin map

| Component | Uno pin |
|---|---|
| MAX4466 mic OUT | A0 |
| MAX4466 VCC | 3.3V |
| MAX4466 GND | GND |
| RGB LED R | D9 |
| RGB LED G | D10 |
| RGB LED B | D11 |
| RGB LED GND | GND |

No shield, so D8/D9 are free — RGB **R is back on D9**.

## Thresholds

| dB reading | LED |
|---|---|
| ≥ 45 | Red |
| 35 – 44.9 | Amber |
| < 35 | Green |

`OFFSET = 20.0` is uncalibrated. Calibrate against a sound meter:
`new OFFSET = old OFFSET + (meter reading − Arduino reading)`.

## Pi / VM setup

```bash
# 1. Install tools + start MariaDB
bash pi/setup.sh

# 2. Create DB (once)
sudo mariadb < pi/schema.sql

# 3. Plug the Uno in, find its port, run the bridge (keep open)
python3 pi/bridge.py /dev/ttyACM0

# 4. (Optional) fake sensor to test without the Arduino
bash pi/fake_sensor.sh

# 5. Install Grafana
bash pi/grafana_setup.sh

## How to Run (on Raspberry Pi)

Open **3 terminal windows** on the Pi and run them in order:

### Terminal 1 — Database, MQTT Broker & Serial Publisher
```bash
# Start MariaDB (database) and Mosquitto (MQTT broker) in the background
sudo systemctl start mariadb mosquitto

# Start the serial-to-MQTT publisher (reads Arduino USB, sends over TLS 8883)
# Keep this terminal open while the project is running
python3 ~/serial_pub.py

# Start the MQTT subscriber that writes readings into MariaDB and checks alerts
# Keep this terminal open while the project is running
python3 ~/bridge.py

# Verify Grafana dashboard service is running
sudo systemctl status grafana-server
