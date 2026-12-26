/*
  Water quality monitor - Arduino UNO R4 WiFi + Blynk

  Wiring:
    pH sensor SIG       -> A0
    Turbidity SIG       -> A1   (SEN0189)
    DS18B20 DATA        -> D2   (4.7k pull-up between DATA and 5V)
    All sensors VCC     -> 5V,  GND -> GND

  Serial Monitor: 115200 baud
  Libraries (Library Manager): OneWire, DallasTemperature, Blynk

  Blynk datastreams: V0 pH (Double 0-14), V1 turbidity (Double 0-3000),
                     V2 temperature (Double -10-100), V3 status (String)
  Blynk events:      ph_alert, turbidity_alert, temp_alert
*/

// Paste these from the Blynk console. They must stay above the Blynk include.
#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN    "YOUR_AUTH_TOKEN"
#define BLYNK_PRINT Serial

#include <WiFiS3.h>
#include <BlynkSimpleWifi.h>
#include <OneWire.h>
#include <DallasTemperature.h>

char ssid[] = "YOUR_WIFI_NAME";      // 2.4 GHz network only
char pass[] = "YOUR_WIFI_PASSWORD";

const int PH_PIN       = A0;
const int TURB_PIN     = A1;
const int ONE_WIRE_PIN = 2;

const float ADC_MAX = 16383.0;   // 14-bit
const float VREF    = 5.0;

// pH two-point calibration (replace with your buffer readings)
const float PH7_VOLTAGE = 2.50;   // PLACEHOLDER
const float PH4_VOLTAGE = 3.00;   // PLACEHOLDER
const float PH_SLOPE = (7.0 - 4.0) / (PH7_VOLTAGE - PH4_VOLTAGE);

// Warning limits - change to suit your water
const float PH_MIN   = 6.5;
const float PH_MAX   = 8.5;
const float TURB_MAX = 50.0;   // NTU
const float TEMP_MIN = 20.0;   // C
const float TEMP_MAX = 32.0;   // C

const unsigned long READ_INTERVAL  = 5000UL;     // check sensors every 5 s
const unsigned long SEND_INTERVAL  = 120000UL;   // send to Blynk every 2 min
const unsigned long ALERT_COOLDOWN = 3600000UL;  // repeat a warning at most hourly
const int CONFIRM_COUNT = 3;                     // bad readings in a row before warning

OneWire oneWire(ONE_WIRE_PIN);
DallasTemperature tempSensor(&oneWire);
BlynkTimer timer;

struct Alert {
  const char* eventCode;
  int badCount;
  bool sent;
  unsigned long lastSent;
};

Alert phAlert   = {"ph_alert", 0, false, 0};
Alert turbAlert = {"turbidity_alert", 0, false, 0};
Alert tempAlert = {"temp_alert", 0, false, 0};

float ph = 7.0, ntu = 0.0, tempC = DEVICE_DISCONNECTED_C;
bool haveReading = false;
String lastStatus = "";

float readVoltage(int pin) {
  long sum = 0;
  for (int i = 0; i < 20; i++) {
    sum += analogRead(pin);
    delay(5);
  }
  return (sum / 20.0) * VREF / ADC_MAX;
}

float voltageToPH(float v) {
  float value = 7.0 + PH_SLOPE * (v - PH7_VOLTAGE);
  return constrain(value, 0.0, 14.0);
}

// Approximate curve for the SEN0189 (clear water is about 4.2 V)
float voltageToNTU(float v) {
  if (v < 2.5) return 3000.0;
  if (v > 4.2) return 0.0;
  float value = -1120.4 * v * v + 5742.3 * v - 4352.9;
  return value < 0.0 ? 0.0 : value;
}

void checkAlert(Alert &a, bool bad, const String &message) {
  if (!bad) {
    a.badCount = 0;
    return;
  }
  if (a.badCount < CONFIRM_COUNT) a.badCount++;

  bool cooledDown = !a.sent || millis() - a.lastSent >= ALERT_COOLDOWN;
  if (a.badCount >= CONFIRM_COUNT && cooledDown && Blynk.connected()) {
    Blynk.logEvent(a.eventCode, message);
    a.sent = true;
    a.lastSent = millis();
  }
}

void readSensors() {
  ph  = voltageToPH(readVoltage(PH_PIN));
  ntu = voltageToNTU(readVoltage(TURB_PIN));
  tempSensor.requestTemperatures();
  tempC = tempSensor.getTempCByIndex(0);
  haveReading = true;

  bool tempOK = tempC != DEVICE_DISCONNECTED_C;
  bool phBad   = ph < PH_MIN || ph > PH_MAX;
  bool turbBad = ntu > TURB_MAX;
  bool tempBad = tempOK && (tempC < TEMP_MIN || tempC > TEMP_MAX);

  Serial.print("pH: ");            Serial.print(ph, 2);
  Serial.print("  Turbidity: ");   Serial.print(ntu, 0);
  Serial.print(" NTU  Temp: ");
  if (tempOK) Serial.println(tempC, 1);
  else        Serial.println("sensor not found");

  checkAlert(phAlert, phBad, String("pH out of range: ") + String(ph, 2));
  checkAlert(turbAlert, turbBad, String("Water is cloudy: ") + String(ntu, 0) + " NTU");
  checkAlert(tempAlert, tempBad, String("Temperature out of range: ") + String(tempC, 1) + " C");

  String status = "";
  if (phBad)   status += "pH! ";
  if (turbBad) status += "Turbidity! ";
  if (tempBad) status += "Temperature! ";
  if (!tempOK) status += "Temp sensor missing";
  if (status == "") status = "Normal";

  // Status is sent only when it changes, to save messages
  if (status != lastStatus && Blynk.connected()) {
    Blynk.virtualWrite(V3, status);
    lastStatus = status;
  }
}

void sendToBlynk() {
  if (!haveReading || !Blynk.connected()) return;
  Blynk.virtualWrite(V0, ph);
  Blynk.virtualWrite(V1, ntu);
  if (tempC != DEVICE_DISCONNECTED_C) Blynk.virtualWrite(V2, tempC);
}

BLYNK_CONNECTED() {
  lastStatus = "";   // resend status after reconnecting
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  analogReadResolution(14);
  tempSensor.begin();

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);   // waits until connected

  timer.setInterval(READ_INTERVAL, readSensors);
  timer.setInterval(SEND_INTERVAL, sendToBlynk);
  readSensors();
  sendToBlynk();
}

void loop() {
  Blynk.run();
  timer.run();
}
