# Decentralized Distributed Sequential Neural Network (DDSNN)

**Distributed Deep Learning Inference on Low-Power Microcontrollers for Predictive Maintenance**

**Authors:** Yernazar Bolat, Iain Murray, Yifei Ren, Nasim Ferdosian

**Publication:** Bolat, Y., Murray, I., Ren, Y., & Ferdosian, N. (2025). *Decentralized Distributed Sequential Neural Networks Inference on Low-Power Microcontrollers in Wireless Sensor Networks: A Predictive Maintenance Case Study.* **Sensors, 25**(15), 4595. https://doi.org/10.3390/s25154595

## Overview

We developed and experimentally evaluated **DDSNN**, a decentralized approach to running deep neural network inference across multiple resource-constrained microcontrollers in a wireless sensor network (WSN). Instead of executing an entire neural network on one device, DDSNN partitions the model into sequential submodels. Each microcontroller performs its assigned layers and transfers the resulting intermediate features to the next device using Wi-Fi.

Our case study focuses on **vibration-based predictive maintenance of an industrial water pump**. Using ADXL345 accelerometer measurements and ESP32-S3 microcontrollers, we evaluated the accuracy and inference performance of a distributed float32 convolutional neural network (CNN) against conventional single-device and quantized deployments.

## Experimental System

| Component | Implementation |
| --- | --- |
| Devices | Three ESP32-S3 microcontrollers |
| Sensor | ADXL345 tri-axial accelerometer |
| Data | Industrial water-pump vibration recordings |
| Input window | 100 samples × 3 axes (300 values) |
| Classification | Normal vibration; low-, medium-, and high-intensity abnormal vibration |
| Neural network | LeNet-style CNN, partitioned sequentially |
| Numerical format | float32 intermediate activations |
| Communication | Wi-Fi / TCP with binary tensor transmission |
| Evaluation set | 606 held-out test windows |

### Distributed Inference Architecture

```text
         Held-out X_test window (100 × 3)
                       |
                 ESP32-S3 Node 1
                 CNN submodel f1
                 300 → 3,072
                       |
              TCP: binary float32
                 3,072 values
                       |
                 ESP32-S3 Node 2
                 CNN submodel f2
                3,072 → 736
                       |
              TCP: binary float32
                   736 values
                       |
                 ESP32-S3 Node 3
                 CNN submodel f3
                  736 → 4
                       |
            Predicted vibration class
```

Our microcontrollers exchange intermediate neural-network activations as **binary float32 tensors** rather than JSON. A standard activation message contains a 4-byte sample identifier, a 4-byte partition identifier, and the fixed-size float32 tensor. The corresponding messages contain **12,296 bytes** for Node 1 → Node 2 and **2,952 bytes** for Node 2 → Node 3.

## Dataset and Evaluation Methodology

We collected real vibration signals from an industrial water pump using the ADXL345 accelerometer. The dataset includes normal operating conditions and three abnormal vibration intensities.

To evaluate inference accuracy consistently across different deployment architectures, we used the **same held-out `X_test` data** as in our trained CNN evaluation. Each test window contains one second of tri-axial vibration measurements sampled at 100 Hz. We deployed the model weights to the microcontrollers and processed **606 fixed test windows** on the global CNN, distributed DDSNN, and quantized baseline.

This approach ensures that differences in observed predictions arise from the model/deployment implementation rather than from changing live sensor inputs. The test labels are used to compute classification metrics and are **not used to update the model during inference**.

The recorded sensor dataset is available separately in our [Industrial Water-Pump Vibration Dataset repository](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-).

## Published Results

### Four-Class Classification Accuracy

| Model | Accuracy |
| --- | ---: |
| Original float32 CNN | **98.84%** |
| DDSNN, distributed float32 CNN | **98.84%** |
| Quantized CNN, int8 | **97.19%** |

The DDSNN implementation maintained the same four-class classification accuracy as the unpartitioned float32 CNN while distributing inference across three microcontrollers.

### Pipeline Performance

| Communication strategy | Time for 606 windows | Throughput |
| --- | ---: | ---: |
| TCP flow control | 80.145 s | 7.56 windows/s |
| Fixed-delay scheduling | **61.676 s** | **9.82 windows/s** |

The fixed-delay pipeline achieved an average **102.45 ms interval between completed inference results**. This completion interval represents pipelined processing performance; it should not be confused with the end-to-end latency of an individual input window.

For full experimental details, refer to the [published article](https://doi.org/10.3390/s25154595).

## Repository Structure

We organize the repository according to the four stages of our experimental methodology:

| Stage | Directory | Description |
| --- | --- | --- |
| 1. Data collection | [`01_Data_Collection/`](01_Data_Collection/) | ADXL345 accelerometer acquisition, data collection scripts and recorded dataset |
| 2. LeNet training and partitioning | [`02_LeNet_Training_and_Partitioning/`](02_LeNet_Training_and_Partitioning/) | CNN training, feature analysis, quantization and partitioning notebooks |
| 3. Global deployment | [`03_Global_Deployment/`](03_Global_Deployment/) | [Global float32 CNN](03_Global_Deployment/Global_CNN_float32/README.md) and [int8 quantized CNN](03_Global_Deployment/Quantized_CNN_int8/) inference baselines |
| 4. Submodels deployment | [`04_Submodels_Deployment/`](04_Submodels_Deployment/) | Three-node DDSNN inference (f1 → f2 → f3), binary TCP communication, and test-set evaluation |

## Running the Arduino Inference Experiments

We use **Arduino IDE**, the ESP32-S3 board package and a compatible **TensorFlow Lite Micro** library to deploy our networks.

For single-device evaluation, use the [global float32 CNN sketch](03_Global_Deployment/Global_CNN_float32/deployment_CNN/) or the [quantized CNN comparison](03_Global_Deployment/Quantized_CNN_int8/). The four-class float32 sketch requires its matching four-output model header.

For distributed inference, use the three Arduino sketches in [`04_Submodels_Deployment/`](04_Submodels_Deployment/) under their corresponding `sub_model_1`, `sub_model_2` and `sub_model_3` directories. Set the Wi-Fi SSID, password, MCU IP addresses and ports **directly in the sketches** before uploading them to the boards.

## Citation

If you use this research or implementation, please cite:

```bibtex
@article{bolat2025ddsnn,
  title={Decentralized Distributed Sequential Neural Networks Inference on Low-Power Microcontrollers in Wireless Sensor Networks: A Predictive Maintenance Case Study},
  author={Bolat, Yernazar and Murray, Iain and Ren, Yifei and Ferdosian, Nasim},
  journal={Sensors},
  volume={25},
  number={15},
  pages={4595},
  year={2025},
  doi={10.3390/s25154595}
}
```
