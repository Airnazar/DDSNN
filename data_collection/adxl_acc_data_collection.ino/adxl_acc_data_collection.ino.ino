#include <WiFi.h>
#include <Wire.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_ADXL345_U.h>
#include <Adafruit_Sensor.h>
#include <deque>

#define ADXL345_ADDRESS (0x53)

Adafruit_ADXL345_Unified accelerometer;
WiFiClient client;

const char* ssid = "UI";
const char* password = "99212311";
const char* serverAddress = "http://192.168.1.6:1337/accelerometer/";

// Variables for storing filtered accelerometer values
float filteredX = 0.0;
float filteredY = 0.0;
float filteredZ = 0.0;

// Smoothing factor for the EMA filter (0 < alpha < 1)
float alpha = 0.2;

// Timer setup
hw_timer_t* timer = NULL;
portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;
volatile bool dataReady = false;
unsigned long lastSendTime = 0;
const unsigned long sendInterval = 500000; // 0.5 second in microseconds

// Data buffer
std::deque<String> dataBuffer;
const int maxBufferSize = 20;

void IRAM_ATTR onTimer() {
  // Set flag to indicate data is ready to send
  portENTER_CRITICAL_ISR(&timerMux);
  dataReady = true;
  portEXIT_CRITICAL_ISR(&timerMux);
}

void setup() {
  Wire.begin();
  Serial.begin(115200);
  delay(1000);
  writeToRegister(ADXL345_ADDRESS, 0x2C, 0x09);  // sample rate 50 Hz
  //writeToRegister(ADXL345_ADDRESS, 0x2C, 0x0B);  // sample rate 100 Hz
  //writeToRegister(ADXL345_ADDRESS, 0x2C, 0x0C);  // sample rate 200 Hz
  writeToRegister(ADXL345_ADDRESS, 0x31, 0x03);  // resolution 16g

  // I2C scan to detect devices
  Serial.println("Scanning for I2C devices...");
  byte error, address;
  int nDevices = 0;
  for (address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();
    if (error == 0) {
      Serial.print("I2C device found at address 0x");
      if (address < 16) Serial.print("0");
      Serial.print(address, HEX);
      Serial.println(" !");
      nDevices++;
    } else if (error == 4) {
      Serial.print("Unknown error at address 0x");
      if (address < 16) Serial.print("0");
      Serial.println(address, HEX);
    }
  }
  if (nDevices == 0) {
    Serial.println("No I2C devices found\n");
  } else {
    Serial.println("done\n");
  }

  // Initialize Wi-Fi
  Serial.println("Connecting to Wi-Fi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 10000) { // 10 seconds timeout
    delay(100);
    Serial.print(".");
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Failed to connect to Wi-Fi");
    while (true) {
      delay(1000); // Halt execution
    }
  }

  Serial.println("Connected to Wi-Fi");

  // Initialize accelerometer
  if (!accelerometer.begin()) {
    Serial.println("Failed to initialize accelerometer!");
    while (1);
  }
  Serial.println("Accelerometer initialized");

  // Initialize timer
  timer = timerBegin(0, 80, true); // Timer 0, prescaler 80, count up
  timerAttachInterrupt(timer, &onTimer, true);
  timerAlarmWrite(timer, sendInterval, true); // 0.5 second interval
  timerAlarmEnable(timer);

  Serial.println("Timer initialized");
}

void loop() {
  // Check if data is ready to send
  if (dataReady) {
    // Disable interrupts while accessing shared variables
    portENTER_CRITICAL(&timerMux);
    dataReady = false;
    portEXIT_CRITICAL(&timerMux);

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

    // Get the current timestamp in seconds as a float
    float timestamp = millis() / 1000.0;

    // Construct JSON payload and add to buffer
    String jsonPayload = "{\"timestamp\": " + String(timestamp, 3) + ", \"x\": " + String(filteredX) + ", \"y\": " + String(filteredY) + ", \"z\": " + String(filteredZ) + "}";
    dataBuffer.push_back(jsonPayload);
    if (dataBuffer.size() > maxBufferSize) {
      dataBuffer.pop_front();
    }
  }

  // Send data from buffer
  if (WiFi.status() == WL_CONNECTED && !dataBuffer.empty()) {
    sendBufferedData();
  }
}

void sendBufferedData() {
  HTTPClient http;
  while (!dataBuffer.empty()) {
    String jsonPayload = dataBuffer.front();
    dataBuffer.pop_front();

    http.begin(serverAddress);
    http.addHeader("Content-Type", "application/json");
    int httpResponseCode = http.POST(jsonPayload);

    if (httpResponseCode != HTTP_CODE_OK) {
      Serial.print("Error sending accelerometer data: ");
      Serial.println(httpResponseCode);
      // If there was an error, push the data back into the buffer
      dataBuffer.push_front(jsonPayload);
      break;
    } else {
      Serial.println("Accelerometer data sent successfully");
    }
    http.end();
  }
}

void writeToRegister(int deviceAddress, byte address, byte val) {
  Wire.beginTransmission(deviceAddress); // Start communication with the device
  Wire.write(address);                   // Send register address
  Wire.write(val);                       // Send value to write to register
  Wire.endTransmission();                // End communication
}


