# Reproducibility, dependencies and artifact inventory

This repository currently contains **multiple historical experiments**, not a single validated install-and-run package. The steps below are a navigation guide and a checklist for preparing a fully reproducible academic artifact.

## Hardware and sensor setup

- **Boards:** ESP32-S3 microcontrollers (XIAO ESP32S3 Sense used in the research).
- **Sensor:** ADXL345, I²C address `0x53`.
- **Collection:** 100 Hz; window length one second; three accelerometer axes.
- **Communication:** Wi-Fi; experiment-specific fixed IPs were used in early deployment firmware. Replace site-specific values with a configuration file or setup instructions.

## Sources by purpose

| Purpose | Current path | Status |
| --- | --- | --- |
| Sensor acquisition | `data_collection/adxl_acc_data_collection.ino/adxl_acc_data_collection.ino.ino` | Present; credential cleanup required |
| FastAPI data capture | `data_collection/server.py` | Present; review file paths/dependencies |
| Feature exploration | `Feature Analysis.ipynb` | Present |
| Global float32 CNN notebook | `Model_training/CNN_Not_quantized_model.ipynb` | Present |
| Experimental int8 CNN notebook | `Model_training/CNN_Quantized.ipynb` | Present |
| Sequential partitioning exploration | `Model_training/CNN_partitioning_Sequential_API.ipynb` | Present |
| Functional partitioning exploration | `Model_training/CNN_partitioning_functional_API.ipynb` | Present |
| Alternative LSTM autoencoder | `Model_training/LSTM _autoencoder.ipynb` | Present |
| Early global CNN Arduino deployment | `Deployment_CNN_global/` | Present |
| Stored int8 X_test Arduino evaluation | `Global_CNN_X_Test_quantized_int8/` | Present |
| Historical three-submodel Arduino code | `Deployment_submodels/` | Removed from current branch; in older Git history |
| Revised binary global/distributed X_test implementation | `evaluation/x_test_binary/` | Restored from uploaded binary ZIP on review branch; not yet compiled on hardware |
| Historical JSON X_test code | `Evaluation with X_test_data/` | Removed from `main`; in older Git history |
| Final TCP/fixed-delay/multi-source deployment | Not identified in current tree | Missing / must be recovered |
| Public pump vibration data | [Companion dataset](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-) | Separate public repository |

## Research run order

1. Download the companion dataset and read its CSV schema and five collection condition descriptions.
2. Define the intended classification task and exact class mapping (binary or multi-class); record whether motor-off samples are included.
3. Reproduce preprocessing and the train/test split; archive the split indices, normalization and source-data revision.
4. Train and evaluate the global float32 CNN.
5. Export and verify the partitioned submodels in Python, checking `f3(f2(f1(x)))` against the original model on identical inputs.
6. Convert the global and partitioned models to the required TFLM-compatible formats; record tensor shapes and memory requirements.
7. Establish the single-device float32 and int8 baselines on the same evaluation split.
8. Deploy the three sanitized ESP32-S3 sketches using locally configured Wi-Fi credentials and node addresses.
9. Measure accuracy, throughput and end-to-end latency **separately**, recording raw timings and aggregation method.

## Software environment

Notebook source code uses Python and TensorFlow/Keras with scikit-learn for the data split. The MCU sketches use Arduino ESP32 libraries, TensorFlow Lite Micro, and (for the JSON experiment) ArduinoJson. **Exact compatible versions have not yet been verified**, so this guide deliberately does not prescribe untested version numbers or claim all code executes unmodified.

## Academic reproducibility checklist

- [ ] Remove network credentials, other secrets and site-specific identifiers from all release code and full Git history.
- [ ] Create a clean public repository history, or safely rewrite every affected historical commit.
- [ ] Recover/sanitize original three-node firmware and `X_test` evaluation.
- [ ] Recover final TCP/fixed-delay and multi-source firmware.
- [ ] Document physical wiring/pin mapping and reproducible Wi-Fi setup.
- [ ] Record software/library versions and model-conversion environment.
- [ ] Store test-set generation scripts, class mapping, and dataset commit revision.
- [ ] Provide published reference results plus actual reproducibility logs.
- [ ] Add complete paper citation, verified DOI and a selected code license.
