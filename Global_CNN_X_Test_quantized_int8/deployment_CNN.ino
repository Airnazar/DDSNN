#include <TensorFlowLite_ESP32.h>
#include "esp_heap_caps.h"  // For detailed SRAM info
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "model.h" 

#include "X_test_data.h"  // Test data remains in Flash (flattened)
#include "true_labels.h"   // True labels in Flash (each value 0,1,2,3)

#define NUM_SAMPLES 100          // Each sample file has 100 readings
#define NUM_FEATURES 3           // with 3 features (X, Y, Z)
#define CHUNK_SIZE (NUM_SAMPLES * NUM_FEATURES)  // 300 values per test sample
#define TOTAL_TEST_VALUES 181800 // Total values in X_test_data (606 samples * 300)
#define TOTAL_LABELS 606         // Total number of test samples

// Global confusion matrix for 4 classes: rows=true label, columns=predicted label
int confusionMatrix[4][4] = { {0, 0, 0, 0},
                              {0, 0, 0, 0},
                              {0, 0, 0, 0},
                              {0, 0, 0, 0} };

namespace {
  tflite::MicroErrorReporter micro_error_reporter;
  tflite::ErrorReporter* error_reporter = &micro_error_reporter;
  const tflite::Model* model = nullptr;
  tflite::MicroInterpreter* interpreter = nullptr;
  TfLiteTensor* model_input = nullptr;
  TfLiteTensor* model_output = nullptr;

  constexpr int tensor_arena_size = 60 * 1024;
  static uint8_t tensor_arena[tensor_arena_size];

  int current_sample_index = 0;
  int correctPredictions = 0;
}

void printConfusionMatrix() {
  Serial.println("\n=== Confusion Matrix ===");
  Serial.println("True\\Pred\t0\t1\t2\t3");
  for (int i = 0; i < 4; i++) {
    Serial.print("Class ");
    Serial.print(i);
    Serial.print(":\t");
    for (int j = 0; j < 4; j++) {
      Serial.print(confusionMatrix[i][j]);
      Serial.print("\t");
    }
    Serial.println();
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n[INFO] Setup starting...");
  Serial.print("[MEM] Free heap before AllocateTensors: ");
  Serial.println(ESP.getFreeHeap());
  Serial.print("[MEM] Free internal DRAM: ");
  Serial.println(heap_caps_get_free_size(MALLOC_CAP_INTERNAL));

  // Load the quantized model (model_tflite is defined in your model header)
  model = tflite::GetModel(model_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) {
    error_reporter->Report("Model schema mismatch");
    return;
  }

  static tflite::AllOpsResolver resolver;
  static tflite::MicroInterpreter static_interpreter(
      model, resolver, tensor_arena, tensor_arena_size, error_reporter);
  interpreter = &static_interpreter;

  TfLiteStatus status = interpreter->AllocateTensors();
  if (status != kTfLiteOk) {
    Serial.println("[ERROR] AllocateTensors() failed");
    while (true);
  }

  model_input = interpreter->input(0);
  model_output = interpreter->output(0);

  Serial.println("[INFO] AllocateTensors() successful.");
  Serial.print("[MEM] Free heap after AllocateTensors: ");
  Serial.println(ESP.getFreeHeap());
  Serial.print("[MEM] Free internal DRAM: ");
  Serial.println(heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
}

void loop() {
  // Process all test samples
  if (current_sample_index >= TOTAL_TEST_VALUES) {
    // Calculate overall accuracy from the confusion matrix diagonal
    int totalSamples = TOTAL_LABELS;
    int sumDiagonal = confusionMatrix[0][0] + confusionMatrix[1][1] +
                      confusionMatrix[2][2] + confusionMatrix[3][3];
    float accuracy = (float)sumDiagonal / totalSamples;
    
    Serial.println("\n=== Inference Finished ===");
    Serial.print("Overall Accuracy: ");
    Serial.print(accuracy * 100, 2);
    Serial.println("%");
    
    // Print the confusion matrix
    printConfusionMatrix();
    
    while (true);  // Halt execution
  }

  // Process one sample (300 values) at a time
  if (model_input->type == kTfLiteFloat32) {
    float* input = model_input->data.f;
    for (int i = 0; i < CHUNK_SIZE; i++) {
      input[i] = X_test_data[current_sample_index + i];
    }
  } else if (model_input->type == kTfLiteInt8) {
    int8_t* input = model_input->data.int8;
    float scale = model_input->params.scale;
    int zero_point = model_input->params.zero_point;
    for (int i = 0; i < CHUNK_SIZE; i++) {
      float val = X_test_data[current_sample_index + i];
      int quantized = (int)(val / scale + 0.5f) + zero_point;
      if (quantized < -128) quantized = -128;
      if (quantized > 127) quantized = 127;
      input[i] = (int8_t)quantized;
    }
  } else {
    Serial.println("[ERROR] Unsupported input tensor type.");
    while (true);
  }

  // Calculate current sample index (each sample is CHUNK_SIZE values)
  int current_sample = current_sample_index / CHUNK_SIZE;
  current_sample_index += CHUNK_SIZE;

  if (interpreter->Invoke() != kTfLiteOk) {
    Serial.println("[ERROR] Inference failed");
    return;
  }

  // Process the model output (4-class output)
  int predicted_class = 0;
  if (model_output->type == kTfLiteFloat32) {
    float* output = model_output->data.f;
    float maxVal = output[0];
    for (int i = 1; i < 4; i++) {
      if (output[i] > maxVal) {
        maxVal = output[i];
        predicted_class = i;
      }
    }
    Serial.print("Output probabilities: ");
    for (int i = 0; i < 4; i++) {
      Serial.print(output[i], 4);
      Serial.print(" ");
    }
    Serial.println();
  } else if (model_output->type == kTfLiteInt8) {
    int8_t* out_int8 = model_output->data.int8;
    float out_scale = model_output->params.scale;
    int out_zero_point = model_output->params.zero_point;
    float dequant[4];
    dequant[0] = ((float)out_int8[0] - out_zero_point) * out_scale;
    predicted_class = 0;
    float maxVal = dequant[0];
    for (int i = 1; i < 4; i++) {
      dequant[i] = ((float)out_int8[i] - out_zero_point) * out_scale;
      if (dequant[i] > maxVal) {
        maxVal = dequant[i];
        predicted_class = i;
      }
    }
    Serial.print("Output probabilities: ");
    for (int i = 0; i < 4; i++) {
      Serial.print(dequant[i], 4);
      Serial.print(" ");
    }
    Serial.println();
  } else {
    Serial.println("[ERROR] Unsupported output tensor type.");
    while (true);
  }

  // Get true label for the current sample.
  // true_labels is assumed to be in Flash and holds values (0,1,2,3) as float, so cast it to int.
  int true_label = (int)true_labels[current_sample];
  Serial.print("Predicted class: ");
  Serial.print(predicted_class);
  Serial.print(" | True label: ");
  Serial.println(true_label);

  // Update confusion matrix: row = true label, column = predicted label.
  if (true_label >= 0 && true_label < 4 && predicted_class >= 0 && predicted_class < 4) {
    confusionMatrix[true_label][predicted_class]++;
  } else {
    Serial.println("[ERROR] Label out of bounds.");
  }

  delay(1000);
}
