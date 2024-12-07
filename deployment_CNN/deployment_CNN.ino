#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "model.h"  // Include the header file containing the model data

#define ADXL345_ADDRESS (0x53)
#define SAMPLE_RATE 100  // 100 Hz
#define COLLECTION_PERIOD 1  // 1 second
#define NUM_SAMPLES (int)(COLLECTION_PERIOD * SAMPLE_RATE)  // 100 samples

Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);

// TensorFlow Lite model setup
namespace {
  tflite::MicroErrorReporter micro_error_reporter;
  tflite::ErrorReporter* error_reporter = &micro_error_reporter;
  const tflite::Model* model = nullptr;
  tflite::MicroInterpreter* interpreter = nullptr;
  TfLiteTensor* model_input = nullptr;

  constexpr int tensor_arena_size = 30 * 1024; // Increased tensor arena size to 50KB
  uint8_t tensor_arena[tensor_arena_size];
  int input_length;

  float input_data[NUM_SAMPLES * 3];  // For X, Y, Z data (using float, not quantized)
  int data_index = 0;

  // Variables for storing filtered accelerometer values
  float filteredX = 0.0;
  float filteredY = 0.0;
  float filteredZ = 0.0;

  // Smoothing factor for the EMA filter
  float alpha = 0.05;
}

void writeToRegister(int deviceAddress, byte address, byte val) {
  Wire.beginTransmission(deviceAddress); // Start communication with the device
  Wire.write(address);                   // Send register address
  Wire.write(val);                       // Send value to write to register
  Wire.endTransmission();                // End communication
}

void setup() {
  // Initialize serial communication
  Serial.begin(115200);

  // Initialize the accelerometer
  if (!accel.begin()) {
    Serial.println("No ADXL345 detected ... Check your wiring!");
    while (1);
  }

  Serial.println("ADXL345 detected!");

  // Set up the accelerometer with the same configuration used for data collection
  writeToRegister(ADXL345_ADDRESS, 0x2C, 0x0A);  // Set sample rate to 100 Hz (0x0A corresponds to 100 Hz)
  writeToRegister(ADXL345_ADDRESS, 0x31, 0x03);  // Set range to ±16g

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
  static unsigned long lastMillis = 0;
  const int samplingRate = SAMPLE_RATE; // 100 Hz
  const unsigned long interval = 1000 / samplingRate;

  if (millis() - lastMillis >= interval) {
    lastMillis = millis();

    // Read accelerometer data
    sensors_event_t event;
    accel.getEvent(&event);
    float rawX = event.acceleration.x;
    float rawY = event.acceleration.y;
    float rawZ = event.acceleration.z;

    // Apply exponential moving average (EMA) filter
    filteredX = alpha * rawX + (1 - alpha) * filteredX;
    filteredY = alpha * rawY + (1 - alpha) * filteredY;
    filteredZ = alpha * rawZ + (1 - alpha) * filteredZ;

    // Store filtered accelerometer data in the input buffer
    input_data[data_index++] = filteredX;
    input_data[data_index++] = filteredY;
    input_data[data_index++] = filteredZ;

    // Print the filtered accelerometer data for debugging
    Serial.print("Filtered Data X: "); Serial.print(filteredX);
    Serial.print(" Y: "); Serial.print(filteredY);
    Serial.print(" Z: "); Serial.println(filteredZ);

    // Check if the input buffer is full (100 samples, 3 features per sample)
    if (data_index >= NUM_SAMPLES * 3) {
      data_index = 0;  // Reset index for next collection period

      // Prepare input tensor (in float, not quantized)
      float* input = interpreter->input(0)->data.f;
      for (int i = 0; i < NUM_SAMPLES * 3; i++) {
        input[i] = input_data[i];
      }

      // Run inference
      if (interpreter->Invoke() != kTfLiteOk) {
        Serial.println("Error during inference");
        return;
      }

      // Get the output from the model (float output)
      float* output = interpreter->output(0)->data.f;

      // Print the output
      Serial.print("Output: ");
      Serial.println(output[0]);

      // Determine if the output indicates an anomaly
      if (output[0] > 0.5) {
        Serial.println("Anomaly detected!");
      } else {
        Serial.println("No anomaly detected.");
      }

      // Add a delay for readability
      delay(1000);
    }
  }
}
