// Four-class global CNN evaluation (float32, ESP32-S3).
// We use the same held-out X_test as the DDSNN experiment.
// The installed model.h MUST export the trained four-class float32 model.
// A binary sigmoid header (one output) is not interchangeable with this model.
#include <Arduino.h>
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "model.h"
#include "X_test_data.h"
#include "true_labels.h"

namespace {
constexpr uint32_t kWindows = 606;
constexpr size_t kValuesPerWindow = 100 * 3;
constexpr size_t kClassCount = 4;
constexpr size_t kTensorArenaBytes = 60 * 1024;
tflite::MicroErrorReporter reporter;
tflite::AllOpsResolver resolver;
tflite::MicroInterpreter *interpreter = nullptr;
TfLiteTensor *inputTensor = nullptr;
TfLiteTensor *outputTensor = nullptr;
uint8_t *tensorArena = nullptr;
uint32_t confusion[4][4] = {};
uint32_t windowIndex = 0;
uint64_t totalInvokeUs = 0;
uint32_t fastestUs = UINT32_MAX, slowestUs = 0;
uint32_t runStartMs = 0;
}

void fatal(const char *message) {
  Serial.print("[ERROR] "); Serial.println(message);
  while (true) delay(1000);
}

void setup() {
  Serial.begin(115200);
  delay(500);

  const size_t inputCount = sizeof(X_test_data) / sizeof(X_test_data[0]);
  const size_t labelCount = sizeof(true_labels) / sizeof(true_labels[0]);
  if (inputCount != kWindows * kValuesPerWindow || labelCount != kWindows)
    fatal("Expected 606 X_test windows (300 floats each) and 606 labels");

  tensorArena = static_cast<uint8_t *>(ps_malloc(kTensorArenaBytes));
  if (!tensorArena) fatal("PSRAM tensor arena allocation failed: enable PSRAM");

  const tflite::Model *model = tflite::GetModel(model_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) fatal("TFLite model schema mismatch");
  static tflite::MicroInterpreter staticInterpreter(
      model, resolver, tensorArena, kTensorArenaBytes, &reporter);
  interpreter = &staticInterpreter;
  if (interpreter->AllocateTensors() != kTfLiteOk)
    fatal("AllocateTensors failed; check TFLM version and tensor arena");

  inputTensor = interpreter->input(0);
  outputTensor = interpreter->output(0);

  // Fail visibly if a binary / quantized model header was copied here.
  // Never read four values from a one-output model or claim its prediction
  // is a four-class result.
  if (inputTensor->type != kTfLiteFloat32 ||
      inputTensor->bytes != kValuesPerWindow * sizeof(float))
    fatal("model.h must have float32 input with 300 elements");
  if (outputTensor->type != kTfLiteFloat32 ||
      outputTensor->bytes != kClassCount * sizeof(float))
    fatal("model.h must be a FOUR-CLASS float32 model (4 outputs)");

  Serial.println("Four-class global float32 CNN X_test evaluation");
  Serial.printf("Windows=%lu, inputs/window=%u, classes=%u\n",
    (unsigned long)kWindows, (unsigned)kValuesPerWindow, (unsigned)kClassCount);
  runStartMs = millis();
}

void loop() {
  if (windowIndex >= kWindows) {
    uint32_t correct = 0;
    Serial.println("\nConfusion matrix (rows=true, columns=predicted):");
    Serial.println("true\\pred,0,1,2,3");
    for (uint32_t actual = 0; actual < kClassCount; ++actual) {
      correct += confusion[actual][actual];
      Serial.printf("%lu,%lu,%lu,%lu,%lu\n", (unsigned long)actual,
        (unsigned long)confusion[actual][0],
        (unsigned long)confusion[actual][1],
        (unsigned long)confusion[actual][2],
        (unsigned long)confusion[actual][3]);
    }
    Serial.printf("RESULT windows=%lu correct=%lu accuracy=%.4f%% mean_invoke_ms=%.3f min_invoke_ms=%.3f max_invoke_ms=%.3f wall_ms=%lu\n",
      (unsigned long)kWindows, (unsigned long)correct,
      100.0 * double(correct) / kWindows,
      double(totalInvokeUs) / (kWindows * 1000.0),
      double(fastestUs) / 1000.0, double(slowestUs) / 1000.0,
      (unsigned long)(millis() - runStartMs));
    while (true) delay(1000);
  }

  const size_t start = size_t(windowIndex) * kValuesPerWindow;
  memcpy(inputTensor->data.f, &X_test_data[start], kValuesPerWindow * sizeof(float));
  const uint32_t startUs = micros();
  if (interpreter->Invoke() != kTfLiteOk)
    fatal("TFLite inference failed");
  const uint32_t elapsedUs = micros() - startUs;
  totalInvokeUs += elapsedUs;
  if (elapsedUs < fastestUs) fastestUs = elapsedUs;
  if (elapsedUs > slowestUs) slowestUs = elapsedUs;

  const float *scores = outputTensor->data.f;
  uint32_t predicted = 0;
  for (uint32_t i = 1; i < kClassCount; ++i)
    if (scores[i] > scores[predicted]) predicted = i;

  const int actual = int(true_labels[windowIndex]);
  if (actual < 0 || actual >= int(kClassCount))
    fatal("Test label outside four-class range (0..3)");
  ++confusion[actual][predicted];

  Serial.printf("window=%lu actual=%d predicted=%lu invoke_us=%lu\n",
    (unsigned long)(windowIndex + 1), actual,
    (unsigned long)predicted, (unsigned long)elapsedUs);
  ++windowIndex;
}
