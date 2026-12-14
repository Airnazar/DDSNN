#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <stdint.h>
#include <string.h>

// DDSNN X_test experiment (ESP32-S3): little-endian uint32 and IEEE-754 float32.
// Frame: uint32 chunk_id (1..606), uint32 partition (0=Node1, 1=Node2),
// then a fixed-length float32 activation vector (3072 or 736 floats).
// Reply: uint32 chunk_id, float32 probability of the positive class.
// One test window is in flight at a time. This is a stop-and-wait accuracy
// / end-to-end timing experiment, NOT the optimized pipelined implementation.
static_assert(sizeof(uint32_t) == 4, "uint32_t must be 4 bytes");
static_assert(sizeof(float) == 4, "float must be IEEE 754 single precision");
constexpr uint32_t kTestWindows = 606;
constexpr size_t kInputFloats = 300;
constexpr size_t kNode1Floats = 3072;
constexpr size_t kNode2Floats = 736;
constexpr uint32_t kSocketTimeoutMs = 10000;

inline bool writeExact(WiFiClient &client, const void *src, size_t n) {
  const uint8_t *p = static_cast<const uint8_t *>(src);
  const uint32_t started = millis();
  while (n) {
    if (!client.connected() && !client.available()) return false;
    size_t wrote = client.write(p, n);
    if (wrote) { p += wrote; n -= wrote; }
    else if (millis() - started >= kSocketTimeoutMs) return false;
    else delay(1);
  }
  return true;
}
inline bool readExact(WiFiClient &client, void *dst, size_t n) {
  uint8_t *p = static_cast<uint8_t *>(dst);
  const uint32_t started = millis();
  while (n) {
    int available = client.available();
    if (available > 0) {
      size_t want = min(n, static_cast<size_t>(available));
      int got = client.read(p, want);
      if (got > 0) { p += got; n -= got; continue; }
    }
    if (!client.connected()) return false;
    if (millis() - started >= kSocketTimeoutMs) return false;
    delay(1);
  }
  return true;
}
inline bool sendActivations(WiFiClient &c, uint32_t chunk, uint32_t partition,
                            const float *values, size_t count) {
  return writeExact(c, &chunk, sizeof(chunk)) &&
         writeExact(c, &partition, sizeof(partition)) &&
         writeExact(c, values, count * sizeof(float));
}
inline bool readFrameHeader(WiFiClient &c, uint32_t &chunk, uint32_t &partition) {
  return readExact(c, &chunk, sizeof(chunk)) &&
         readExact(c, &partition, sizeof(partition));
}
inline bool sendPrediction(WiFiClient &c, uint32_t chunk, float prediction) {
  return writeExact(c, &chunk, sizeof(chunk)) &&
         writeExact(c, &prediction, sizeof(prediction));
}
inline bool readPrediction(WiFiClient &c, uint32_t &chunk, float &prediction) {
  return readExact(c, &chunk, sizeof(chunk)) &&
         readExact(c, &prediction, sizeof(prediction));
}
inline void connectWifi(const char *ssid, const char *password) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) { Serial.print("."); delay(500); }
  Serial.print("\nLocal IP: "); Serial.println(WiFi.localIP());
}
inline void fatal(const char *message) {
  Serial.print("FATAL: "); Serial.println(message);
  while (true) delay(1000);
}
