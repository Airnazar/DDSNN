// DDSNN Node 2: receive float32 f1 activations, run f2, forward to Node 3.
// Stop-and-wait mode for reproducible accuracy and per-window timing.
#include <Arduino.h>
#include <WiFi.h>
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "sub_model_2.h"

// ===== Wi-Fi and MCU network configuration — EDIT THESE VALUES =====
const char* ssid = "";                 // Replace with your Wi-Fi SSID
const char* password = "";             // Replace with your Wi-Fi password
const uint16_t NODE2_PORT = 12345;    // Node 1 -> Node 2 receiving port; edit as needed
const char* NODE3_IP = "";             // Replace with Node 3 IP address
const uint16_t NODE3_PORT = 12346;    // Replace if using a different Node 3 port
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
WiFiServer server(NODE2_PORT);
tflite::MicroErrorReporter reporter;
tflite::AllOpsResolver resolver;
tflite::MicroInterpreter *interpreter = nullptr;
uint32_t expectedChunk = 1;
}
void setup() {
  Serial.begin(115200); delay(1000);
  connectWifi(ssid, password);
  server.begin();
  const tflite::Model *model = tflite::GetModel(sub_model_2_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) fatal("TFLM schema mismatch");
  static tflite::MicroInterpreter instance(model, resolver, arena, kArenaBytes, &reporter);
  interpreter = &instance;
  if (interpreter->AllocateTensors() != kTfLiteOk) fatal("Node2 AllocateTensors failed");
  if (interpreter->input(0)->type != kTfLiteFloat32 ||
      interpreter->input(0)->bytes != 3072 * sizeof(float) ||
      interpreter->output(0)->type != kTfLiteFloat32 ||
      interpreter->output(0)->bytes != kNode2Floats * sizeof(float))
    fatal("Node2 tensor shape mismatch");
}
void loop() {
  if (expectedChunk > kTestWindows) { delay(1000); return; }
  WiFiClient upstream = server.available();
  if (!upstream) return;
  upstream.setTimeout(kSocketTimeoutMs);
  uint32_t chunk, partition;
  if (!readFrameHeader(upstream, chunk, partition) ||
      chunk != expectedChunk || partition != 0 ||
      !readExact(upstream, interpreter->input(0)->data.f, 3072 * sizeof(float))) {
    Serial.println("Node2 malformed/incomplete packet or unexpected chunk");
    upstream.stop(); return;
  }
  const uint32_t started = micros();
  if (interpreter->Invoke() != kTfLiteOk) fatal("Node2 inference failed");
  WiFiClient downstream;
  downstream.setTimeout(kSocketTimeoutMs);
  if (!NODE3_IP[0]) fatal("Set NODE3_IP at top of sketch");
  if (!downstream.connect(NODE3_IP, NODE3_PORT) ||
      !sendActivations(downstream, chunk, 1, interpreter->output(0)->data.f, kNode2Floats))
    fatal("Node2->Node3 failed");
  uint32_t replyChunk;
  float prediction;
  if (!readPrediction(downstream, replyChunk, prediction) || replyChunk != chunk)
    fatal("Node3 returned wrong/missing chunk");
  downstream.stop();
  if (!sendPrediction(upstream, chunk, prediction)) fatal("Node2->Node1 reply failed");
  upstream.stop();
  Serial.printf("chunk=%lu node2_and_downstream_us=%lu\n",
                (unsigned long)chunk, (unsigned long)(micros() - started));
  ++expectedChunk;
}
