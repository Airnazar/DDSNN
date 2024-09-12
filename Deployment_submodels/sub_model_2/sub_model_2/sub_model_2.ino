#include <WiFi.h>
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "sub_model_2.h"  // Include Submodel 2 tflite model file

const char* ssid = "UI";
const char* password = "99212311";
WiFiServer server(12345);  // Port number

const char* MCU3_IP = "192.168.1.8"; // Insert MCU3 IP
const int MCU3_PORT = 12346;

namespace {
  tflite::MicroErrorReporter micro_error_reporter;
  tflite::ErrorReporter* error_reporter = &micro_error_reporter;
  const tflite::Model* model = nullptr;
  tflite::MicroInterpreter* interpreter = nullptr;
  TfLiteTensor* model_input = nullptr;

  constexpr int tensor_arena_size = 50 * 1024;
  uint8_t tensor_arena[tensor_arena_size];

  float sub_model_1_output[48 * 64];  // Output of Submodel 1, which is input to Submodel 2
}

void sendToMCU3(float* data, int dataSize) {
  WiFiClient client;
  if (client.connect(MCU3_IP, MCU3_PORT)) {
    client.write((uint8_t*)data, dataSize * sizeof(float));
    client.stop();
  } else {
    Serial.println("Failed to connect to MCU3");
  }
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

  server.begin();  // Start the server to listen for MCU1

  // Initialize the model
  model = tflite::GetModel(sub_model_2_tflite);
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
    int bytesRead = client.read((uint8_t*)sub_model_1_output, sizeof(sub_model_1_output));
    if (bytesRead > 0) {
      // Run inference on Submodel 2
      float* input = interpreter->input(0)->data.f;
      for (int i = 0; i < 48 * 64; i++) {
        input[i] = sub_model_1_output[i];
      }

      if (interpreter->Invoke() != kTfLiteOk) {
        Serial.println("Error during inference");
        return;
      }

      // Send output to MCU3
      float* sub_model_2_output = interpreter->output(0)->data.f;
      sendToMCU3(sub_model_2_output, 736);  // Forward output (flattened size)
    }
    client.stop();
  }
}

