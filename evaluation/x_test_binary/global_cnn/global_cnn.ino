// Reference float32 CNN, same 606 held-out windows as DDSNN.
// Deliberately no per-window delay: avoids artificial latency inflation.
#include <Arduino.h>
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "model.h"
#include "X_test_data.h"
#include "true_labels.h"
static_assert(sizeof(float) == 4, "Requires float32");
constexpr uint32_t kWindows = 606;
constexpr size_t kInputFloats = 300;
constexpr size_t kArenaSize = 60 * 1024;
tflite::MicroErrorReporter reporter;
tflite::AllOpsResolver resolver;
tflite::MicroInterpreter *interpreter = nullptr;
uint8_t *arena = nullptr;
uint32_t chunk = 0, tp = 0, tn = 0, fp = 0, fn = 0;
uint64_t totalUs = 0;
uint32_t minUs = UINT32_MAX, maxUs = 0, startedRun = 0;
void stopOnError(const char *msg) { Serial.println(msg); while (true) delay(1000); }
void setup() {
  Serial.begin(115200); delay(1000);
  if (sizeof(X_test_data)/sizeof(float) != kWindows*kInputFloats ||
      sizeof(true_labels)/sizeof(true_labels[0]) != kWindows)
    stopOnError("Incorrect X_test data or labels length");
  arena = static_cast<uint8_t *>(ps_malloc(kArenaSize));
  if (!arena) stopOnError("PSRAM allocation failed; enable PSRAM on your board");
  const tflite::Model *model = tflite::GetModel(model_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) stopOnError("TFLM schema mismatch");
  static tflite::MicroInterpreter instance(model, resolver, arena, kArenaSize, &reporter);
  interpreter = &instance;
  if (interpreter->AllocateTensors() != kTfLiteOk) stopOnError("AllocateTensors failed");
  if (interpreter->input(0)->type != kTfLiteFloat32 ||
      interpreter->input(0)->bytes != kInputFloats * sizeof(float) ||
      interpreter->output(0)->type != kTfLiteFloat32 ||
      interpreter->output(0)->bytes != sizeof(float))
    stopOnError("Model tensor shape/type mismatch");
  startedRun = micros();
}
void loop() {
  if (chunk == kWindows) {
    Serial.printf("RESULT n=%lu tp=%lu tn=%lu fp=%lu fn=%lu accuracy=%.6f mean_invoke_us=%.2f min_us=%lu max_us=%lu wall_ms=%lu\n",
      (unsigned long)chunk, (unsigned long)tp, (unsigned long)tn,
      (unsigned long)fp, (unsigned long)fn,
      double(tp + tn) / chunk, double(totalUs) / chunk,
      (unsigned long)minUs, (unsigned long)maxUs,
      (unsigned long)((micros() - startedRun)/1000));
    while (true) delay(1000);
  }
  memcpy(interpreter->input(0)->data.f, &X_test_data[chunk*kInputFloats],
         kInputFloats*sizeof(float));
  const uint32_t started = micros();
  if (interpreter->Invoke() != kTfLiteOk) stopOnError("Invoke failed");
  const uint32_t us = micros()-started;
  totalUs += us;
  if (us < minUs) minUs=us;
  if (us > maxUs) maxUs=us;
  float probability = interpreter->output(0)->data.f[0];
  bool predicted=probability>0.5f, actual=true_labels[chunk]==1;
  if(predicted) { if(actual) ++tp; else ++fp; }
  else { if(actual) ++fn; else ++tn; }
  Serial.printf("chunk=%lu probability=%.6f truth=%d invoke_us=%lu\n",
     (unsigned long)(chunk+1),probability,int(actual),(unsigned long)us);
  ++chunk;
}
