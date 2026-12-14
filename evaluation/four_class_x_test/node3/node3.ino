// DDSNN Node 3: receive f2 activations, run f3, score X_test labels.
// Return prediction to Node2 -> Node1 for end-to-end round-trip measurement.
#include <Arduino.h>
#include <WiFi.h>
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "protocol.h"
#include "config.h"
#include "sub_model_3.h"
#include "true_labels.h"
namespace {
constexpr size_t kArenaBytes = 32 * 1024;
alignas(16) uint8_t arena[kArenaBytes];
WiFiServer server(NODE3_PORT);
tflite::MicroErrorReporter reporter;
tflite::AllOpsResolver resolver;
tflite::MicroInterpreter *interpreter = nullptr;
uint32_t expectedChunk = 1;
uint32_t confusion[4][4] = {};
uint64_t totalInferenceUs = 0;
}
void setup() {
  Serial.begin(115200); delay(1000);
  if (sizeof(true_labels) / sizeof(true_labels[0]) != kTestWindows)
    fatal("true_labels.h must contain 606 labels");
  connectWifi(WIFI_SSID, WIFI_PASSWORD);
  server.begin();
  const tflite::Model *model = tflite::GetModel(sub_model_3_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) fatal("TFLM schema mismatch");
  static tflite::MicroInterpreter instance(model, resolver, arena, kArenaBytes, &reporter);
  interpreter = &instance;
  if (interpreter->AllocateTensors() != kTfLiteOk) fatal("Node3 AllocateTensors failed");
  if (interpreter->input(0)->type != kTfLiteFloat32 ||
      interpreter->input(0)->bytes != kNode2Floats * sizeof(float) ||
      interpreter->output(0)->type != kTfLiteFloat32 ||
      interpreter->output(0)->bytes != 4 * sizeof(float))
    fatal("Node3 tensor shape mismatch");
}
void loop() {
  if (expectedChunk > kTestWindows) { delay(1000); return; }
  WiFiClient upstream = server.available();
  if (!upstream) return;
  upstream.setTimeout(kSocketTimeoutMs);
  uint32_t chunk, partition;
  if (!readFrameHeader(upstream, chunk, partition) ||
      chunk != expectedChunk || partition != 1 ||
      !readExact(upstream, interpreter->input(0)->data.f, kNode2Floats * sizeof(float))) {
    Serial.println("Node3 malformed/incomplete packet or unexpected chunk");
    upstream.stop(); return;
  }
  const uint32_t started = micros();
  if (interpreter->Invoke() != kTfLiteOk) fatal("Node3 inference failed");
  totalInferenceUs += micros() - started;
  float *scores = interpreter->output(0)->data.f;
  uint32_t predicted = 0;
  for (uint32_t i = 1; i < 4; ++i) if (scores[i] > scores[predicted]) predicted = i;
  const int truth = true_labels[chunk - 1];
  if (truth < 0 || truth > 3) fatal("Four-class label out of range");
  ++confusion[truth][predicted];
  // The existing 8-byte acknowledgement carries the predicted class as float.
  if (!sendPrediction(upstream, chunk, float(predicted))) fatal("Node3 reply failed");
  upstream.stop();
  Serial.printf("chunk=%lu predicted=%lu truth=%d\\n", (unsigned long)chunk, (unsigned long)predicted, truth);
  ++expectedChunk;
  if (expectedChunk > kTestWindows) {
    uint32_t correct = 0;
    for (int i = 0; i < 4; ++i) correct += confusion[i][i];
    Serial.printf("RESULT windows=%lu correct=%lu accuracy=%.6f mean_node3_invoke_us=%.2f\\n",
      (unsigned long)kTestWindows, (unsigned long)correct, double(correct)/kTestWindows,
      double(totalInferenceUs)/kTestWindows);
    Serial.println("Confusion matrix (rows=true, columns=predicted):");
    for (int i=0;i<4;i++) Serial.printf("%lu,%lu,%lu,%lu\\n", (unsigned long)confusion[i][0],(unsigned long)confusion[i][1],(unsigned long)confusion[i][2],(unsigned long)confusion[i][3]);
  }
}
