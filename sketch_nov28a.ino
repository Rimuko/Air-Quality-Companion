
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "ScioSense_ENS160.h"

// =====================================
// PIN ASSIGNMENTS
// =====================================

// TFT ST7735S
#define TFT_SCLK 4
#define TFT_MOSI 6
#define TFT_CS   7
#define TFT_DC   2
#define TFT_RST  3

// ENS160
#define ENS_SDA 8
#define ENS_SCL 9

// Analog sensors
#define MQ135_PIN 0
#define LM35_PIN  1

// LED INDICATORS
#define ORANGE_LED 20
#define RED_LED    21

// =====================================
// SETTINGS
// =====================================

const unsigned long SENSOR_INTERVAL = 1000;

#define MQ135_SAMPLES 10

// =====================================
// OBJECTS
// =====================================

Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

ScioSense_ENS160 ens160(ENS160_I2CADDR_1);

// =====================================
// VARIABLES
// =====================================

// MQ135
int mq135Raw = 0;

// LM35
float temperature = 0;

// ENS160
int aqi = 0;
int eco2 = 0;
int tvoc = 0;

bool ensReady = false;

// Timing
unsigned long lastSensorUpdate = 0;

// =====================================
// MQ135 READING
// =====================================

int readMQ135() {

  long total = 0;

  for (int i = 0; i < MQ135_SAMPLES; i++) {

    total += analogRead(MQ135_PIN);

    delay(5);
  }

  return total / MQ135_SAMPLES;
}

// =====================================
// SENSOR READING
// =====================================

void readSensors() {

  // MQ135 GAS SENSOR
  mq135Raw = readMQ135();

  // LM35 TEMPERATURE SENSOR
  int lm35MilliVolts = analogReadMilliVolts(LM35_PIN);

  temperature = lm35MilliVolts / 10.0;

  // ENS160 AIR QUALITY SENSOR
  if (ensReady && ens160.available()) {

    if (ens160.measure(true)) {

      aqi = ens160.getAQI();

      eco2 = ens160.geteCO2();

      tvoc = ens160.getTVOC();
    }
  }

  // SERIAL MONITOR
  Serial.println();
  Serial.println("================================");
  Serial.println("       AIR QUALITY DATA");
  Serial.println("================================");

  Serial.print("MQ135 Gas Response: ");
  Serial.println(mq135Raw);

  Serial.print("Temperature: ");
  Serial.print(temperature, 1);
  Serial.println(" C");

  if (ensReady) {

    Serial.print("AQI: ");
    Serial.println(aqi);

    Serial.print("eCO2: ");
    Serial.print(eco2);
    Serial.println(" ppm");

    Serial.print("TVOC: ");
    Serial.print(tvoc);
    Serial.println(" ppb");

  } else {

    Serial.println("ENS160 NOT DETECTED");
  }

  Serial.println("================================");
}

// =====================================
// AQI DESCRIPTION
// =====================================

const char* getAQIStatus(int value) {

  switch (value) {

    case 1:
      return "EXCELLENT";

    case 2:
      return "GOOD";

    case 3:
      return "MODERATE";

    case 4:
      return "POOR";

    case 5:
      return "UNHEALTHY";

    default:
      return "WARMING UP";
  }
}

// =====================================
// LED AIR QUALITY INDICATORS
// =====================================

void updateLEDs() {

  // Default: both OFF
  digitalWrite(20, LOW);
  digitalWrite(21, LOW);

  if (!ensReady) {
    return;
  }

  if (aqi >= 1 && aqi <= 3) {

    digitalWrite(20, HIGH);  // ORANGE

  } 
  else if (aqi >= 4 && aqi <= 5) {

    digitalWrite(21, HIGH);  // RED

  }
}

// =====================================
// TFT DISPLAY
// =====================================

void updateDisplay() {

  tft.fillScreen(ST77XX_BLACK);

  tft.setTextSize(1);

  // HEADER
  tft.setTextColor(ST77XX_CYAN);

  tft.setCursor(5, 3);
  tft.println("INDOOR AIR MONITOR");

  tft.drawFastHLine(5, 15, 150, ST77XX_WHITE);

  // MQ135 SECTION
  tft.setTextColor(ST77XX_YELLOW);

  tft.setCursor(5, 20);
  tft.println("MQ135 - GAS RESPONSE");

  tft.setTextColor(ST77XX_WHITE);

  tft.setCursor(5, 32);
  tft.print("Raw ADC: ");
  tft.println(mq135Raw);

  tft.drawFastHLine(5, 45, 150, ST77XX_WHITE);

  // ENS160 SECTION
  tft.setTextColor(ST77XX_CYAN);

  tft.setCursor(5, 49);
  tft.println("ENS160 - AIR QUALITY");

  if (ensReady) {

    tft.setTextColor(ST77XX_WHITE);

    // AQI
    tft.setCursor(5, 62);
    tft.print("AQI: ");
    tft.print(aqi);
    tft.print(" - ");
    tft.println(getAQIStatus(aqi));

    // eCO2
    tft.setCursor(5, 77);
    tft.print("eCO2: ");
    tft.print(eco2);
    tft.println(" ppm");

    // TVOC
    tft.setCursor(5, 90);
    tft.print("TVOC: ");
    tft.print(tvoc);
    tft.println(" ppb");

  } else {

    tft.setTextColor(ST77XX_RED);

    tft.setCursor(5, 65);
    tft.println("ENS160 NOT FOUND");
  }

  tft.drawFastHLine(5, 106, 150, ST77XX_WHITE);

  // TEMPERATURE SECTION
  tft.setTextColor(ST77XX_GREEN);

  tft.setCursor(5, 113);
  tft.print("TEMPERATURE: ");

  tft.setTextColor(ST77XX_WHITE);

  tft.print(temperature, 1);
  tft.println(" C");
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  // ADC
  analogReadResolution(12);

  // LED INITIALIZATION
  pinMode(ORANGE_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  digitalWrite(ORANGE_LED, LOW);
  digitalWrite(RED_LED, LOW);

  // TFT INITIALIZATION
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);

  tft.initR(INITR_BLACKTAB);

  tft.setRotation(1);

  tft.fillScreen(ST77XX_BLACK);

  tft.setTextColor(ST77XX_WHITE);

  tft.setTextSize(1);

  tft.setCursor(10, 40);

  tft.println("Starting system...");

  // ENS160 INITIALIZATION
  ens160.setI2C(ENS_SDA, ENS_SCL);

  ensReady = ens160.begin();

  if (ensReady) {

    ens160.setMode(ENS160_OPMODE_STD);

    Serial.println("ENS160 CONNECTED!");

  } else {

    Serial.println("ENS160 NOT DETECTED!");
  }

  Serial.println("AIR QUALITY MONITOR STARTED");

  delay(1000);

  lastSensorUpdate = millis();
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  if (millis() - lastSensorUpdate >= SENSOR_INTERVAL) {

    lastSensorUpdate = millis();

    readSensors();

    updateLEDs();

    updateDisplay();
  }
}
