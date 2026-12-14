# Global CNN — held-out X_test deployment

We evaluated our full CNN directly on ESP32-S3 microcontrollers using recorded vibration windows from the industrial water-pump dataset. To compare deployment predictions precisely with offline evaluation, we feed the **same frozen X_test windows** into the deployed model instead of collecting new, uncontrolled sensor windows during the benchmark.

The four files in `deployment_CNN/` are the **unaltered source files from our saved `deployment_CNN.zip` archive**, restored into the existing repository folder:

- `deployment_CNN.ino`: Arduino/TensorFlow Lite Micro inference on the test vectors.
- `model.h`: exported global CNN weights.
- `X_test_data.h`: 606 windows × (100 readings × x/y/z) = 181,800 input floats.
- `true_labels.h`: the corresponding 606 test labels.

**This saved baseline is binary:** the model's actual output tensor is `[1,1]`, and its test labels are 0/1. Our published four-class results (98.84% original CNN and DDSNN) belong to our **separate four-class export and evaluation**; do not interpret this binary firmware as that four-class classifier.

## Running the original saved sketch

In Arduino IDE, open `deployment_CNN/deployment_CNN.ino`, enable PSRAM for the ESP32-S3, use the compatible TensorFlowLite_ESP32 library, and open the Serial Monitor at 115200 baud. The sketch performs a prediction on every stored 300-value test window and computes binary accuracy. **No ADXL345 or live data collection is required.**

The original sketch includes a one-second delay between windows for serial readability. This delay is **not** part of network/model inference latency and must not be included when comparing our reported pipeline performance.

**Reference:** Bolat, Y.; Murray, I.; Ren, Y.; Ferdosian, N. *Decentralized Distributed Sequential Neural Networks Inference on Low-Power Microcontrollers in Wireless Sensor Networks: A Predictive Maintenance Case Study.* Sensors 2025, 25(15), 4595. https://doi.org/10.3390/s25154595

[Pump vibration dataset](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-).
