// DDSNN Node 1: identical held-out X_test windows -> f1 -> binary TCP.
// The latency printed here includes f1, both downstream inference stages,
// TCP transfers and the return acknowledgement. One sample in flight.
#include <Arduino.h>
#include <WiFi.h>
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "sub_model_1.h"           // original f1 flatbuffer from uploaded experiment
#include "X_test_data.h"     // identical held-out windows used for baseline


// ===== Wi-Fi and MCU network configuration — EDIT THESE VALUES =====
const char* ssid = "";                 // Replace with your Wi-Fi SSID
const char* password = "";             // Replace with your Wi-Fi password
const char* NODE2_IP = "";             // Replace with Node 2 IP address
const uint16_t NODE2_PORT = 12345;    // Replace if using a different Node 2 port
// =====================================================================

// Binary TCP transport used by the three DDSNN nodes (inline, no extra header).
static_assert(sizeof(uint32_t) == 4, "ESP32 uint32_t must be 4 bytes");
static_assert(sizeof(float) == 4, "ESP32 float must be 4 bytes");
constexpr uint32_t kTestWindows = 606;
constexpr size_t kInputFloats = 300;
constexpr size_t kNode1Floats = 3072;
constexpr size_t kNode2Floats = 736;
constexpr uint32_t kSocketTimeoutMs = 10000;
bool writeExact(WiFiClient &c, const void *data, size_t count) {
  const uint8_t *p = static_cast<const uint8_t *>(data);
  const uint32_t started = millis();
  while (count) {
    if (!c.connected()) return false;
    const size_t n = c.write(p, count);
    if (n) { p += n; count -= n; }
    else if (millis() - started > kSocketTimeoutMs) return false;
    else delay(1);
  }
  return true;
}
bool readExact(WiFiClient &c, void *data, size_t count) {
  uint8_t *p = static_cast<uint8_t *>(data);
  const uint32_t started = millis();
  while (count) {
    const int available = c.available();
    if (available > 0) {
      const size_t desired = (size_t(available) < count) ? size_t(available) : count;
      const int n = c.read(p, desired);
      if (n > 0) { p += n; count -= n; continue; }
    }
    if (!c.connected()) return false;
    if (millis() - started > kSocketTimeoutMs) return false;
    delay(1);
  }
  return true;
}
bool sendActivations(WiFiClient &c, uint32_t chunk, uint32_t partition,
                     const float *data, size_t count) {
  return writeExact(c, &chunk, 4) && writeExact(c, &partition, 4) &&
         writeExact(c, data, count * sizeof(float));
}
bool readFrameHeader(WiFiClient &c, uint32_t &chunk, uint32_t &partition) {
  return readExact(c, &chunk, 4) && readExact(c, &partition, 4);
}
bool sendPrediction(WiFiClient &c, uint32_t chunk, float predictedClass) {
  return writeExact(c, &chunk, 4) && writeExact(c, &predictedClass, 4);
}
bool readPrediction(WiFiClient &c, uint32_t &chunk, float &predictedClass) {
  return readExact(c, &chunk, 4) && readExact(c, &predictedClass, 4);
}
void connectWifi(const char *ssid, const char *password) {
  if (!ssid[0] || !password[0]) {
    Serial.println("Configure ssid and password at the top of this sketch.");
    while (true) delay(1000);
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.print("Wi-Fi connected, local IP: ");
  Serial.println(WiFi.localIP());
}
void fatal(const char *message) {
  Serial.print("FATAL: "); Serial.println(message);
  while (true) delay(1000);
}

namespace {
constexpr size_t kArenaBytes = 60 * 1024;
alignas(16) uint8_t arena[kArenaBytes];
tflite::MicroErrorReporter reporter;
tflite::AllOpsResolver resolver;
tflite::MicroInterpreter *interpreter = nullptr;
uint32_t nextChunk = 1;
uint64_t totalUs = 0;
uint32_t minUs = UINT32_MAX;
uint32_t maxUs = 0;
uint32_t runStart = 0;
}
void setup() {
  Serial.begin(115200);
  delay(1000);
  if (sizeof(X_test_data) / sizeof(X_test_data[0]) != kTestWindows * kInputFloats)
    fatal("X_test_data.h must contain exactly 606 x 300 float values");
  connectWifi(ssid, password);
  const tflite::Model *model = tflite::GetModel(sub_model_1_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) fatal("TFLM schema mismatch");
  static tflite::MicroInterpreter instance(model, resolver, arena, kArenaBytes, &reporter);
  interpreter = &instance;
  if (interpreter->AllocateTensors() != kTfLiteOk) fatal("Node1 AllocateTensors failed");
  if (interpreter->input(0)->type != kTfLiteFloat32 ||
      interpreter->input(0)->bytes != kInputFloats * sizeof(float) ||
      interpreter->output(0)->type != kTfLiteFloat32 ||
      interpreter->output(0)->bytes != 3072 * sizeof(float))
    fatal("Node1 TFLM input/output tensor shape mismatch");
  runStart = micros();
}
void loop() {
  if (nextChunk > kTestWindows) {
    Serial.printf("COMPLETE windows=%lu mean_round_trip_us=%.2f min_us=%lu max_us=%lu wall_ms=%lu\n",
      (unsigned long)kTestWindows, double(totalUs) / kTestWindows,
      (unsigned long)minUs, (unsigned long)maxUs,
      (unsigned long)((micros() - runStart) / 1000));
    while (true) delay(1000);
  }
  const uint32_t chunk = nextChunk;
  const uint32_t started = micros();
  memcpy(interpreter->input(0)->data.f,
         &X_test_data[(chunk - 1) * kInputFloats],
         kInputFloats * sizeof(float));
  if (interpreter->Invoke() != kTfLiteOk) fatal("Node1 inference failed");
  WiFiClient downstream;
  downstream.setTimeout(kSocketTimeoutMs);
  if (!NODE2_IP[0]) fatal("Set NODE2_IP at top of sketch");
  if (!downstream.connect(NODE2_IP, NODE2_PORT)) fatal("Cannot connect to Node2");
  if (!sendActivations(downstream, chunk, 0, interpreter->output(0)->data.f, 3072))
    fatal("Node1 transfer incomplete");
  uint32_t replyChunk = 0;
  float prediction = 0.0f;
  if (!readPrediction(downstream, replyChunk, prediction)) fatal("Missing final prediction");
  downstream.stop();
  if (replyChunk != chunk) fatal("Prediction chunk ID mismatch");
  const uint32_t us = micros() - started; // micros wrap handled by unsigned subtraction
  totalUs += us;
  if (us < minUs) minUs = us;
  if (us > maxUs) maxUs = us;
  Serial.printf("chunk=%lu predicted_class=%.0f e2e_round_trip_us=%lu\n",
                (unsigned long)chunk, prediction, (unsigned long)us);
  ++nextChunk;
}
