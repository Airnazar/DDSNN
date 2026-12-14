# Global CNN — Four-Class X_test Inference

We deployed our original CNN on an ESP32-S3 to compare single-device inference with the three-node DDSNN framework. For an accurate, repeatable comparison, we feed the **same held-out 606 X_test windows** (100 tri-axial accelerometer measurements per window) into the deployed CNN rather than sampling the live pump again.

## Evaluation files

- `deployment_CNN/deployment_CNN.ino`: our four-class, float32 TFLM test-set inference and latency code.
- `deployment_CNN/X_test_data.h`: the 606×300-input held-out **four-class** test set, aligned with the distributed DDSNN and quantized CNN experiment.
- `deployment_CNN/true_labels.h`: 606 corresponding four-class labels (0–3).
- `deployment_CNN/model.h`: model binary. **The currently stored header remains from our earlier one-output binary experiment.** Replace this header with our **trained four-class, float32 global CNN export** before running this four-class sketch.

The **four-class inference algorithm** follows our quantized global CNN evaluation: `argmax` over four outputs and a 4×4 confusion matrix. Unlike the int8 comparison, this baseline expects **float32 input and output**. We intentionally check the header's model I/O sizes and types before inference to prevent accidental evaluation of the wrong export.

For an actual four-class test, we need the original unpartitioned model from the same four-class training run. **The quantized int8 model.h cannot substitute for the original float32 baseline**, even though it has four outputs.

## Running

Open `deployment_CNN/deployment_CNN.ino` in Arduino IDE on the ESP32-S3 with PSRAM enabled and a compatible TensorFlow Lite Micro environment. Once the four-class float32 `model.h` is installed, the script reports every window's prediction, an overall 4×4 confusion matrix, accuracy and mean/min/max TFLM `Invoke()` times. There is no artificial one-second delay between windows.

## Publication

In our published experiments, the unpartitioned float32 CNN and distributed float32 DDSNN both achieved **98.84% accuracy** on the four-class task; the int8 baseline achieved **97.19%**. These are our completed published results. The `model.h` currently in this folder is not the model that can reproduce our four-class result until replaced with the corresponding trained four-class float32 header.

Y. Bolat, I. Murray, Y. Ren and N. Ferdosian, *Decentralized Distributed Sequential Neural Networks Inference on Low-Power Microcontrollers in Wireless Sensor Networks: A Predictive Maintenance Case Study*, Sensors **25**(15), 4595 (2025). https://doi.org/10.3390/s25154595
