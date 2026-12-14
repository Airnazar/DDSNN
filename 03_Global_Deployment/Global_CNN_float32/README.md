# Global CNN Deployment — Four-Class Classification

## Overview

We implemented the original, unpartitioned convolutional neural network (CNN) on an ESP32-S3 microcontroller using TensorFlow Lite Micro. This implementation provides a **single-device float32 inference baseline** for comparison with our Decentralized Distributed Sequential Neural Network (DDSNN) framework.

Our predictive maintenance case study classifies industrial water-pump vibration into four operating conditions:

1. Normal operation
2. Low-intensity abnormal vibration
3. Medium-intensity abnormal vibration
4. High-intensity abnormal vibration

## Evaluation Dataset

We evaluate the deployed CNN using the **held-out `X_test` dataset** from our model development and evaluation process. The test set consists of 606 vibration windows, each containing 100 consecutive tri-axial accelerometer readings:

| Parameter | Value |
| --- | --- |
| Test windows | 606 |
| Sampling frequency | 100 Hz |
| Window duration | 1 second |
| Measurements per window | 100 × 3 axes |
| Input values per window | 300 float32 values |
| Output classes | 4 |

Using the same fixed test inputs across our global CNN, quantized CNN, and distributed DDSNN implementations enables a consistent comparison of classification performance. The test labels are used only to calculate evaluation metrics; the model weights remain unchanged during inference.

## Source Files

| File | Description |
| --- | --- |
| [`deployment_CNN/deployment_CNN.ino`](deployment_CNN/deployment_CNN.ino) | Arduino implementation of CNN inference and performance evaluation |
| [`deployment_CNN/model.h`](deployment_CNN/model.h) | TensorFlow Lite Micro model representation |
| [`deployment_CNN/X_test_data.h`](deployment_CNN/X_test_data.h) | Held-out accelerometer test inputs |
| [`deployment_CNN/true_labels.h`](deployment_CNN/true_labels.h) | Reference classification labels (0–3) |

The four-class float32 evaluation uses a CNN model with **300 float32 input values and four output scores**.

## Inference and Evaluation

For each test window, the Arduino program:

1. Loads 300 acceleration values from `X_test_data.h` into the model input tensor.
2. Executes the complete CNN using TensorFlow Lite Micro.
3. Selects the predicted class using the highest of the four output scores (`argmax`).
4. Compares the prediction with the corresponding label in `true_labels.h`.
5. Updates the **4 × 4 confusion matrix** and records the model inference time.

After processing all 606 windows, the program reports overall classification accuracy, the confusion matrix, and inference-time statistics. Timing is measured around the model's `Invoke()` operation, without adding artificial delays between test windows.

## Deployment

The implementation is designed for an **ESP32-S3** with PSRAM and a compatible TensorFlow Lite Micro Arduino environment.

1. Select the ESP32-S3 board in Arduino IDE and enable PSRAM.
2. Place the trained four-class float32 CNN model in `deployment_CNN/model.h`.
3. Open `deployment_CNN/deployment_CNN.ino` and upload the sketch.
4. Open the Serial Monitor at **115200 baud** to view individual predictions and the final evaluation results.

The fixed test inputs are embedded in the firmware; no accelerometer or Wi-Fi connection is required for this controlled single-device inference benchmark.

## Published Results

In our four-class classification experiments, the global float32 CNN and distributed DDSNN achieved identical accuracy:

| Model | Four-class accuracy |
| --- | ---: |
| Global CNN (float32) | **98.84%** |
| Distributed DDSNN (float32) | **98.84%** |
| Quantized CNN (int8) | **97.19%** |

For the full methodology and experimental analysis, refer to our published paper.

## Publication

Bolat, Y., Murray, I., Ren, Y., & Ferdosian, N. (2025). *Decentralized Distributed Sequential Neural Networks Inference on Low-Power Microcontrollers in Wireless Sensor Networks: A Predictive Maintenance Case Study.* **Sensors, 25**(15), 4595.

**DOI:** https://doi.org/10.3390/s25154595

**Dataset:** [Industrial water-pump vibration recordings](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-)
