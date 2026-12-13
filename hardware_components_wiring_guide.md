# 🧩 Hardware Components, Visual Guide & Pinout Mapping

This document provides a visual reference, electrical specifications, and the complete zero-PCB wiring pinout for the **ESP8266 Drone Monitoring System**.

---

## 🖼️ Component Reference & Image Checklist

Because Markdown files reference external image files rather than embedding binary images directly, create an `images/` directory in your GitHub repository and add clear top-down photos of your board and individual modules using the filenames below:

### 1. Full Prototype Assembly (`images/pcb_overview.jpg`)
* **Layout:** Single-sided copper-clad zero PCB (perfboard) with point-to-point soldered headers and Dupont jumper harnesses.
* **Power Input:** Yellow `XT60` male connector on the top-right edge feeding the `LM2596S` buck converter.

### 2. NodeMCU ESP8266 `ESP-12E` (`images/esp8266_nodemcu.jpg`)
* **Board Position:** Center of the zero PCB (micro-USB port facing left for laptop serial telemetry).
* **Operating Voltage:** `3.3V` internal logic (`5V` input via USB `VIN` or regulated rail).
* **Role:** Runs sensor fusion over I2C (`D1`/`D2`) and manages dual `SoftwareSerial` ports for GPS and GSM.

### 3. `MPU-6050` (`GY-521`) 6-Axis IMU (`images/mpu6050.jpg`)
* **Board Position:** Bottom-right corner of the zero PCB (red power LED illuminated).
* **Interface & Address:** I2C (`0x68` with `AD0` tied to `GND`).
* **Role:** Measures 3-axis acceleration and angular velocity to compute real-time **Roll** and **Pitch** angles.

### 4. `BMP280` (`HW-611`) Barometric Pressure Sensor (`images/bmp280_hw611.jpg`)
* **Board Position:** Bottom-left corner of the zero PCB (purple 6-pin breakout board).
* **Interface & Address:** I2C (`0x76` with `SDO` pulled low).
* **Role:** Measures atmospheric pressure ($\text{hPa}$) and calculates relative flight altitude ($\text{m}$) against the boot-time ground reference.

### 5. `u-blox NEO-6M` GPS Module (`images/neo6m_gps.jpg`)
* **Board Position:** Middle-right (blue module paired with an external square ceramic patch antenna connected via U.FL coax).
* **Interface:** UART (`9600` baud NMEA).
* **Role:** Acquires satellite lock (`GPS: FIX OK`) and supplies live latitude/longitude coordinates for emergency SMS links.

### 6. `SIM800L` Mini GSM/GPRS Module (`images/sim800l_gsm.jpg`)
* **Board Position:** Top-left corner (red PCB with soldered gold helical spring antenna and micro-SIM slot underneath).
* **Power Requirements:** **`3.7V` to `4.2V` DC** (capable of `2A` peak burst current during cellular transmission).
* **Role:** Transmits automated `DRONE TILT DANGER ALERT!` SMS messages when tilt exceeds $50^\circ$.

### 7. `LM2596S` DC-DC Buck Converter with Voltmeter (`images/lm2596s_buck.jpg`)
* **Board Position:** Top-right corner (blue PCB with onboard 3-digit red 7-segment display showing **`04.0`**).
* **Role:** Steps down the `12V` (`3S`) LiPo battery voltage to a stable **`4.0V`** supply dedicated to powering the `SIM800L`.

---

## 🔌 Complete Wiring & Pinout Table

| Peripheral Module | Module Pin | NodeMCU ESP8266 Pin | Power / Notes |
| :--- | :--- | :--- | :--- |
| **MPU-6050 (IMU)** | `VCC` | `3V3` | `3.3V` power rail |
| | `GND` | `GND` | Common ground |
| | `SCL` | `D1` (`GPIO5`) | Shared I2C Clock |
| | `SDA` | `D2` (`GPIO4`) | Shared I2C Data |
| **BMP280 (`HW-611`)** | `VCC` | `3V3` | `3.3V` power rail |
| | `GND` | `GND` | Common ground |
| | `SCL` | `D1` (`GPIO5`) | Shared I2C Clock |
| | `SDA` | `D2` (`GPIO4`) | Shared I2C Data |
| **NEO-6M (GPS)** | `VCC` | `3V3` (or `VIN`) | `3.3V–5V` compatible |
| | `GND` | `GND` | Common ground |
| | `TX` | `D6` (`GPIO12`) | GPS Transmit → ESP8266 RX |
| | `RX` | `D5` (`GPIO14`) | GPS Receive ← ESP8266 TX |
| **SIM800L (GSM)** | `VCC` | *Buck `OUT+` (`4.0V`)* | **Do NOT connect to `5V` or `3.3V`** |
| | `GND` | *Buck `OUT-` / `GND`* | Must share common `GND` with ESP8266 |
| | `TXD` | `D7` (`GPIO13`) | GSM Transmit → ESP8266 RX |
| | `RXD` | `D8` (`GPIO15`) | GSM Receive ← ESP8266 TX |
| **LM2596S Buck** | `IN+` / `IN-` | *`12V` LiPo (`XT60`)* | Main `3S` battery input |
| | `OUT+` / `OUT-` | *`SIM800L` `VCC`/`GND`* | Calibrated to **`4.0V`** (`04.0`) |

---

## ⚡ Power Architecture Diagram

```text
[ 12V (3S) LiPo Battery ]
           │ (XT60 Connector)
           ▼
[ LM2596S Buck Converter ] ──(Display: 04.0 V)──► [ SIM800L GSM Module ]
           │                                              ▲
     (Common GND)                                         │ (UART D7/D8)
           ▼                                              ▼
[ Laptop USB (5V) ] ────► [ NodeMCU ESP8266 ] ◄───► [ MPU-6050 + BMP280 (I2C D1/D2) ]
                                  ▲
                                  └───────────────► [ NEO-6M GPS (UART D5/D6) ]
```