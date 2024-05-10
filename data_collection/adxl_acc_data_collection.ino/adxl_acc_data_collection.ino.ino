// I tried thread function to control timer but couldn't find timer library that supports my MCU's timer. 
// Now this code is working fine, I've collected 500 test samples with 0.05 second interval 
and they are all with constant interval, so I think it will be fine. Please go to dataset_test.csv file to see test samples.

  
#include <WiFi.h>
#include <Wire.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_ADXL345_U.h>
#include <Adafruit_Sensor.h>

#define ADXL345_ADDRESS (0x53)

Adafruit_ADXL345_Unified accelerometer;
WiFiClient client;

const char* ssid = "UI";
const char* password = "99212311";
const char* serverAddress = "http://192.168.1.7:1337/accelerometer/";

// Variables for storing filtered accelerometer values
float filteredX = 0.0;
float filteredY = 0.0;
float filteredZ = 0.0;

// Smoothing factor for the EMA filter (0 < alpha < 1)
float alpha = 0.2;

// Interval between sending accelerometer data (milliseconds)
const unsigned long sendInterval = 500; // Interval of 0.5 second

// Variables to keep track of time
unsigned long lastSendTime = 0;

void setup() {
  // Initialize serial communication
  Serial.begin(115200);
  
  // Connect to Wi-Fi
  Serial.println("Connecting to Wi-Fi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to Wi-Fi...");
  }
  Serial.println("Connected to Wi-Fi");

  // Initialize accelerometer
  Wire.begin();
  delay(1000);
  writeToRegister(ADXL345_ADDRESS, 0x2C, 0x0B);  // sample rate 100 Hz
  writeToRegister(ADXL345_ADDRESS, 0x31, 0x03);  // resolution 16g

  if (!accelerometer.begin()) {
    Serial.println("Failed to initialize accelerometer!");
    while (1);
  }
  Serial.println("Accelerometer initialized");
}

void loop() {
  // Get current time
  unsigned long currentTime = millis();

  // Calculate time elapsed since last data send
  unsigned long elapsedTime = currentTime - lastSendTime;

  // Check if it's time to send accelerometer data
  if (elapsedTime >= sendInterval) {
    // Record the start time of the send operation
    unsigned long sendStartTime = millis();

    // Update last send time
    lastSendTime = currentTime;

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

    // Send filtered accelerometer data to server
    sendAccelerometerData(filteredX, filteredY, filteredZ);

    // Calculate the time taken for the send operation
    unsigned long sendTime = millis() - sendStartTime;

    // Adjust timing to ensure a consistent interval
    if (sendTime < sendInterval) {
      delay(sendInterval - sendTime);
    }
  }
}

void sendAccelerometerData(float x, float y, float z) {
  HTTPClient http;

  // Get time in seconds
  float secondsFloat = millis() / 10000.0;

  // Construct JSON payload with accelerometer data and timestamp
  String jsonPayload = "{\"timestamp\": " + String(secondsFloat) + ", \"x\": " + String(x) + ", \"y\": " + String(y) + ", \"z\": " + String(z) + "}";

  // Send POST request to server
  http.begin(client, serverAddress);
  http.addHeader("Content-Type", "application/json");
  int httpResponseCode = http.POST(jsonPayload);

  // Check response
  if (httpResponseCode == HTTP_CODE_OK) {
    Serial.println("Accelerometer data sent successfully");
  } else {
    Serial.print("Error sending accelerometer data: ");
    Serial.println(httpResponseCode);
  }

  http.end();
}

void writeToRegister(int deviceAddress, byte address, byte val) {
  Wire.beginTransmission(deviceAddress); // Start communication with the device
  Wire.write(address);                   // Send register address
  Wire.write(val);                       // Send value to write to register
  Wire.endTransmission();                // End communication
}
