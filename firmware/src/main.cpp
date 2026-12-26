// GridSense node, phase R only
// Board: Seeed XIAO ESP32-S3
//
// Reads one PZEM-004T V4, a DS18B20 and a DS3231, and sends each reading
// to the backend over Wi-Fi.
//
// If the meter does not reply, the values are sent as null and marked "timeout".
// The backend then logs a sensor fault, not a lost phase.
// If the clock is not set, nothing is sent, because the time would be wrong.

#include <Arduino.h>
#include <DallasTemperature.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <RTClib.h>
#include <WiFi.h>
#include <Wire.h>

#include "config.h"

const int PIN_TEMP = 2;       // D1
const int PIN_SDA = 5;        // D4
const int PIN_SCL = 6;        // D5
const int PIN_PZEM_TX = 43;   // D6, goes to PZEM RX
const int PIN_PZEM_RX = 44;   // D7, goes to PZEM TX
const int PIN_RELAY = 7;      // D8

// The SSR input is wired from 5 V to the pin, so HIGH means off
const int RELAY_OFF = HIGH;

// Every PZEM answers to 0xF8. This only works with one meter on the line.
const uint8_t PZEM_ADDRESS = 0xF8;

const unsigned long PZEM_WAIT_MS = 450;
const unsigned long WIFI_RETRY_MS = 10000;

struct Reading {
  bool ok;
  const char* quality;
  float voltage, current, power, energy, frequency, powerFactor;
};

OneWire oneWire(PIN_TEMP);
DallasTemperature tempSensor(&oneWire);
RTC_DS3231 rtc;
bool rtcFound = false;
unsigned long lastWifiTry = 0;

uint16_t crc16(const uint8_t* data, size_t length) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < length; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++) {
      crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
    }
  }
  return crc;
}

uint16_t read16(const uint8_t* p) {
  return ((uint16_t)p[0] << 8) | p[1];
}

// The PZEM sends 32-bit values with the low half first
uint32_t read32(const uint8_t* p) {
  return ((uint32_t)read16(p + 2) << 16) | read16(p);
}

Reading failed(const char* quality) {
  return {false, quality, 0, 0, 0, 0, 0, 0};
}

Reading readPzem() {
  uint8_t request[8] = {PZEM_ADDRESS, 0x04, 0x00, 0x00, 0x00, 0x0A, 0, 0};
  uint16_t crc = crc16(request, 6);
  request[6] = crc & 0xFF;
  request[7] = crc >> 8;

  while (Serial1.available()) Serial1.read();
  Serial1.write(request, 8);
  Serial1.flush();

  unsigned long start = millis();
  while (Serial1.available() < 25 && millis() - start < PZEM_WAIT_MS) delay(5);
  if (Serial1.available() < 25) return failed("timeout");

  uint8_t reply[25];
  Serial1.readBytes(reply, 25);
  uint16_t replyCrc = reply[23] | ((uint16_t)reply[24] << 8);
  if (reply[1] != 0x04 || crc16(reply, 23) != replyCrc) return failed("comm_error");

  Reading r;
  r.ok = true;
  r.quality = "good";
  r.voltage = read16(reply + 3) * 0.1f;
  r.current = read32(reply + 5) * 0.001f;
  r.power = read32(reply + 9) * 0.1f;
  r.energy = read32(reply + 13) * 0.001f;   // Wh to kWh
  r.frequency = read16(reply + 17) * 0.1f;
  r.powerFactor = read16(reply + 19) * 0.01f;
  return r;
}

// Enclosure temperature, or NAN if the sensor is missing
float readTemperature() {
  tempSensor.requestTemperatures();
  float t = tempSensor.getTempCByIndex(0);
  // -127 means not connected. 85 is what it shows before the first reading.
  if (t < -40 || t >= 85) return NAN;
  return t;
}

// The DS3231 is kept in UTC. Returns false if the time can't be trusted.
bool readTime(char* out, size_t size) {
  if (!rtcFound || rtc.lostPower()) return false;
  DateTime now = rtc.now();
  snprintf(out, size, "%04d-%02d-%02dT%02d:%02d:%02dZ", now.year(), now.month(), now.day(),
           now.hour(), now.minute(), now.second());
  return true;
}

void writeNumber(char* out, size_t size, bool ok, float value, int decimals) {
  if (ok && !isnan(value)) {
    snprintf(out, size, "%.*f", decimals, value);
  } else {
    snprintf(out, size, "null");
  }
}

void buildJson(char* out, size_t size, const Reading& r, float temperature, const char* time) {
  char v[16], i[16], p[16], e[16], f[16], pf[16], t[16];
  writeNumber(v, sizeof v, r.ok, r.voltage, 1);
  writeNumber(i, sizeof i, r.ok, r.current, 3);
  writeNumber(p, sizeof p, r.ok, r.power, 1);
  writeNumber(e, sizeof e, r.ok, r.energy, 3);
  writeNumber(f, sizeof f, r.ok, r.frequency, 1);
  writeNumber(pf, sizeof pf, r.ok, r.powerFactor, 2);
  writeNumber(t, sizeof t, true, temperature, 1);
  snprintf(out, size,
           "{\"device_id\":%d,\"phase\":\"R\",\"voltage\":%s,\"current\":%s,\"power\":%s,"
           "\"energy\":%s,\"frequency\":%s,\"power_factor\":%s,\"temperature\":%s,"
           "\"sampled_at\":\"%s\",\"sampling_interval_ms\":%d,\"source\":\"REAL\","
           "\"data_quality\":\"%s\"}",
           DEVICE_ID, v, i, p, e, f, pf, t, time, SAMPLE_MS, r.quality);
}

void send(const char* json) {
  HTTPClient http;
  http.begin(SERVER_URL);
  http.setTimeout(3000);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Ingest-Key", INGEST_KEY);
  int code = http.POST(json);
  Serial.printf("Sent, server replied %d\n", code);
  http.end();
}

// Type "SET 2026 12 20 10 30 00" in the Serial Monitor to set the clock (UTC)
void checkSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  int y, mo, d, h, mi, s;
  if (sscanf(line.c_str(), "SET %d %d %d %d %d %d", &y, &mo, &d, &h, &mi, &s) == 6 && rtcFound) {
    rtc.adjust(DateTime(y, mo, d, h, mi, s));
    Serial.println("Clock set");
  }
}

void setup() {
  // Relay off before anything else. Set twice, because some core versions
  // ignore a write to a pin that is not an output yet.
  digitalWrite(PIN_RELAY, RELAY_OFF);
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, RELAY_OFF);

  Serial.begin(115200);
  Serial1.begin(9600, SERIAL_8N1, PIN_PZEM_RX, PIN_PZEM_TX);
  tempSensor.begin();
  Wire.begin(PIN_SDA, PIN_SCL);
  rtcFound = rtc.begin();
  if (!rtcFound) Serial.println("DS3231 not found. Check SDA and SCL.");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void loop() {
  unsigned long start = millis();
  checkSerial();

  Reading r = readPzem();
  float temperature = readTemperature();
  if (r.ok) {
    Serial.printf("%.1f V  %.3f A  %.1f W  %.1f Hz  PF %.2f\n", r.voltage, r.current, r.power,
                  r.frequency, r.powerFactor);
  } else {
    Serial.printf("No good reply from the PZEM (%s)\n", r.quality);
  }

  char time[24];
  if (!readTime(time, sizeof time)) {
    Serial.println("Clock not set, so nothing was sent. Use the SET command.");
  } else if (WiFi.status() == WL_CONNECTED) {
    char json[420];
    buildJson(json, sizeof json, r, temperature, time);
    send(json);
  } else if (millis() - lastWifiTry > WIFI_RETRY_MS) {
    lastWifiTry = millis();
    Serial.println("Wi-Fi is down, trying again");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }

  while (millis() - start < SAMPLE_MS) {
    checkSerial();
    delay(20);
  }
}
