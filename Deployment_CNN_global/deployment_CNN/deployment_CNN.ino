#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "model.h"  // Include the header file containing the model data

// Replace with your pre-collected X_test data
#include "X_test_data.h"  // This should contain the flattened test data
#include "true_labels.h"   // This should contain the true labels for the data

#define NUM_SAMPLES 100  // Number of samples (100) with 3 axes (X, Y, Z)
#define NUM_FEATURES 3   // X, Y, Z features
#define TOTAL_TEST_VALUES 181800  // Total number of values in X_test_data (60600 samples * 3 features)

// TensorFlow Lite model setup
namespace {
  tflite::MicroErrorReporter micro_error_reporter;
  tflite::ErrorReporter* error_reporter = &micro_error_reporter;
  const tflite::Model* model = nullptr;
  tflite::MicroInterpreter* interpreter = nullptr;
  TfLiteTensor* model_input = nullptr;

  constexpr int tensor_arena_size = 60 * 1024; // Increased tensor arena size to 60KB
  uint8_t* tensor_arena;  // Declare the tensor_arena as a pointer
  int input_length;

  // Current index to track batches of 100 samples
  int current_sample_index = 0;

  // Metrics for performance
  int tp = 0;  // True Positives
  int fp = 0;  // False Positives
  int tn = 0;  // True Negatives
  int fn = 0;  // False Negatives
}

void setup() {
  // Initialize serial communication
  Serial.begin(115200);

  // Allocate tensor arena in PSRAM
  tensor_arena = (uint8_t*)ps_malloc(tensor_arena_size);
  if (tensor_arena == nullptr) {
    Serial.println("Failed to allocate memory in PSRAM for tensor_arena");
    return;
  }

  // Initialize the model
  model = tflite::GetModel(model_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) {
    error_reporter->Report("Model schema version %d not supported, expected %d", model->version(), TFLITE_SCHEMA_VERSION);
    return;
  }

  // Set up the TFLite interpreter
  static tflite::AllOpsResolver resolver;
  static tflite::MicroInterpreter static_interpreter(
      model, resolver, tensor_arena, tensor_arena_size, error_reporter);
  interpreter = &static_interpreter;

  // Allocate memory for the model's tensors
  TfLiteStatus allocate_status = interpreter->AllocateTensors();
  if (allocate_status != kTfLiteOk) {
    error_reporter->Report("AllocateTensors() failed");
    return;
  }

  // Obtain pointer to the model's input tensor
  model_input = interpreter->input(0);
  input_length = model_input->bytes / sizeof(float);  // Input is float, not int8
}

void loop() {
  // Ensure we haven't gone beyond the available test data
  if (current_sample_index >= TOTAL_TEST_VALUES) {
    // Calculate accuracy
    int total_predictions = tp + fp + tn + fn;
    float accuracy = (float)(tp + tn) / total_predictions;

    // Print performance metrics
    Serial.println("Inference finished.");
    Serial.print("True Positives: ");
    Serial.println(tp);
    Serial.print("False Positives: ");
    Serial.println(fp);
    Serial.print("True Negatives: ");
    Serial.println(tn);
    Serial.print("False Negatives: ");
    Serial.println(fn);
    Serial.print("Accuracy: ");
    Serial.println(accuracy);

    // Stop after processing all samples
    while (1);  // Infinite loop to stop execution
  }

  // Feed the next batch of 100 samples (300 values) from X_test_data to the model
  float* input = interpreter->input(0)->data.f;

  // Check that we have enough values left to process 100 samples (300 values) at a time
  int values_left = TOTAL_TEST_VALUES - current_sample_index;
  int batch_size = (values_left >= NUM_SAMPLES * NUM_FEATURES) ? NUM_SAMPLES * NUM_FEATURES : values_left;

  // Copy the next set of values (NUM_SAMPLES * NUM_FEATURES or remaining values)
  for (int i = 0; i < batch_size; i++) {
    input[i] = X_test_data[current_sample_index + i];
  }

  // Ensure correct indexing for true labels
  int current_sample_in_test_data = current_sample_index / (NUM_SAMPLES * NUM_FEATURES);  // Calculate batch index

  // Only update sample index if there's enough data to process
  current_sample_index += batch_size;

  // Run inference
  if (interpreter->Invoke() != kTfLiteOk) {
    Serial.println("Error during inference");
    return;
  }

  // Get the output from the model (float output)
  float* output = interpreter->output(0)->data.f;

  // Compare model prediction with the true label, but ensure we are within bounds of the true_labels array
  if (current_sample_in_test_data < 606) {  // Ensure within bounds of true labels
    float true_label = true_labels[current_sample_in_test_data];

    // Print the output prediction and corresponding true label
    Serial.print("Output: ");
    Serial.print(output[0]);
    Serial.print(" | True Label: ");
    Serial.println(true_label);

    // Determine if the model predicted anomaly or no anomaly
    bool predicted_anomaly = output[0] > 0.5;
    bool actual_anomaly = true_label == 1.0;

    // Increment the appropriate counter based on the prediction and true label
    if (predicted_anomaly && actual_anomaly) {
      tp++;  // True Positive: model predicted anomaly and true label was anomaly
    } else if (predicted_anomaly && !actual_anomaly) {
      fp++;  // False Positive: model predicted anomaly but true label was normal
    } else if (!predicted_anomaly && !actual_anomaly) {
      tn++;  // True Negative: model predicted normal and true label was normal
    } else if (!predicted_anomaly && actual_anomaly) {
      fn++;  // False Negative: model predicted normal but true label was anomaly
    }
  }

  // Add a delay for readability
  delay(1000);
}
