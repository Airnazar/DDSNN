# Global CNN Deployment — Four-Class X_test Evaluation

## Overview

We use the global CNN deployment to evaluate **single-device float32 inference** on an ESP32-S3 and compare it with the distributed DDSNN architecture. The experiment uses **606 held-out vibration windows**, with 100 samples from each of the three accelerometer axes in every window.

The same inputs and class labels are used in our distributed and quantized CNN evaluations to provide a consistent basis for comparing classification accuracy.

## Files

| File | Purpose |
| --- | --- |
| [`deployment_CNN/deployment_CNN.ino`](deployment_CNN/deployment_CNN.ino) | ESP32-S3 TensorFlow Lite Micro inference, four-class prediction, accuracy, confusion matrix and timing |
| [`deployment_CNN/X_test_data.h`](deployment_CNN/X_test_data.h) | 606 × 300 held-out input values |
| [`deployment_CNN/true_labels.h`](deployment_CNN/true_labels.h) | 606 class labels (0–3) |
| [`deployment_CNN/model.h`](deployment_CNN/model.h) | Exported CNN model array |

**Model requirement:** Four-class inference requires the trained **float32 global CNN model with four outputs** in `model.h`. The currently checked-in header contains a binary-classification model and must be replaced with the corresponding four-class float32 export for this sketch. The separate int8 quantized model is not a substitute for this baseline.

## Inference Procedure

1. Configure an ESP32-S3 board in Arduino IDE with **PSRAM enabled** and the TensorFlow Lite Micro library.
2. Place the matching four-class float32 CNN model in `deployment_CNN/model.h`.
3. Open `deployment_CNN/deployment_CNN.ino`, compile and upload the sketch.
4. Open the Serial Monitor at **115200 baud**.
5. The sketch processes all 606 windows, selects the predicted class using **argmax** over four model outputs and calculates a **4 × 4 confusion matrix**, overall accuracy and `Invoke()` execution times.

The model runs directly on the fixed test data; an accelerometer connection is not required for this controlled evaluation. We time the inference operation without an artificial per-window delay.

## Published Comparison

| Deployment | Four-class accuracy |
| --- | ---: |
| Global CNN, float32 | **98.84%** |
| Distributed DDSNN, float32 | **98.84%** |
| Global CNN, int8 | **97.19%** |

For details on the training, model partitioning, communication strategies and experimental results, see our publication:

Bolat, Y., Murray, I., Ren, Y., & Ferdosian, N. (2025). *Decentralized Distributed Sequential Neural Networks Inference on Low-Power Microcontrollers in Wireless Sensor Networks: A Predictive Maintenance Case Study.* **Sensors, 25**(15), 4595. https://doi.org/10.3390/s25154595
