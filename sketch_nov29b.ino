
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// =================================
// PIN CONFIGURATION
// =================================

#define LM35_PIN 0

#define SDA_PIN 6
#define SCL_PIN 7

// LCD address
LiquidCrystal_I2C lcd(0x27, 16, 2);

// =================================
// SETUP
// =================================

void setup() {

  Serial.begin(115200);

  // Initialize I2C
  Wire.begin(SDA_PIN, SCL_PIN);

  // Initialize LCD
  lcd.init();
  lcd.backlight();

  // ADC configuration
  analogReadResolution(12);
  analogSetPinAttenuation(LM35_PIN, ADC_11db);

  lcd.setCursor(0, 0);
  lcd.print("ESP32-C3 SYSTEM");

  lcd.setCursor(0, 1);
  lcd.print("Starting...");

  delay(2000);
  lcd.clear();
}

// =================================
// MAIN LOOP
// =================================

void loop() {

  // Average multiple readings
  long total = 0;

  for (int i = 0; i < 10; i++) {
    total += analogRead(LM35_PIN);
    delay(10);
  }

  float averageReading = total / 10.0;

  // Convert ADC reading to voltage
  float voltage = averageReading * (3.3 / 4095.0);

  // LM35: 10mV = 1 degree Celsius
  float temperature = voltage * 100.0;

  // =================================
  // LCD DISPLAY
  // =================================

  lcd.setCursor(0, 0);
  lcd.print("Temperature:");

  lcd.setCursor(0, 1);
  lcd.print(temperature, 1);
  lcd.write(byte(223));
  lcd.print("C       ");

  // =================================
  // SERIAL MONITOR
  // =================================

  Serial.print("ADC: ");
  Serial.print(averageReading);

  Serial.print(" | Temperature: ");
  Serial.print(temperature, 1);

  Serial.println(" C");

  delay(1000);
}
