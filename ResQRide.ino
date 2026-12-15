
#include <Wire.h>
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <math.h>

// Pin definitions
#define SDA_PIN 21
#define SCL_PIN 22
#define GPS_RX 16
#define GPS_TX 17
#define GSM_RX 26
#define GSM_TX 27
#define LED_PIN 18
#define CANCEL_BUTTON 4

// Settings
const char PHONE_NUMBER[] = "+917709810895";

const float IMPACT_THRESHOLD = 20.0;
const float GYRO_THRESHOLD = 4.0;

const unsigned long CANCEL_TIME = 15000;
const unsigned long COOLDOWN_TIME = 60000;
const unsigned long CALL_TIME = 20000;
const unsigned long BUTTON_DEBOUNCE = 80;

// Objects
TinyGPSPlus gps;
HardwareSerial GPS(2);
HardwareSerial GSM(1);

// Sensor variables
uint8_t mpuAddress = 0;
uint8_t whoAmI = 0;
bool sensorReady = false;

// Accident variables
bool accidentPending = false;
bool alertSent = false;

unsigned long accidentStart = 0;
unsigned long lastAlert = 0;
unsigned long lastBlink = 0;
unsigned long lastPrintedSecond = 99;

// LED variables
bool ledState = false;

// Button variables
bool buttonTiming = false;
unsigned long buttonPressStart = 0;

// ---------------- MPU FUNCTIONS ----------------

bool devicePresent(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

uint8_t readRegister(uint8_t reg) {
  Wire.beginTransmission(mpuAddress);
  Wire.write(reg);

  if (Wire.endTransmission(false) != 0) {
    return 0;
  }

  Wire.requestFrom((int)mpuAddress, 1);

  if (Wire.available()) {
    return Wire.read();
  }

  return 0;
}

void writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(mpuAddress);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

int16_t readSigned16(uint8_t reg) {
  uint8_t highByte = readRegister(reg);
  uint8_t lowByte = readRegister(reg + 1);

  return (int16_t)((highByte << 8) | lowByte);
}

bool initializeSensor() {
  uint8_t addresses[] = {0x68, 0x69, 0x70};

  for (uint8_t address : addresses) {
    if (devicePresent(address)) {
      mpuAddress = address;
      whoAmI = readRegister(0x75);

      if (whoAmI == 0x68 || whoAmI == 0x70) {
        writeRegister(0x6B, 0x00);
        delay(100);

        writeRegister(0x1C, 0x10);
        writeRegister(0x1B, 0x08);
        writeRegister(0x1A, 0x03);

        Serial.println("Motion sensor initialized.");
        return true;
      }
    }
  }

  Serial.println(
    "ERROR: Motion sensor not found. Check sensor connections."
  );
  return false;
}

bool readMotion(float &acceleration, float &gyro) {
  int16_t ax = readSigned16(0x3B);
  int16_t ay = readSigned16(0x3D);
  int16_t az = readSigned16(0x3F);

  int16_t gx = readSigned16(0x43);
  int16_t gy = readSigned16(0x45);
  int16_t gz = readSigned16(0x47);

  float axg = ax / 4096.0;
  float ayg = ay / 4096.0;
  float azg = az / 4096.0;

  acceleration = sqrt(
    axg * axg + ayg * ayg + azg * azg
  ) * 9.80665;

  float gxRad = (gx / 65.5) * 0.01745329252;
  float gyRad = (gy / 65.5) * 0.01745329252;
  float gzRad = (gz / 65.5) * 0.01745329252;

  gyro = sqrt(
    gxRad * gxRad + gyRad * gyRad + gzRad * gzRad
  );

  return true;
}

// ---------------- GPS ----------------

void updateGPS() {
  while (GPS.available()) {
    gps.encode(GPS.read());
  }
}

String getLocationMessage() {
  if (gps.location.isValid() &&
      gps.location.age() < 10000) {
    String link = "https://maps.google.com/?q=";
    link += String(gps.location.lat(), 6);
    link += ",";
    link += String(gps.location.lng(), 6);
    return link;
  }

  return "GPS fix is not available currently.";
}

// ---------------- GSM ----------------

bool waitForText(const char *target, unsigned long timeout) {
  unsigned long start = millis();
  String response = "";

  while (millis() - start < timeout) {
    while (GSM.available()) {
      char c = GSM.read();
      response += c;

      if (response.indexOf(target) >= 0) {
        return true;
      }
    }

    updateGPS();
    delay(5);
  }

  return false;
}

void sendSMS(String message) {
  GSM.println("AT+CMGF=1");
  waitForText("OK", 2000);

  GSM.print("AT+CMGS=\"");
  GSM.print(PHONE_NUMBER);
  GSM.println("\"");

  if (waitForText(">", 5000)) {
    GSM.print(message);
    GSM.write(26);

    if (waitForText("OK", 15000)) {
      Serial.println("Emergency SMS sent successfully.");
    } else {
      Serial.println(
        "ERROR: SMS sending was not confirmed by the GSM module."
      );
    }
  } else {
    Serial.println("ERROR: GSM module did not provide the SMS prompt.");
  }
}

void makeCall() {
  GSM.print("ATD");
  GSM.print(PHONE_NUMBER);
  GSM.println(";");

  Serial.println("Calling emergency contact...");

  unsigned long start = millis();

  while (millis() - start < CALL_TIME) {
    updateGPS();
    delay(10);
  }

  GSM.println("ATH");
  delay(1000);

  Serial.println("Call ended.");
}

// ---------------- ACCIDENT ALERT ----------------

void triggerAccident() {
  Serial.println("Sending emergency alert...");

  String message =
    "EMERGENCY ALERT: A possible road accident has been detected. "
    "Please check on the rider immediately. ";

  message += getLocationMessage();

  sendSMS(message);
  makeCall();

  digitalWrite(LED_PIN, LOW);
  ledState = false;

  accidentPending = false;
  alertSent = true;
  lastAlert = millis();

  buttonTiming = false;
  lastPrintedSecond = 99;

  Serial.println("Emergency alert process completed.");
}

// ---------------- SETUP ----------------

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Button connected between GPIO 4 and GND
  pinMode(CANCEL_BUTTON, INPUT_PULLUP);

  Wire.begin(SDA_PIN, SCL_PIN);
  sensorReady = initializeSensor();

  GPS.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  GSM.begin(9600, SERIAL_8N1, GSM_RX, GSM_TX);

  delay(1000);

  GSM.println("AT");
  delay(500);

  GSM.println("ATE0");
  delay(500);

  GSM.println("AT+CMGF=1");
  delay(500);

  Serial.println("Smart helmet system started.");
}

// ---------------- LOOP ----------------

void loop() {
  updateGPS();

  if (!sensorReady) {
    delay(100);
    return;
  }

  // Re-arm after cooldown
  if (alertSent &&
      millis() - lastAlert >= COOLDOWN_TIME) {
    alertSent = false;
    Serial.println("System rearmed.");
  }

  // ---------- CANCELLATION COUNTDOWN ----------
  if (accidentPending) {
    // Check the button first, before updating the LED
    // or checking whether the countdown has expired.
    if (digitalRead(CANCEL_BUTTON) == LOW) {
      if (!buttonTiming) {
        buttonTiming = true;
        buttonPressStart = millis();
      }

      if (millis() - buttonPressStart >= BUTTON_DEBOUNCE) {
        accidentPending = false;
        buttonTiming = false;
        lastPrintedSecond = 99;

        digitalWrite(LED_PIN, LOW);
        ledState = false;

        Serial.println("Alert cancelled by button.");

        // Wait for release so one press cannot retrigger
        while (digitalRead(CANCEL_BUTTON) == LOW) {
          updateGPS();
          delay(10);
        }

        delay(50);
        return;
      }
    } else {
      buttonTiming = false;
    }

    // Blink LED while waiting
    if (millis() - lastBlink >= 250) {
      lastBlink = millis();
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState);
    }

    unsigned long elapsed = millis() - accidentStart;

    // Countdown expired
    if (elapsed >= CANCEL_TIME) {
      Serial.println(
        "ERROR: Cancellation time expired. Sending emergency alert."
      );

      digitalWrite(LED_PIN, HIGH);
      triggerAccident();
      return;
    }

    // Print countdown once per second
    unsigned long timeLeft =
      (CANCEL_TIME - elapsed + 999) / 1000;

    if (timeLeft != lastPrintedSecond) {
      lastPrintedSecond = timeLeft;

      Serial.print("Cancellation time left: ");
      Serial.print(timeLeft);
      Serial.println(" seconds");
    }

    delay(10);
    return;
  }

  // Reset countdown and button state when not pending
  lastPrintedSecond = 99;
  buttonTiming = false;

  // ---------- NORMAL ACCIDENT DETECTION ----------
  if (!alertSent) {
    float acceleration = 0;
    float gyro = 0;

    if (readMotion(acceleration, gyro)) {
      // Sensor readings are deliberately not printed
      if (acceleration > IMPACT_THRESHOLD ||
          gyro > GYRO_THRESHOLD) {
        accidentPending = true;
        accidentStart = millis();
        lastBlink = millis();
        lastPrintedSecond = 99;

        buttonTiming = false;
        ledState = false;

        digitalWrite(LED_PIN, LOW);

        Serial.println("Possible accident detected!");
        Serial.println(
          "Press and hold the cancel button within 15 seconds."
        );
      }
    }
  }

  delay(100);
}
