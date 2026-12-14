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
#include "protocol.h"
#include "config.h"          // copy config.h.example to config.h; never commit secrets
#include "model.h"           // original f1 flatbuffer from uploaded experiment
#include "X_test_data.h"     // identical held-out windows used for baseline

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
  connectWifi(WIFI_SSID, WIFI_PASSWORD);
  const tflite::Model *model = tflite::GetModel(model_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) fatal("TFLM schema mismatch");
  static tflite::MicroInterpreter instance(model, resolver, arena, kArenaBytes, &reporter);
  interpreter = &instance;
  if (interpreter->AllocateTensors() != kTfLiteOk) fatal("Node1 AllocateTensors failed");
  if (interpreter->input(0)->type != kTfLiteFloat32 ||
      interpreter->input(0)->bytes != kInputFloats * sizeof(float) ||
      interpreter->output(0)->type != kTfLiteFloat32 ||
      interpreter->output(0)->bytes != kNode1Floats * sizeof(float))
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
  if (!downstream.connect(NODE2_IP, NODE2_PORT)) fatal("Cannot connect to Node2");
  if (!sendActivations(downstream, chunk, 0, interpreter->output(0)->data.f, kNode1Floats))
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
  Serial.printf("chunk=%lu probability=%.6f e2e_round_trip_us=%lu\n",
                (unsigned long)chunk, prediction, (unsigned long)us);
  ++nextChunk;
}
