#include <WiFi.h>
#include <TensorFlowLite_ESP32.h>
#include <ArduinoJson.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "model.h"  // Include Sub_model 1 tflite model file
#include "X_test_data.h"  // X_test_data header file

#define SAMPLE_RATE 100
#define NUM_AXES 3 // x, y, z
#define NUM_SAMPLES (SAMPLE_RATE) // 100 samples per second
#define CHUNK_SIZE (NUM_SAMPLES * NUM_AXES) // 300 values per chunk
#define TOTAL_TEST_VALUES 181800 // Total number of values in X_test_data (606 chunks * 300 values)

const char* ssid = "UI";
const char* password = "99212311";
WiFiClient client;
const char* MCU2_IP = "192.168.1.12";
const int MCU2_PORT = 12345;

const int packet_send_delay = 1500; // Delay (in milliseconds) between packets

// JSON settings
const size_t JSON_CAPACITY = JSON_OBJECT_SIZE(3) + JSON_ARRAY_SIZE(48 * 64);
const size_t JSON_BUFFER_SIZE = 32768; // 32 KB

// TensorFlow Lite variables
namespace {
  constexpr int tensor_arena_size = 60 * 1024;
  uint8_t tensor_arena[tensor_arena_size];
  tflite::MicroErrorReporter micro_error_reporter;
  tflite::ErrorReporter* error_reporter = &micro_error_reporter;
  tflite::MicroInterpreter* interpreter = nullptr;
  TfLiteTensor* model_input = nullptr;

  int current_sample_index = 0;  // Tracks the current position in X_test_data
  int sample_sequence = 0;      // Tracks the sequence of the sample
}

void sendToMCU2(float* data, int dataSize, int chunkID, int sequence) {
  StaticJsonDocument<JSON_CAPACITY> jsonDoc;
  char* jsonBuffer = (char*)ps_malloc(JSON_BUFFER_SIZE); // Allocate buffer for JSON

  if (!jsonBuffer) {
    Serial.println("Failed to allocate memory for jsonBuffer");
    return;
  }

  // Populate JSON
  jsonDoc["chunk_id"] = chunkID; // Use chunk ID for identification
  jsonDoc["p"] = 0;             // Position index for sub_model_1
  JsonArray jsonData = jsonDoc.createNestedArray("d"); // Data array
  for (int i = 0; i < dataSize; i++) {
    jsonData.add(data[i]);
  }

  // Debug: Print serialized JSON
  Serial.print("Serialized JSON: ");
  serializeJson(jsonDoc, Serial);
  Serial.println();

  // Serialize JSON to the buffer
  size_t bytesWritten = serializeJson(jsonDoc, jsonBuffer, JSON_BUFFER_SIZE);
  if (bytesWritten == 0) {
    Serial.println("JSON serialization failed");
    free(jsonBuffer);
    return;
  }

  // Send JSON data to MCU2
  if (client.connect(MCU2_IP, MCU2_PORT)) {
    client.write(jsonBuffer, bytesWritten); // Send serialized JSON
    client.stop();
    Serial.println("Data sent to MCU2");
  } else {
    Serial.println("Failed to connect to MCU2");
  }

  free(jsonBuffer); // Free memory
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  Serial.println("Connected to WiFi");

  // Initialize TensorFlow Lite
  const tflite::Model* model = tflite::GetModel(model_tflite);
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
  // Ensure we haven't gone beyond the available test data
  if (current_sample_index >= TOTAL_TEST_VALUES) {
    Serial.println("All chunks processed. Stopping execution.");
    while (true); // Stop execution after processing all chunks
  }

  // Feed the next batch of 300 values (100 samples) from X_test_data to the model
  float* input = interpreter->input(0)->data.f;

  // Check that we have enough values left to process
  int values_left = TOTAL_TEST_VALUES - current_sample_index;
  int batch_size = (values_left >= CHUNK_SIZE) ? CHUNK_SIZE : values_left;

  // Copy the next set of values
  for (int i = 0; i < batch_size; i++) {
    input[i] = X_test_data[current_sample_index + i];
  }

  // Update the current sample index
  current_sample_index += batch_size;

  // Run inference
  if (interpreter->Invoke() != kTfLiteOk) {
    Serial.println("Error during inference");
    return;
  }

  // Get the model's output
  float* model_output = interpreter->output(0)->data.f;

  // Send processed output as JSON
  sendToMCU2(model_output, 48 * 64, current_sample_index / CHUNK_SIZE, ++sample_sequence);

  // Add delay for synchronization
  delay(packet_send_delay);
}
