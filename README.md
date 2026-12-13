<div align="center">

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:0f172a,50:1e3a8a,100:0284c7&height=210&section=header&text=IoT%20Drone%20Telemetry%20%26%20Tilt-Alert&fontSize=36&fontColor=ffffff&fontAlignY=38&desc=ESP8266%20%7C%20MPU-6050%20%7C%20BMP280%20%7C%20NEO-6M%20GPS%20%7C%20SIM800L%20GSM&descAlignY=60&descSize=16" width="100%" alt="IoT Drone Telemetry & Tilt-Alert Banner"/>

<p>
  <img src="https://img.shields.io/badge/MCU-NodeMCU_ESP8266-00979D?style=for-the-badge&logo=espressif&logoColor=white" alt="NodeMCU ESP8266"/>
  <img src="https://img.shields.io/badge/IMU-MPU--6050_6--Axis-1E293B?style=for-the-badge" alt="MPU-6050"/>
  <img src="https://img.shields.io/badge/Barometer-BMP280-0369A1?style=for-the-badge" alt="BMP280"/>
  <img src="https://img.shields.io/badge/GPS-u--blox_NEO--6M-047857?style=for-the-badge" alt="NEO-6M GPS"/>
  <img src="https://img.shields.io/badge/GSM-SIM800L_SMS-B91C1C?style=for-the-badge" alt="SIM800L GSM"/>
</p>

<p>
  <a href="#-overview">Overview</a> •
  <a href="#-safety-state-machine">State Machine</a> •
  <a href="#-system-architecture">Architecture</a> •
  <a href="#-hardware-bill-of-materials">Hardware BOM</a> •
  <a href="#-wiring--pinout">Pinout</a> •
  <a href="#-live-telemetry--sms-logs">Demo Logs</a> •
  <a href="#-getting-started">Setup</a>
</p>

</div>

---

## 🚁 Overview

**`esp8266-drone-telemetry-alert`** is an embedded UAV flight telemetry and crash-recovery module prototyped on a single-sided zero PCB. Powered by a **NodeMCU ESP8266**, the unit fuses 6-axis inertial attitude (**MPU-6050**), barometric altitude (**BMP280**), and satellite coordinates (**u-blox NEO-6M**) in real time.

Telemetry streams continuously at **`115200` baud**, while an onboard three-tier roll-angle state machine monitors flight stability—logging a serial warning past **`45°`** and automatically dispatching an **emergency GSM SMS with a clickable Google Maps link** via **SIM800L** if drone tilt crosses **`50°`**.

---

## 🚦 Safety State Machine

<table>
  <tr>
    <td width="33%" align="center">
      <h3>🟢 SAFE</h3>
      <code>|Roll| ≤ 45°</code>
      <p>Normal flight attitude. Streams continuous single-line Roll, Pitch, Pressure, Altitude, and GPS fix telemetry over Serial.</p>
    </td>
    <td width="33%" align="center">
      <h3>🟡 WARNING</h3>
      <code>45° &lt; |Roll| ≤ 50°</code>
      <p>High-bank instability detected. Flags <code>WARNING: Drone tilted beyond 45 degrees</code> on the Serial console.</p>
    </td>
    <td width="33%" align="center">
      <h3>🔴 DANGER</h3>
      <code>|Roll| &gt; 50°</code>
      <p>Critical tilt / crash condition. Triggers <code>Status: DANGER</code> and dispatches an automated <b>SIM800L SMS</b> with live GPS coordinates.</p>
    </td>
  </tr>
</table>

---

## 🧠 System Architecture

```mermaid
flowchart LR
    subgraph PWR["⚡ Power Regulation Stage"]
        LIPO["🔋 12V (3S) LiPo<br/>XT60 Input"] --> BUCK["LM2596S Buck Converter<br/>Stepped Down to 4.0V"]
    end

    subgraph SENS["📡 Onboard Sensor Suite"]
        IMU["🧭 MPU-6050 IMU<br/>Roll & Pitch (I2C 0x68)"]
        BARO["🌡️ BMP280 (HW-611)<br/>Pressure & Alt (I2C)"]
        GPS["🛰️ u-blox NEO-6M<br/>Lat / Lon NMEA (UART)"]
    end

    MCU["🧠 NodeMCU ESP8266<br/>Sensor Fusion & Tilt FSM"]

    subgraph OUT["📲 Telemetry & Alert Outputs"]
        SER["💻 Serial Monitor<br/>115200 Baud Live Logs"]
        GSM["📶 SIM800L GSM Module<br/>Helical Antenna"]
        SMS["🚨 Emergency SMS Alert<br/>Google Maps Pin Link"]
    end

    BUCK -- "4.0V High-Current Rail" --> GSM
    LIPO -- "Regulated Logic Supply" --> MCU
    IMU <-- "I2C (D1/D2)" --> MCU
    BARO <-- "I2C (D1/D2)" --> MCU
    GPS -- "SoftwareSerial RX" --> MCU
    MCU -- "USB UART" --> SER
    MCU -- "AT Commands (UART)" --> GSM
    GSM -. "Roll > 50°" .-> SMS
```

---

## 🛠️ Hardware Bill of Materials

| Component | Module / Part | Interface | Function |
| :--- | :--- | :--- | :--- |
| **Microcontroller** | NodeMCU ESP8266 (`ESP-12E`) | `I2C` / `UART` | Core sensor fusion, threshold evaluation, and AT command control |
| **IMU Sensor** | `MPU-6050` 6-Axis Accel/Gyro | `I2C` (`0x68`) | Real-time **Roll** and **Pitch** angle computation |
| **Barometer** | `BMP280` (`HW-611` Breakout) | `I2C` (`0x76`) | Atmospheric pressure (`hPa`), absolute altitude, and relative drift (`Diff`) |
| **GPS Receiver** | `u-blox NEO-6M` + Ceramic Patch Antenna | `UART` (`9600` bps) | Satellite fix status (`GPS: FIX OK`) and WGS84 coordinates |
| **GSM Transceiver** | `SIM800L` Mini + Helical Spring Antenna | `UART` (`9600` bps) | Cellular SMS alert dispatch when `|Roll| > 50°` |
| **Buck Converter** | `LM2596S` DC-DC + 7-Segment Voltmeter | Power Rail | Steps `12V` LiPo input down to a calibrated **`4.0V`** (`04.0`) rail for `SIM800L` |
| **Battery & PCB** | `12V` (`3S`) LiPo (`XT60`) + Zero PCB | Hardware | Main power source and compact point-to-point perfboard assembly |

### 📸 Hardware Prototype Gallery

<table>
  <tr>
    <td align="center" width="33%">
      <img src="images/pcb_overview.jpg" alt="Zero PCB Full Layout" width="100%"/><br/>
      <sub><b>Full Zero-PCB Assembly</b><br/>ESP8266, Sensors, GPS & GSM</sub>
    </td>
    <td align="center" width="33%">
      <img src="images/sensors_imu_baro.jpg" alt="MPU-6050 and BMP280" width="100%"/><br/>
      <sub><b>Attitude & Altitude Stage</b><br/>MPU-6050 IMU + BMP280 (HW-611)</sub>
    </td>
    <td align="center" width="33%">
      <img src="images/power_gsm_stage.jpg" alt="LM2596S 4.0V and SIM800L" width="100%"/><br/>
      <sub><b>Power & Cellular Stage</b><br/>LM2596S (4.0V) + SIM800L GSM</sub>
    </td>
  </tr>
</table>

---

## 🔌 Wiring & Pinout

| NodeMCU Pin | GPIO | Connected Module | Pin / Signal | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **`D1`** | `GPIO5` | `MPU-6050` & `BMP280` | `SCL` | Shared I2C clock line (`4.7kΩ` pull-ups on breakout) |
| **`D2`** | `GPIO4` | `MPU-6050` & `BMP280` | `SDA` | Shared I2C data line |
| **`D5`** | `GPIO14` | `NEO-6M GPS` | `TX` → ESP `RX` | `SoftwareSerial` NMEA stream at `9600` baud |
| **`D6`** | `GPIO12` | `NEO-6M GPS` | `RX` ← ESP `TX` | Optional GPS configuration line |
| **`D7`** | `GPIO13` | `SIM800L GSM` | `TX` → ESP `RX` | `SoftwareSerial` AT response line (`9600` baud) |
| **`D8`** | `GPIO15` | `SIM800L GSM` | `RX` ← ESP `TX` | `SoftwareSerial` AT command line (use voltage divider if `5V` tolerant check needed) |
| **`3V3` / `GND`** | — | `MPU-6050`, `BMP280`, `NEO-6M` | `VCC` / `GND` | Common ground shared across battery, buck converter, and NodeMCU |

---

## 📊 Live Telemetry & SMS Logs

<details open>
<summary><b>🖥️ Click to view Serial Monitor Telemetry (<code>115200</code> Baud)</b></summary>

```text
Roll: 0.25 | Pitch: 3.16 | Pressure: 945.76 hPa | Alt: 577.59 m | Ref Alt: 577.99 m | Diff: -0.40 m | GPS: FIX OK | Status: SAFE
⚠️ WARNING: Drone tilted beyond 45 degrees
Roll: 46.82 | Pitch: 1.44 | Pressure: 945.76 hPa | Alt: 577.61 m | Ref Alt: 577.99 m | Diff: -0.38 m | GPS: FIX OK | Status: WARNING
🚨 CRITICAL ALERT: Drone crossed 50 degrees
Roll: 51.23 | Pitch: 1.57 | Pressure: 945.78 hPa | Alt: 578.05 m | Ref Alt: 577.99 m | Diff: +0.06 m | GPS: FIX OK | Status: DANGER
```

</details>

<details open>
<summary><b>📱 Click to view Automated SIM800L Emergency SMS Payload</b></summary>

```text
DRONE TILT DANGER ALERT!
Tilt crossed 50 degrees.

Roll: 51.23
Pitch: 1.57
Altitude: 578.05 m

Location:
[https://maps.google.com/?q=18.526089,73.856911](https://maps.google.com/?q=18.526089,73.856911)
```

</details>

---

## 🚀 Getting Started

### 1. Clone the Repository

```bash
git clone [https://github.com/YOUR_USERNAME/esp8266-drone-telemetry-alert.git](https://github.com/YOUR_USERNAME/esp8266-drone-telemetry-alert.git)
cd esp8266-drone-telemetry-alert
```

### 2. Install Required Arduino Libraries

Install the following via **Arduino IDE → Sketch → Include Library → Manage Libraries**:
- **`Adafruit BMP280 Library`** (along with **`Adafruit Unified Sensor`**)
- **`TinyGPSPlus`** by Mikal Hart
- **`ESP8266WiFi`** & **`SoftwareSerial`** *(bundled with the ESP8266 Boards Manager package)*

### 3. Configure Credentials (`secrets.h`)

Create a `secrets.h` file in the sketch folder (excluded via `.gitignore`) so sensitive numbers are never pushed to GitHub:

```cpp
#pragma once

const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* ALERT_PHONE   = "+91XXXXXXXXXX"; // Destination number for SMS alerts
```

### 4. Pre-Flight Power & Calibration Checklist

> **⚠️ Hardware Safety Note:** Before connecting the `SIM800L` `VCC` pin, adjust the `LM2596S` trim potentiometer until the onboard display reads **`04.0` (`4.0V`)**. Supplying `> 4.2V` will damage the GSM module, while powering it from the NodeMCU `3.3V` pin will cause brownout resets during `2A` cellular transmit bursts.

- Keep the board flat and stationary during boot so `Ref Alt` calibrates cleanly to ground level (`Diff ≈ 0.00 m`).
- Wait for the `NEO-6M` status LED to blink (`1 Hz`) indicating `GPS: FIX OK` before running tilt tests.

---

## 📂 Repository Structure

```text
esp8266-drone-telemetry-alert/
├── firmware/
│   ├── drone_monitoring_system.ino   # Main ESP8266 telemetry & SMS alert firmware
│   └── secrets.example.h             # Template for Wi-Fi & emergency phone number
├── docs/
│   └── hardware_components.md        # Detailed pinout & circuit notes
├── images/
│   ├── pcb_overview.jpg              # Full prototype top-down view
│   ├── sensors_imu_baro.jpg          # MPU-6050 & BMP280 close-up
│   └── power_gsm_stage.jpg           # LM2596S 4.0V rail & SIM800L wiring
├── .gitignore
└── README.md
```
