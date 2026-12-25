# Smart Health Monitoring System

ESP32 based patient health monitor that measures heart rate, SpO2 and body
temperature, shows the values on an OLED display, and sends them over WiFi
to the Blynk IoT app for remote monitoring.

Sem 3 project, Electronics and Biomedical Engineering,
Government Model Engineering College, Thrikkakara.

Team: Vismay M K, Pranav Biju, Nivedh Varma, Aditya Narayanan

## Demo

| OLED display | Blynk app |
|---|---|
| ![OLED](images/oled-display.jpg) | ![Blynk](images/blynk-app.jpg) |

Test readings: 76 bpm heart rate, 97% SpO2, 37.0 C body temperature.

## Hardware

- ESP32 DevKit V1 (WROOM-32)
- MAX30102 pulse oximeter sensor (heart rate + SpO2, I2C)
- LM35 temperature sensor (analog)
- 0.96 inch SSD1306 OLED display (I2C)
- Breadboard, jumper wires, USB/battery power

## Wiring

| Component | Pin | ESP32 |
|---|---|---|
| MAX30102 + OLED | SDA | GPIO 21 |
| MAX30102 + OLED | SCL | GPIO 22 |
| LM35 | VOUT | GPIO 34 (ADC1, input only) |
| All | VCC | 3.3 V |
| All | GND | GND |

MAX30102 and OLED share the I2C bus with different addresses.
GPIO 34 is used for LM35 because ADC1 stays usable while WiFi is active.

## How it works

1. MAX30102 shines red (660 nm) and infrared (880-940 nm) light into the
   finger and measures reflected light (photoplethysmography).
2. Heart rate is calculated from time between pulse peaks.
3. SpO2 is calculated using the ratio of ratios method:
   R = (AC_red/DC_red) / (AC_ir/DC_ir),
   SpO2 = -45.06 R^2 + 30.354 R + 94.845 (Maxim empirical formula).
4. LM35 gives 10 mV per degree C, read through the ESP32 ADC with averaging.
5. Values are shown on the OLED and pushed to Blynk virtual pins
   V0 (heart rate), V1 (SpO2), V2 (temperature) every 2 seconds.

## Code

`health_monitor.ino` - Arduino sketch for ESP32.
Libraries: SparkFun MAX3010x, Adafruit SSD1306 + GFX, Blynk.
Add your own Blynk template ID, auth token and WiFi credentials before uploading.

## Known issue

LM35 is powered from 3.3 V in this build, but its datasheet minimum supply
is 4 V, so temperature readings can be slightly unreliable. Planned fix in
v2: power from 5 V VIN or replace with MAX30205 I2C temperature sensor.

## Roadmap (v2)

- Hand-written I2C drivers for MAX30102 and OLED (no libraries)
- FreeRTOS tasks for sensing, display, BLE and cloud
- BLE GATT service for phone connectivity
- MQTT dashboard instead of Blynk
- Signal filtering, HRV calculation, abnormal value alerts
- Battery power with deep sleep, perfboard build
