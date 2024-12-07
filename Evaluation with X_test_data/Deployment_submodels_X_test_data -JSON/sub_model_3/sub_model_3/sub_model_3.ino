#define CONFIG_ARDUINO_LOOP_STACK_SIZE 16384 // Increase stack size if needed

#include <WiFi.h>
#include <TensorFlowLite_ESP32.h>
#include <ArduinoJson.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "sub_model_3.h"  // Include Sub_model 3 tflite model file
#include "true_labels.h"  // Include the header file containing true labels

const char* ssid = "UI";
const char* password = "99212311";
WiFiServer server(12346);  // Port for MCU2 communication

const size_t JSON_BUFFER_SIZE = 32 * 1024;  // Adjust buffer size for large JSON payloads
const size_t JSON_CAPACITY = JSON_OBJECT_SIZE(3) + JSON_ARRAY_SIZE(736);

namespace {
  constexpr int tensor_arena_size = 32768; // Adjust as needed
  uint8_t tensor_arena[tensor_arena_size];
  tflite::MicroErrorReporter micro_error_reporter;
  tflite::ErrorReporter* error_reporter = &micro_error_reporter;
  tflite::MicroInterpreter* interpreter = nullptr;
  TfLiteTensor* model_input = nullptr;

  // Variables to track performance metrics
  int tp = 0;  // True Positives
  int fp = 0;  // False Positives
  int tn = 0;  // True Negatives
  int fn = 0;  // False Negatives
  int processed_chunks = 0; // Tracks the number of processed chunks
  const int total_chunks = 606; // Total number of chunks to process
}

void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  Serial.println("Connected to WiFi");

  server.begin();

  const tflite::Model* model = tflite::GetModel(sub_model_3_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) {
    error_reporter->Report("Model schema version mismatch");
    return;
  }

  static tflite::AllOpsResolver resolver;
  static tflite::MicroInterpreter static_interpreter(model, resolver, tensor_arena, tensor_arena_size, error_reporter);
  interpreter = &static_interpreter;

  if (interpreter->AllocateTensors() != kTfLiteOk) {
    error_reporter->Report("AllocateTensors() failed");
    return;
  }
  model_input = interpreter->input(0);
}

void loop() {
  if (processed_chunks >= total_chunks) {
    // Calculate accuracy and print performance metrics
    int total_predictions = tp + fp + tn + fn;
    float accuracy = (float)(tp + tn) / total_predictions;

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

    while (true);  // Stop the loop after processing all chunks
  }

  WiFiClient client = server.available();

  if (client) {
    char* jsonBuffer = (char*)ps_malloc(JSON_BUFFER_SIZE);
    int bytesRead = client.readBytesUntil('\n', jsonBuffer, JSON_BUFFER_SIZE - 1);
    jsonBuffer[bytesRead] = '\0';

    StaticJsonDocument<JSON_CAPACITY> jsonDoc;
    deserializeJson(jsonDoc, jsonBuffer);

    int chunk_id = jsonDoc["chunk_id"];
    JsonArray jsonData = jsonDoc["d"];

    float* input = (float*)ps_malloc(736 * sizeof(float));
    for (int i = 0; i < jsonData.size(); i++) {
      input[i] = jsonData[i];
    }

    float* model_input_data = interpreter->input(0)->data.f;
    for (int i = 0; i < 736; i++) {
      model_input_data[i] = input[i];
    }

    if (interpreter->Invoke() != kTfLiteOk) {
      Serial.println("Error during inference");
      free(jsonBuffer);
      free(input);
      return;
    }

    float* model_output = interpreter->output(0)->data.f;

    // Debug: Print final output
    Serial.print("Chunk ID: ");
    Serial.println(chunk_id);
    Serial.print("Final Output sub_model_3: ");
    Serial.println(model_output[0]);
    

    // Compare prediction with true label
    if (chunk_id <= total_chunks) { // Ensure chunk_id is within bounds
      float true_label = true_labels[chunk_id - 1]; // Chunk IDs start from 1

      // Determine if the model predicted anomaly or no anomaly
      bool predicted_anomaly = model_output[0] > 0.5;
      bool actual_anomaly = true_label == 1.0;

      // Update performance metrics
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

    // Increment processed chunk counter
    processed_chunks++;

    free(jsonBuffer);
    free(input);
  }
}
