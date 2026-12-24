# Sentinel32

Sentinel32 is an ESP32-based wireless monitor built with PlatformIO and the Arduino framework. The device creates its own Wi-Fi access point and provides a local web dashboard for observing nearby Wi-Fi networks, comparing a network against a trusted configuration, and scanning for Bluetooth Low Energy (BLE) devices.

This is a learning project focused on defensive cybersecurity, networking, IoT, and embedded development. It runs locally and does not require an Internet connection.

> An alert means an observation differs from the configured baseline. It does not, by itself, confirm that an attack is taking place.

## Features

- Wi-Fi access point named `ESP32-Lab`.
- Web dashboard at `http://192.168.4.1`, served on port 80.
- User-triggered Wi-Fi scans showing SSID, BSSID, RSSI, channel, and trusted/unknown status.
- Mobile-friendly Wi-Fi and BLE pages with touch-sized scan buttons, signal bars, and stacked result cards.
- Trusted network configuration through the dashboard.
- Trusted SSID and BSSID persisted in the ESP32's NVS storage.
- Detection when a trusted SSID is advertised by a different BSSID.
- Risk score from 0 to 100.
- User-triggered BLE scans showing address, RSSI, and ESP32 uptime when the device was observed.
- A local Mini SIEM dashboard with connected-device count, security status, alert count, and uptime.
- Security event logs stored in RAM and LittleFS, with JSON and CSV export.
- No separate web login; access is controlled by the ESP32 access point password.

## Architecture

```mermaid
flowchart TD
    USER["Phone / computer"] -->|"Wi-Fi"| AP["ESP32-Lab access point"]
    AP --> WEB["Local web server :80"]
    WEB --> DASH["Sentinel32 dashboard"]
    DASH --> WIFI["Wi-Fi manager and scanner"]
    DASH --> BLE["BLE scanner"]
    DASH --> CONFIG["Trusted network configuration"]
    WIFI --> ENGINE["Security engine"]
    CONFIG --> STORAGE["Preferences / NVS"]
    STORAGE --> ENGINE
    ENGINE --> SCORE["Risk and security status"]
    SCORE --> DASH
    BLE --> DASH
```

## Project Structure

```text
Sentinel32/
├── include/
│   ├── ble_scanner.h
│   ├── config.h
│   ├── device_manager.h
│   ├── log_manager.h
│   ├── security_engine.h
│   ├── secrets.example.h
│   ├── secrets.h              # local and ignored by Git
│   ├── storage.h
│   ├── web_server.h
│   └── wifi_manager.h
├── src/
│   ├── ble_scanner.cpp
│   ├── device_manager.cpp
│   ├── log_manager.cpp
│   ├── main.cpp
│   ├── security_engine.cpp
│   ├── storage.cpp
│   ├── web_server.cpp
│   └── wifi_manager.cpp
├── platformio.ini
└── README.md
```

| File | Responsibility |
|---|---|
| `src/main.cpp` | Initializes Serial and the modules, then handles HTTP clients in the main loop. |
| `src/wifi_manager.cpp` | Configures the access point and collects Wi-Fi scan results. |
| `src/ble_scanner.cpp` | Initializes NimBLE and collects BLE scan results. |
| `src/device_manager.cpp` | Counts stations connected to the ESP32 access point. |
| `src/log_manager.cpp` | Maintains a circular event buffer and persists events to LittleFS. |
| `src/security_engine.cpp` | Compares trusted SSID/BSSID values, determines status, and calculates risk. |
| `src/storage.cpp` | Loads, saves, and clears the trusted configuration in NVS. |
| `src/web_server.cpp` | Registers scanner and Mini SIEM routes, handles requests, and renders the responsive HTML interface. |
| `include/config.h` | Defines non-sensitive constants such as the access point SSID, port, and thresholds. |
| `include/secrets.h` | Contains the local access point password. Do not commit this file. |

## How It Works

### Access Point and Dashboard

At startup, the ESP32 creates the `ESP32-Lab` Wi-Fi network and starts an HTTP server on port 80. Connect a phone or computer to that network, then open:

```text
http://192.168.4.1
```

The access point is local and does not provide Internet access. Its password is read from `include/secrets.h`.

The scanner pages are designed for phone screens. They use large scan buttons, a single-column card layout, signal-strength bars, and clear empty states. On wider screens, the result cards use two columns.

### Mini SIEM

Open the SIEM at `http://192.168.4.1/siem`. It does not have a separate web login. The access point password is the only access gate, so anyone connected to `ESP32-Lab` can use the dashboard, inspect logs, start scans, and change the trusted Wi-Fi baseline.

The dashboard reports the number of devices connected to the access point, Wi-Fi security status, risk score, alert count, and ESP32 uptime. The **Devices** page shows a count only; it does not identify individual stations. The **Sessions** page explains that web sessions are disabled along with web authentication.

The **Settings** page stores the trusted SSID and BSSID in NVS. A mismatch between the trusted SSID and an observed BSSID creates a `WIFI_BSSID_MISMATCH` event. System startup, scans, configuration changes, and security findings are also logged with uptime, event, username/source, and severity. Logs are held in a 48-entry RAM buffer and appended to `/security.csv` in LittleFS. The file is capped at about 16 KB; when it grows past the limit, the persisted history is restarted. Export logs from the SIEM **Logs** page or use `/siem/logs?format=json` and `/siem/logs?format=csv`.

### Wi-Fi Scanning and Trusted Network

Wi-Fi scans are started manually from the `/wifi` page. To configure the baseline, open `/siem/settings`, enter an SSID and BSSID, then select **Save Network**. The values are saved to NVS and persist across ESP32 restarts.

The engine compares each observed SSID with the configured SSID. If they match, it compares BSSIDs without regard to letter case:

- Matching SSID and BSSID: `TRUSTED`.
- Matching SSID with a different BSSID: `UNKNOWN BSSID` and the overall status becomes `SUSPICIOUS`.
- Trusted network not found: status is `TRUSTED NETWORK NOT FOUND`.
- A network with a different SSID is counted as unknown.

A different BSSID can have legitimate explanations, including additional access points, mesh networks, extenders, separate radio bands, or a replaced router. Investigate the context before concluding that a threat exists.

### Risk Score

The current scoring rules are intentionally simple:

| Observation | Points |
|---|---:|
| Trusted SSID found with a different BSSID | +50 per observation |
| Trusted SSID not found | +10 |
| Maximum score | 100 |

If at least one different BSSID is found for the trusted SSID, the status is `SUSPICIOUS`, even if a matching trusted BSSID was also observed. The score is capped at 100. The number of unknown networks is displayed separately and does not currently affect the score.

### BLE Scanning

The **Scan BLE** action performs an active five-second scan. The dashboard shows the BLE address, RSSI, and ESP32 uptime in seconds at the time the device was observed. A BLE address should not be treated as a permanent identifier for a person or device; some devices use randomized addresses.

## HTTP Routes

| Route | Method | Action |
|---|---|---|
| `/` | GET | Mobile-friendly home page with links to scanners and SIEM. |
| `/wifi` | GET | Public Wi-Fi scanner and results. |
| `/ble` | GET | Public BLE scanner and results. |
| `/scanwifi` | POST | Runs a Wi-Fi scan and redirects to `/wifi`. |
| `/scanble` | POST | Runs a BLE scan and redirects to `/ble`. |
| `/siem` | GET | Mini SIEM dashboard. |
| `/siem/logs` | GET | Displays logs; accepts `format=json` or `format=csv` for export. |
| `/siem/devices` | GET | Shows the connected station count. |
| `/siem/sessions` | GET | Explains that web sessions are disabled. |
| `/siem/settings` | GET, POST | Displays and saves trusted SSID/BSSID settings. |

Scans do not run periodically; they only run when a scanner page's button is pressed. Scanner and SIEM routes do not require a separate web password, so keep the access point password private and do not expose the device to an untrusted network.

## Setup and Usage

### Requirements

- ESP32 board compatible with the `esp32dev` environment.
- VS Code with the PlatformIO extension, or PlatformIO Core installed.
- USB cable to flash the board.
- Wi-Fi-enabled phone or computer to open the dashboard.

### Access Point Password

The `include/secrets.h` file is ignored by Git. If it does not exist yet, create it from the example:

```bash
cp include/secrets.example.h include/secrets.h
```

Edit `include/secrets.h` locally and set an appropriate password of at least eight characters for the WPA access point. Do not put the password in `src/`, `config.h`, or a Git commit.

The example contains only a placeholder. Before flashing the firmware, make sure `include/secrets.h` contains your local configuration.

### Build and Upload

From the project directory:

```bash
pio run
pio run --target upload
pio device monitor
```

The serial monitor is configured for 115200 baud. At startup, expect messages showing the access point IP address and confirming that the web server has started.

After uploading the firmware:

1. Connect your phone or computer to `ESP32-Lab`.
2. Open `http://192.168.4.1` in a browser.
3. Open `/wifi` or `/ble` and use the scan buttons to collect results.
4. Open `/siem/settings` to configure the trusted SSID and BSSID.

After flashing, the ESP32 can run from a USB power supply or a compatible power source without being connected to the development computer.

## Security and Privacy

- Do not store passwords or private SSIDs/BSSIDs directly in source code.
- Keep `include/secrets.h` out of Git; `include/secrets.example.h` is a template without real credentials.
- SSIDs and BSSIDs can be observed by nearby devices. Avoid publishing them if they identify personal networks.
- The dashboard uses HTTP on a local network and is not designed to be exposed to the Internet.
- The score is an indicator for investigation, not proof of malicious activity or a replacement for a professional wireless intrusion detection system.

## Troubleshooting

### The `ESP32-Lab` Network Does Not Appear

Check the serial monitor to confirm that the access point started and that the password in `include/secrets.h` has at least eight characters. Also check the power supply and selected board.

### The Dashboard Will Not Open

Confirm that the device is connected to `ESP32-Lab` and use `http://192.168.4.1` (not HTTPS). The network does not need Internet access; the operating system may show a no-Internet warning.

### NimBLE Is Missing During the Build

Confirm that `platformio.ini` contains:

```ini
lib_deps =
    h2zero/NimBLE-Arduino
```

Then run `pio run` again.

### The Board Does Not Appear During Upload

List detected serial ports:

```bash
pio device list
```

If necessary, specify the port explicitly:

```bash
pio run --target upload --upload-port /dev/ttyUSB0
```

The port name varies by board and operating system.

## Possible Improvements

- Configurable periodic scans.
- Longer-term log retention and configurable log rotation.
- Additional risk rules and per-event explanations.
- Support for multiple BSSIDs for mesh networks and multiple access points.
- Display Wi-Fi security/encryption information in the dashboard.
- LED status indicator.
- Optional MQTT or monitoring-system integrations.

## Disclaimer

Use Sentinel32 only for learning, defensive monitoring, and testing in environments where you are authorized to operate. The current detection logic is basic and should be interpreted with caution.
