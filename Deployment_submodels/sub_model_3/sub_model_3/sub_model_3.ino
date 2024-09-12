#include <WiFi.h>
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "sub_model_3.h"  // Include Sub_model 3 tflite model file

const char* ssid = "UI";
const char* password = "99212311";
WiFiServer server(12346);  // Port number

namespace {
  tflite::MicroErrorReporter micro_error_reporter;
  tflite::ErrorReporter* error_reporter = &micro_error_reporter;
  const tflite::Model* model = nullptr;
  tflite::MicroInterpreter* interpreter = nullptr;
  TfLiteTensor* model_input = nullptr;

  constexpr int tensor_arena_size = 30 * 1024;
  uint8_t tensor_arena[tensor_arena_size];

  float sub_model_2_output[736];  // Flattened output from Sub_model 2
}

void setup() {
  Serial.begin(115200);

  // Initialize Wi-Fi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  Serial.println("Connected to WiFi");

  server.begin();  // Start the server to listen for MCU2

  // Initialize the model
  model = tflite::GetModel(sub_model_3_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) {
    error_reporter->Report("Model schema version %d not supported, expected %d", model->version(), TFLITE_SCHEMA_VERSION);
    return;
  }

  // Set up the TFLite interpreter
  static tflite::AllOpsResolver resolver;
  static tflite::MicroInterpreter static_interpreter(
      model, resolver, tensor_arena, tensor_arena_size, error_reporter);
  interpreter = &static_interpreter;

  TfLiteStatus allocate_status = interpreter->AllocateTensors();
  if (allocate_status != kTfLiteOk) {
    error_reporter->Report("AllocateTensors() failed");
    return;
  }

  model_input = interpreter->input(0);
}

void loop() {
  WiFiClient client = server.available();
  if (client) {
    int bytesRead = client.read((uint8_t*)sub_model_2_output, sizeof(sub_model_2_output));
    if (bytesRead > 0) {
      float* input = interpreter->input(0)->data.f;
      for (int i = 0; i < 736; i++) {
        input[i] = sub_model_2_output[i];
      }

      if (interpreter->Invoke() != kTfLiteOk) {
        Serial.println("Error during inference");
        return;
      }

      // Get the final prediction
      float* final_output = interpreter->output(0)->data.f;
      Serial.print("Final Output: ");
      Serial.println(final_output[0]);

      // Binary classification: Anomaly or not
      if (final_output[0] > 0.5) {
        Serial.println("Anomaly detected!");
      } else {
        Serial.println("No anomaly detected.");
      }
    }
    client.stop();
  }
}
