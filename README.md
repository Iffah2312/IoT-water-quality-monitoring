# IoT-water-quality-monitoring
IoT-Based Water Quality Monitoring and Early Warning System for Aquatic Life at SURIA16 Floating Solar

# IoT-Based Water Quality Monitoring and Early Warning System

A water monitoring prototype for aquatic life at SURIA16 Floating Solar, Universiti Putra Malaysia. It measures acidity (pH), water cloudiness (turbidity) and temperature, then shows the results in the Blynk phone app and sends warnings.

**Course:** ECC3313 Embedded Systems Design
**Team:** BITbyBIT
**Status:** Work in progress

## Hardware and wiring

| Component | Arduino UNO R4 WiFi pin |
|---|---|
| pH sensor (SEN0169-V2) signal | A0 |
| Turbidity sensor (SEN0189) signal | A1 |
| DS18B20 temperature sensor data | D2, with a 4.7 kΩ resistor between data and 5 V |
| All sensor power | 5 V and GND |

## Setup

1. Install the Arduino IDE and the **Arduino UNO R4 Boards** package.
2. In Library Manager, install **OneWire**, **DallasTemperature** and **Blynk**.
3. In Blynk, create these datastreams:

| Pin | Data | Type and range |
|---|---|---|
| V0 | pH | Double, 0 to 14 |
| V1 | Turbidity | Double, 0 to 3000 |
| V2 | Temperature (°C) | Double, -10 to 100 |
| V3 | Status | String |

4. Create these events: `ph_alert`, `turbidity_alert` and `temp_alert`. Turn on their notifications.
5. In `water_monitor_blynk.ino`, enter your Blynk template ID, template name, authentication token, Wi-Fi name and password. Use a 2.4 GHz network.
6. Upload the code and open Serial Monitor at **115200 baud**.

**Do not upload your real token or Wi-Fi password to GitHub.** Keep the placeholders in the public copy.

## How it works

- Sensors are checked every 5 seconds. Each analog reading is the average of 20 samples.
- pH, turbidity and temperature values are sent to Blynk every 2 minutes.
- Status is sent when it changes.
- An alert is sent after 3 bad readings in a row, and repeated at most once an hour if the problem continues.

## Warning limits in the current code

| Parameter | Warning when |
|---|---|
| pH | Below 6.5 or above 8.5 |
| Turbidity | Above 50 NTU (Nephelometric Turbidity Units) |
| Temperature | Below 20 °C or above 32 °C |

These are test settings and still need to be confirmed for the site.

## Calibration

- **pH:** `PH7_VOLTAGE` and `PH4_VOLTAGE` are placeholders. Replace them with voltages measured in pH 7 and pH 4 buffer solutions.
- **Turbidity:** the NTU formula is approximate and has not been calibrated against a turbidity meter.

## Known issues

- Turbidity shows 3000 NTU whenever the sensor voltage is below 2.5 V.
- Turbidity readings are unstable.
- Blynk warnings arrive by email but do not appear as phone pop-ups.
- The program waits for a Blynk connection at startup, so monitoring does not begin without internet.
