#include <WiFi.h>
#include <Wire.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_ADXL345_U.h>
#include <Adafruit_Sensor.h>
#include <deque>

#define ADXL345_ADDRESS (0x53)
#define SAMPLE_RATE 100  // 100 Hz
#define COLLECTION_PERIOD 1.0  // 1 seconds
#define NUM_SAMPLES (int)(COLLECTION_PERIOD * SAMPLE_RATE)  // 100 samples

Adafruit_ADXL345_Unified accelerometer = Adafruit_ADXL345_Unified(ADXL345_ADDRESS);
WiFiClient client;

// Configure local secrets.h (untracked) with WIFI_SSID and WIFI_PASSWORD.\n#include "secrets.h"\nconst char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;
const char* serverAddress = DATA_RECEIVER_URL;

// Variables for storing filtered accelerometer values
float filteredX = 0.0;
float filteredY = 0.0;
float filteredZ = 0.0;

// Smoothing factor for the EMA filter (0 < alpha < 1)
float alpha = 0.05;

void setup() {
  Wire.begin();
  Serial.begin(115200);
  delay(1000);
  
  writeToRegister(ADXL345_ADDRESS, 0x2C, 0x0B);  // Set sample rate to 100 Hz (0x0B corresponds to 100 Hz)
  
  // Set resolution to ±8g
  // The last two bits (D1, D0) in the DATA_FORMAT register control the g-range.
  // 0x02 corresponds to ±8g.
  writeToRegister(ADXL345_ADDRESS, 0x31, 0x08);  // Set range to ±16g and enable FULL_RES for full 10-bit resolution
  
  // Initialize Wi-Fi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("Connected to Wi-Fi");

  // Initialize accelerometer
  if (!accelerometer.begin()) {
    Serial.println("Failed to initialize accelerometer!");
    while (1);
  }
  Serial.println("Accelerometer initialized");
}

void loop() {
  static unsigned long timestamp = millis();
  static unsigned long prev_timestamp = timestamp;

  // JSON object to store data
  DynamicJsonDocument json(4096);  // Increase size to accommodate all samples
  JsonArray jsonTimestamps = json.createNestedArray("timestamp");
  JsonArray jsonX = json.createNestedArray("x");
  JsonArray jsonY = json.createNestedArray("y");
  JsonArray jsonZ = json.createNestedArray("z");

  for (int i = 0; i < NUM_SAMPLES; i++) {
    while (millis() < timestamp + (1000 / SAMPLE_RATE)) {
      // Wait for the next sample time
    }
    prev_timestamp = timestamp;
    timestamp = millis();

    // Read accelerometer data
    sensors_event_t event;
    accelerometer.getEvent(&event);
    float rawX = event.acceleration.x;
    float rawY = event.acceleration.y;
    float rawZ = event.acceleration.z;

    // Apply exponential moving average (EMA) filter
    filteredX = alpha * rawX + (1 - alpha) * filteredX;
    filteredY = alpha * rawY + (1 - alpha) * filteredY;
    filteredZ = alpha * rawZ + (1 - alpha) * filteredZ;

    // Store data in JSON arrays
    jsonTimestamps.add(timestamp / 1000.0);  // Store timestamp in seconds
    jsonX.add(filteredX);
    jsonY.add(filteredY);
    jsonZ.add(filteredZ);
  }

  // Send JSON to server
  sendData(json);
  delay(1000);  // Wait before the next collection period starts
}

void sendData(DynamicJsonDocument& json) {
  HTTPClient http;
  http.begin(serverAddress);
  http.addHeader("Content-Type", "application/json");

  String jsonString;
  serializeJson(json, jsonString);
  Serial.println(jsonString);  // Print the JSON payload
  int httpResponseCode = http.POST(jsonString);

  if (httpResponseCode > 0) {
    Serial.println("Data sent successfully");
  } else {
    Serial.print("Error sending data: ");
    Serial.println(httpResponseCode);
  }
  http.end();
}

void writeToRegister(int deviceAddress, byte address, byte val) {
  Wire.beginTransmission(deviceAddress);
  Wire.write(address);
  Wire.write(val);
  Wire.endTransmission();
}




