#define CONFIG_ARDUINO_LOOP_STACK_SIZE 16384 // Increase stack size to 16 KB

#include <WiFi.h>
#include <TensorFlowLite_ESP32.h>
#include <ArduinoJson.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "sub_model_2.h" // Include Sub_model 2 tflite model file

const char* ssid = "UI";
const char* password = "99212311";
WiFiServer server(12345);  // Port for MCU1 communication
const char* MCU3_IP = "192.168.1.11"; // MCU3 IP
const int MCU3_PORT = 12346;

const size_t JSON_CAPACITY = JSON_OBJECT_SIZE(3) + JSON_ARRAY_SIZE(48 * 64);
const size_t JSON_BUFFER_SIZE = 32768; // 32 KB

namespace {
  constexpr int tensor_arena_size = 60 * 1024; // Adjust as needed
  uint8_t* tensor_arena = nullptr; // Use pointer for PSRAM allocation
  tflite::MicroErrorReporter micro_error_reporter;
  tflite::ErrorReporter* error_reporter = &micro_error_reporter;
  tflite::MicroInterpreter* interpreter = nullptr;
  TfLiteTensor* model_input = nullptr;
}

void sendToMCU3(float* data, int dataSize, int chunkID, int sequence) {
  StaticJsonDocument<JSON_CAPACITY> jsonDoc;
  char* jsonBuffer = (char*)ps_malloc(JSON_BUFFER_SIZE);

  if (!jsonBuffer) {
    Serial.println("Failed to allocate memory for jsonBuffer");
    return;
  }

  // Populate JSON
  jsonDoc["chunk_id"] = chunkID; // Use chunk ID for identification
  jsonDoc["p"] = 1;             // Position index for sub_model_2
  JsonArray jsonData = jsonDoc.createNestedArray("d");
  for (int i = 0; i < dataSize; i++) {
    jsonData.add(data[i]);
  }

  // Debug: Print all output data
  Serial.print("Chunk ID: ");
  Serial.println(chunkID);
  Serial.print("Data Sent to MCU3: [");
  for (int i = 0; i < dataSize; i++) {
    Serial.print(data[i], 6);
    if (i != dataSize - 1) Serial.print(", ");
  }
  Serial.println("]");

  // Serialize JSON to the buffer
  size_t bytesWritten = serializeJson(jsonDoc, jsonBuffer, JSON_BUFFER_SIZE);
  Serial.print("Serialized JSON size: ");
  Serial.println(bytesWritten);

  if (bytesWritten == 0) {
    Serial.println("JSON serialization failed");
    free(jsonBuffer);
    return;
  }

  WiFiClient client; // Declare client locally
  if (client.connect(MCU3_IP, MCU3_PORT)) {
    client.write(jsonBuffer, bytesWritten);
    client.stop();
    Serial.println("Data sent to MCU3");
  } else {
    Serial.println("Failed to connect to MCU3");
  }

  free(jsonBuffer); // Free allocated buffer memory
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

  // Allocate tensor arena in PSRAM
  tensor_arena = (uint8_t*)ps_malloc(tensor_arena_size);
  if (!tensor_arena) {
    Serial.println("Failed to allocate tensor arena in PSRAM");
    while (true);
  }

  // Initialize TensorFlow Lite
  const tflite::Model* model = tflite::GetModel(sub_model_2_tflite);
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
  WiFiClient client = server.available();

  if (client) {
    char* jsonBuffer = (char*)ps_malloc(JSON_BUFFER_SIZE);
    int bytesRead = client.readBytesUntil('\n', jsonBuffer, JSON_BUFFER_SIZE - 1);
    jsonBuffer[bytesRead] = '\0';

    StaticJsonDocument<JSON_CAPACITY> jsonDoc;
    deserializeJson(jsonDoc, jsonBuffer);

    int chunk_id = jsonDoc["chunk_id"];
    JsonArray jsonData = jsonDoc["d"];

    float* input = (float*)ps_malloc(48 * 64 * sizeof(float));
    for (int i = 0; i < jsonData.size(); i++) {
      input[i] = jsonData[i];
    }

    float* model_input_data = interpreter->input(0)->data.f;
    for (int i = 0; i < 48 * 64; i++) {
      model_input_data[i] = input[i];
    }

    if (interpreter->Invoke() != kTfLiteOk) {
      Serial.println("Error during inference");
      free(jsonBuffer);
      free(input);
      return;
    }

    float* model_output = interpreter->output(0)->data.f;

    // Debug: Print all model output values
    Serial.print("Processed Output from sub_model_2: [");
    for (int i = 0; i < 736; i++) {
      Serial.print(model_output[i], 6); // Print with high precision
      if (i != 735) Serial.print(", ");
    }
    Serial.println("]");

    sendToMCU3(model_output, 736, chunk_id, 1);

    free(jsonBuffer);
    free(input); {

    
  }
}
}
