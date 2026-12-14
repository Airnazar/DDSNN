# Four-Class DDSNN: Single-Source X_test Reproduction

This is the Arduino source-code reconstruction for **our published four-class DDSNN experiment**:

Y. Bolat, I. Murray, Y. Ren and N. Ferdosian, “Decentralized Distributed Sequential Neural Networks Inference on Low-Power Microcontrollers in Wireless Sensor Networks: A Predictive Maintenance Case Study,” *Sensors*, 25(15), 4595 (2025). [DOI](https://doi.org/10.3390/s25154595).

We previously deployed and validated distributed sequential neural-network inference on three ESP32-S3 microcontrollers. This directory isolates the **single-source held-out X_test accuracy and timing experiment**, without the later multi-source raw-data transfer paths.

Our original pump experiments used real ADXL345 vibration recordings. For controlled, repeatable comparison, the deployed inference pipeline is fed the **same untouched X_test inputs (606 windows × 100 readings × 3 axes) used for offline CNN evaluation**. We do not use these windows for training the deployed models; we use their stored labels to calculate four-class accuracy.

**Pipeline:** Node 1 (300→3072 float32) → raw-binary TCP → Node 2 (3072→736 float32) → raw-binary TCP → Node 3 (736→4 class outputs). TCP frames are 4-byte chunk ID + 4-byte partition marker + 4×activation-count bytes, namely 12,296 and 2,952 bytes. No JSON is used.

## Provenance of model exports

- Node 1 and Node 2 are derived from the author's **Additional setup.zip** (their TFLite tensor interfaces are 300→3072 and 3072→736).
- Node 3's four-class TFLite model and the labeled X_test array come from the author's **Deployment_submodels_X_test_data -binary_4class(1).zip** (736→4).
- Tensor **dimensions are compatible**. Because these headers come from two different model exports, we have **not independently verified** that their weights constitute a single co-trained four-class network. This assembled source should not be presented as the exact compiled firmware used to generate the paper's 98.84% unless verified against the full four-class baseline on all 606 examples.
- The original published 98.84% four-class accuracy was achieved in completed hardware experiments. This is a post-publication repository reconstruction, not a claim that those experiments remain unperformed.

## Files and local setup

The three Arduino sketches and network configuration templates are staged on this review branch. **The model/test header artifacts are still being integrated from the author-supplied archive**, so the sketch directory is not yet standalone-buildable from GitHub alone. The complete sanitized source and headers are supplied in the corresponding project handoff ZIP.

Configure each board by copying `config.h.example` to local `config.h` (excluded by .gitignore). Use one network and set Node 2 and Node 3 IPs; flash Node 3, then Node 2, then Node 1. Use 115200 baud. Exact TFLM and ESP32 board package versions have not been pinned.

The simplified firmware is **stop-and-wait**, with an 8-byte reply carrying the predicted class value as a float. Node 1 measures **round-trip timing including acknowledgements**; this does not reproduce the optimized pipeline throughput reported in the paper. Node 3 reports a 4×4 confusion matrix and overall accuracy.

## Data repository

[Real water-pump vibration dataset](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-).

## Security

No Wi-Fi passwords are included in these new sketches. The old Git repository history contains plaintext credentials and **must not be made public until history is scrubbed and affected credentials are rotated**.
