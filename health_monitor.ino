/*
  Smart Health Monitoring System
  ESP32 + MAX30102 (heart rate, SpO2) + LM35 (temperature)
  + SSD1306 OLED + Blynk IoT dashboard

  Sem 3 project, EBE, Govt Model Engineering College Thrikkakara
  Team: Vismay M K, Pranav Biju, Nivedh Varma, Aditya Narayanan

  Libraries: SparkFun MAX3010x, Adafruit SSD1306, Adafruit GFX, Blynk
  Before uploading, add your Blynk template ID, auth token,
  WiFi SSID and password below.
*/

#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Health Monitor"
#define BLYNK_AUTH_TOKEN "YOUR_AUTH_TOKEN"

#include <WiFi.h>
#include <Wire.h>
#include <BlynkSimpleEsp32.h>
#include "MAX30105.h"
#include "heartRate.h"
#include "spo2_algorithm.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

#define LM35_PIN 34          // ADC1, works while WiFi is on
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

MAX30105 particleSensor;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute;
int beatAvg;

uint32_t irBuffer[100];
uint32_t redBuffer[100];
int32_t spo2;
int8_t validSPO2;
int32_t heartRate;
int8_t validHeartRate;

float readTemperature() {
  long sum = 0;
  for (int i = 0; i < 20; i++) {
    sum += analogRead(LM35_PIN);
    delay(2);
  }
  float avg = sum / 20.0;
  float voltage = avg * 3.3 / 4095.0;   // ESP32 ADC reference
  return voltage * 100.0;               // LM35: 10 mV per degree C
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);                   // SDA, SCL shared I2C bus

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
    while (1);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Health Monitor");
  display.println("Starting...");
  display.display();

  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30102 not found");
    while (1);
  }
  particleSensor.setup();
  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeGreen(0);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}

void loop() {
  Blynk.run();

  // Collect 100 samples for SpO2 calculation
  for (byte i = 0; i < 100; i++) {
    while (!particleSensor.available()) particleSensor.check();
    redBuffer[i] = particleSensor.getRed();
    irBuffer[i] = particleSensor.getIR();
    particleSensor.nextSample();

    // Heart rate from IR signal peaks
    if (checkForBeat(irBuffer[i])) {
      long delta = millis() - lastBeat;
      lastBeat = millis();
      beatsPerMinute = 60 / (delta / 1000.0);
      if (beatsPerMinute < 255 && beatsPerMinute > 20) {
        rates[rateSpot++] = (byte)beatsPerMinute;
        rateSpot %= RATE_SIZE;
        beatAvg = 0;
        for (byte x = 0; x < RATE_SIZE; x++) beatAvg += rates[x];
        beatAvg /= RATE_SIZE;
      }
    }
  }

  maxim_heart_rate_and_oxygen_saturation(
      irBuffer, 100, redBuffer, &spo2, &validSPO2,
      &heartRate, &validHeartRate);

  long irValue = particleSensor.getIR();
  float temperature = readTemperature();

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("== Health Monitor ==");
  if (irValue > 50000) {
    display.print("Heart Rate: ");
    display.print(beatAvg);
    display.println(" bpm");
    display.print("SpO2      : ");
    display.print(validSPO2 ? spo2 : 0);
    display.println(" %");
    display.print("Temp      : ");
    display.print(temperature, 1);
    display.println(" C");
    display.println("Finger detected");

    Blynk.virtualWrite(V0, beatAvg);
    Blynk.virtualWrite(V1, validSPO2 ? spo2 : 0);
    Blynk.virtualWrite(V2, temperature);
  } else {
    display.println("Place finger");
    display.println("on sensor...");
  }
  display.display();

  Serial.print("HR: "); Serial.print(beatAvg);
  Serial.print(" SpO2: "); Serial.print(validSPO2 ? spo2 : 0);
  Serial.print(" Temp: "); Serial.println(temperature, 1);
}
