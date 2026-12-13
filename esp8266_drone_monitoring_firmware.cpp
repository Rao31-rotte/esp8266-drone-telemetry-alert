#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <TinyGPSPlus.h>
#include <SoftwareSerial.h>
#include <ESP8266WiFi.h>

#define MPU_ADDR 0x68

// ==========================================
// User Configuration (Update before upload)
// ==========================================
const char* ssid = "YOUR_WIFI";
const char* password = "YOUR_PASSWORD";
String phoneNumber = "+91XXXXXXXXXX"; // Target recipient phone number

// ==========================================
// Pin Definitions (NodeMCU ESP8266)
// ==========================================
// I2C Bus (Shared by MPU-6050 and BMP280)
const uint8_t I2C_SDA_PIN = D2; // GPIO4
const uint8_t I2C_SCL_PIN = D1; // GPIO5

// UART for NEO-6M GPS
const uint8_t GPS_RX_PIN = D6;  // GPIO12 -> Connect to GPS TX
const uint8_t GPS_TX_PIN = D5;  // GPIO14 -> Connect to GPS RX

// UART for SIM800L GSM
const uint8_t GSM_RX_PIN = D7;  // GPIO13 -> Connect to SIM800L TX
const uint8_t GSM_TX_PIN = D8;  // GPIO15 -> Connect to SIM800L RX

// ==========================================
// Tilt Thresholds & Timing
// ==========================================
const float WARNING_TILT_DEG = 45.0;
const float DANGER_TILT_DEG  = 50.0;
const unsigned long SMS_COOLDOWN_MS = 30000; // Minimum 30s between emergency SMS alerts

// ==========================================
// Objects & State Variables
// ==========================================
Adafruit_BMP280 bmp;
TinyGPSPlus gps;
SoftwareSerial gpsSerial(GPS_RX_PIN, GPS_TX_PIN);
SoftwareSerial gsmSerial(GSM_RX_PIN, GSM_TX_PIN);

float refAltitude = 0.0;
float roll = 0.0;
float pitch = 0.0;
unsigned long lastMpuTime = 0;
unsigned long lastSmsTime = 0;
bool smsSentForCurrentTilt = false;

// ==========================================
// Function Prototypes
// ==========================================
void initMPU6050();
void updateAttitude();
void initSIM800L();
void sendDangerSMS(float currentRoll, float currentPitch, float currentAlt);

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== Initializing Drone Monitoring System ===");

  // Initialize I2C
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  // Initialize MPU-6050
  initMPU6050();
  Serial.println("[OK] MPU-6050 initialized at 0x68");

  // Initialize BMP280 (0x76 default for HW-611, fallback to 0x77)
  if (!bmp.begin(0x76) && !bmp.begin(0x77)) {
    Serial.println("[ERR] Could not find a valid BMP280 sensor!");
  } else {
    bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                    Adafruit_BMP280::SAMPLING_X2,
                    Adafruit_BMP280::SAMPLING_X16,
                    Adafruit_BMP280::FILTER_X16,
                    Adafruit_BMP280::STANDBY_MS_500);
    delay(200);
    // Calibrate ground reference altitude
    float altSum = 0.0;
    for (int i = 0; i < 10; i++) {
      altSum += bmp.readAltitude(1013.25);
      delay(30);
    }
    refAltitude = altSum / 10.0;
    Serial.print("[OK] BMP280 initialized. Reference Altitude: ");
    Serial.print(refAltitude, 2);
    Serial.println(" m");
  }

  // Initialize SoftwareSerial ports for GPS and GSM
  gpsSerial.begin(9600);
  gsmSerial.begin(9600);
  initSIM800L();

  // Optional Wi-Fi setup (non-blocking)
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  lastMpuTime = millis();
  Serial.println("=== System Ready - Streaming Telemetry ===\n");
}

void loop() {
  // Continuously feed GPS NMEA stream
  gpsSerial.listen();
  unsigned long gpsStart = millis();
  while (millis() - gpsStart < 80) {
    while (gpsSerial.available() > 0) {
      gps.encode(gpsSerial.read());
    }
  }

  // Update Roll & Pitch from MPU-6050
  updateAttitude();

  // Read Barometric Pressure & Altitude
  float pressureHpa = bmp.readPressure() / 100.0F;
  float currentAlt  = bmp.readAltitude(1013.25);
  float altDiff     = currentAlt - refAltitude;

  // Evaluate Tilt Thresholds
  float absRoll  = abs(roll);
  float absPitch = abs(pitch);
  float maxTilt  = max(absRoll, absPitch);

  String status = "SAFE";

  if (maxTilt > DANGER_TILT_DEG) {
    status = "DANGER";
    Serial.println("CRITICAL ALERT: Drone crossed 50 degrees");

    if (!smsSentForCurrentTilt && (millis() - lastSmsTime > SMS_COOLDOWN_MS || lastSmsTime == 0)) {
      sendDangerSMS(roll, pitch, currentAlt);
      smsSentForCurrentTilt = true;
      lastSmsTime = millis();
    }
  } else if (maxTilt > WARNING_TILT_DEG) {
    status = "WARNING";
    Serial.println("WARNING: Drone tilted beyond 45 degrees");
  } else {
    status = "SAFE";
    // Reset SMS latch once drone recovers to a safe angle
    if (maxTilt < (WARNING_TILT_DEG - 5.0)) {
      smsSentForCurrentTilt = false;
    }
  }

  // Print formatted single-line telemetry
  Serial.print("Roll: ");
  Serial.print(roll, 2);
  Serial.print(" | Pitch: ");
  Serial.print(pitch, 2);
  Serial.print(" | Pressure: ");
  Serial.print(pressureHpa, 2);
  Serial.print(" hPa | Alt: ");
  Serial.print(currentAlt, 2);
  Serial.print(" m | Ref Alt: ");
  Serial.print(refAltitude, 2);
  Serial.print(" m | Diff: ");
  Serial.print(altDiff, 2);
  Serial.print(" m | GPS: ");
  Serial.print(gps.location.isValid() ? "FIX OK" : "NO FIX");
  Serial.print(" | Status: ");
  Serial.println(status);

  delay(150);
}

void initMPU6050() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B); // PWR_MGMT_1 register
  Wire.write(0x00); // Wake up MPU-6050
  Wire.endTransmission(true);
}

void updateAttitude() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B); // Starting with ACCEL_XOUT_H
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)14, (uint8_t)true);

  if (Wire.available() < 14) return;

  int16_t rawAx = (Wire.read() << 8) | Wire.read();
  int16_t rawAy = (Wire.read() << 8) | Wire.read();
  int16_t rawAz = (Wire.read() << 8) | Wire.read();
  int16_t rawTemp = (Wire.read() << 8) | Wire.read();
  (void)rawTemp;
  int16_t rawGx = (Wire.read() << 8) | Wire.read();
  int16_t rawGy = (Wire.read() << 8) | Wire.read();
  int16_t rawGz = (Wire.read() << 8) | Wire.read();
  (void)rawGz;

  float ax = rawAx / 16384.0;
  float ay = rawAy / 16384.0;
  float az = rawAz / 16384.0;

  float gx = rawGx / 131.0;
  float gy = rawGy / 131.0;

  unsigned long now = millis();
  float dt = (now - lastMpuTime) / 1000.0;
  lastMpuTime = now;

  // Accelerometer tilt angles in degrees
  float accelRoll  = atan2(ay, sqrt(ax * ax + az * az)) * 180.0 / PI;
  float accelPitch = atan2(-ax, sqrt(ay * ay + az * az)) * 180.0 / PI;

  // Complementary filter (96% gyro, 4% accel) for smooth, responsive angles
  roll  = 0.96 * (roll + gx * dt) + 0.04 * accelRoll;
  pitch = 0.96 * (pitch + gy * dt) + 0.04 * accelPitch;
}

void initSIM800L() {
  gsmSerial.listen();
  gsmSerial.println("AT");
  delay(300);
  gsmSerial.println("AT+CMGF=1"); // Set SMS mode to TEXT
  delay(300);
  Serial.println("[OK] SIM800L configured for SMS Text Mode");
}

void sendDangerSMS(float currentRoll, float currentPitch, float currentAlt) {
  gsmSerial.listen();
  Serial.println("[GSM] Dispatching DRONE TILT DANGER ALERT SMS...");

  gsmSerial.println("AT+CMGF=1");
  delay(300);
  gsmSerial.print("AT+CMGS=\"");
  gsmSerial.print(phoneNumber);
  gsmSerial.println("\"");
  delay(400);

  String message = "DRONE TILT DANGER ALERT!\n";
  message += "Tilt crossed 50 degrees.\n\n";
  message += "Roll: " + String(currentRoll, 2) + "\n";
  message += "Pitch: " + String(currentPitch, 2) + "\n";
  message += "Altitude: " + String(currentAlt, 2) + " m\n\n";
  message += "Location:\n";

  if (gps.location.isValid()) {
    message += "https://maps.google.com/?q=";
    message += String(gps.location.lat(), 6) + ",";
    message += String(gps.location.lng(), 6);
  } else {
    message += "GPS Fix Pending";
  }

  gsmSerial.print(message);
  delay(200);
  gsmSerial.write(26); // CTRL+Z ASCII character to send SMS
  delay(2000);

  Serial.println("[GSM] Alert SMS sent.");
}