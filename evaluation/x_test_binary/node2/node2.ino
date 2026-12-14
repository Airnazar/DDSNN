// DDSNN Node 2: receive float32 f1 activations, run f2, forward to Node 3.
// Stop-and-wait mode for reproducible accuracy and per-window timing.
#include <Arduino.h>
#include <WiFi.h>
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "protocol.h"
#include "config.h"
#include "sub_model_2.h"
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
  connectWifi(WIFI_SSID, WIFI_PASSWORD);
  server.begin();
  const tflite::Model *model = tflite::GetModel(sub_model_2_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) fatal("TFLM schema mismatch");
  static tflite::MicroInterpreter instance(model, resolver, arena, kArenaBytes, &reporter);
  interpreter = &instance;
  if (interpreter->AllocateTensors() != kTfLiteOk) fatal("Node2 AllocateTensors failed");
  if (interpreter->input(0)->type != kTfLiteFloat32 ||
      interpreter->input(0)->bytes != kNode1Floats * sizeof(float) ||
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
      !readExact(upstream, interpreter->input(0)->data.f, kNode1Floats * sizeof(float))) {
    Serial.println("Node2 malformed/incomplete packet or unexpected chunk");
    upstream.stop(); return;
  }
  const uint32_t started = micros();
  if (interpreter->Invoke() != kTfLiteOk) fatal("Node2 inference failed");
  WiFiClient downstream;
  downstream.setTimeout(kSocketTimeoutMs);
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
