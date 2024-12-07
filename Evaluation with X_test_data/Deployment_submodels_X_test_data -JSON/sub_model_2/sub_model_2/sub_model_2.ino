#include <WiFi.h>
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "sub_model_2.h"  // Submodel 2 TFLite model file

const char* ssid = "Univision_F347";
const char* password = "32e6d68824f4";
const char* MCU3_IP = "192.168.1.26";
const int MCU3_PORT = 12346;
const int CHUNK_SIZE = 300;  // Expect exactly 300 values

float received_data[CHUNK_SIZE];  // Buffer for receiving data
WiFiServer server(12345);

// Allocate tensor arena in PSRAM
constexpr int tensor_arena_size = 50 * 1024;
uint8_t* tensor_arena;

tflite::MicroInterpreter* interpreter = nullptr;
TfLiteTensor* model_input = nullptr;
float sub_model_1_output[1 + 48 * 64];  // Holds sequence number and data

void sendToMCU3(float* data, int dataSize);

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
        Serial.println("Failed to allocate tensor arena in PSRAM!");
        while (1);  // Stop execution if PSRAM allocation fails
    }

    const tflite::Model* model = tflite::GetModel(sub_model_2_tflite);
    static tflite::MicroErrorReporter error_reporter;
    static tflite::AllOpsResolver resolver;

    interpreter = new tflite::MicroInterpreter(model, resolver, tensor_arena, tensor_arena_size, &error_reporter);
    interpreter->AllocateTensors();
    model_input = interpreter->input(0);
}

void loop() {
    WiFiClient client = server.available();
    if (client) {
        // Read the full data (sequence number + 300 values from MCU1)
        client.read((uint8_t*)sub_model_1_output, sizeof(sub_model_1_output));
        int seqNum = (int)sub_model_1_output[0];

        // Log the received sequence number and full data batch
        Serial.print("Received data from MCU1. Sequence #: ");
        Serial.println(seqNum);
        Serial.print("Full Sample Data from MCU1: ");
        for (int i = 1; i <= 48 * 64; i++) {
            Serial.print(sub_model_1_output[i]);
            Serial.print(" ");
        }
        Serial.println();

        // Load the received data into the model's input tensor
        for (int i = 1; i <= 48 * 64; i++) {
            model_input->data.f[i - 1] = sub_model_1_output[i];
        }

        if (interpreter->Invoke() != kTfLiteOk) {
            Serial.println("Error during inference on MCU2");
            return;
        }

        // Copy the output from the inference result back to sub_model_1_output to retain the sequence number
        float* sub_model_2_output = interpreter->output(0)->data.f;
        for (int i = 0; i < interpreter->output(0)->bytes / sizeof(float); i++) {
            sub_model_1_output[i + 1] = sub_model_2_output[i];  // Keep sequence number at index 0
        }

        // Send processed output to MCU3 with sequence number intact
        sendToMCU3(sub_model_1_output, 1 + (interpreter->output(0)->bytes / sizeof(float)));
    }
}

void sendToMCU3(float* data, int dataSize) {
    WiFiClient client;
    if (client.connect(MCU3_IP, MCU3_PORT)) {
        client.write((uint8_t*)data, dataSize * sizeof(float));
        Serial.print("Data forwarded to MCU3. Sequence #: ");
        Serial.println((int)data[0]);
        client.stop();
    } else {
        Serial.println("Failed to connect to MCU3");
    }
}
