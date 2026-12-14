# Research development stages and provenance

This guide presents the **logical order of the research**, rather than pretending that Git commit dates are the experiment dates. Repositories were updated at different times, and some experimental material was subsequently deleted. Each stage identifies source evidence or notes where a final artifact is still missing.

## Stage 1 — Pump vibration acquisition

- Experimental sensor: ADXL345, interfaced to an ESP32-S3 over I²C (address 0x53).
- Sampling: 100 Hz, one-second windows (100 readings × three axes).
- Early data-collection client: `data_collection/adxl_acc_data_collection.ino/adxl_acc_data_collection.ino.ino`.
- Early data receiver: `data_collection/server.py` (FastAPI POST endpoint).
- Companion raw dataset: [Pump vibration dataset](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-), containing motor-off, normal, and three deliberately induced unbalance conditions.

**Safety note:** the historical acquisition sketch contains hardcoded Wi-Fi credentials; a sanitized version is required before public release.

## Stage 2 — Data exploration and preprocessing

- Notebook: `Feature Analysis.ipynb`.
- Recorded files use timestamp plus x/y/z accelerometer columns in the dataset repository.
- The inference input consists of one window of **100 × 3 accelerometer values**.
- Separate scripts/notebooks may perform binary or multi-class label mapping; do not assume five recorded operating conditions imply five model output classes.

## Stage 3 — Global model training and baseline architecture

- Notebook: `Model_training/CNN_Not_quantized_model.ipynb`.
- The notebook uses an 80/20 train/test split with `random_state=42`.
- The documented 1-D CNN includes Conv1D, MaxPooling1D, Flatten and Dense layers.
- It generates a TensorFlow Lite model without post-training quantization.
- Additional early architecture exploration: `Model_training/LSTM _autoencoder.ipynb`.

Model configurations and data preparation may vary between notebooks and later published experiments. Treat these files as research stages, not a single turnkey training pipeline.

## Stage 4 — Layer partitioning exploration

- `Model_training/CNN_partitioning_Sequential_API.ipynb`: explores extracting layer groups from a sequentially constructed CNN.
- `Model_training/CNN_partitioning_functional_API.ipynb`: explores composing submodels from intermediate tensors using Keras Functional API.
- Intended deployment: three sequential functions `f1`, `f2`, `f3` with intermediate activations forwarded between devices.
- Published-work model parameters were reported as approximately **56,289 float32 parameters (~219.9 KB of parameters)**; this does not equal total runtime memory consumption.
- The reported partition boundary data included **3,072 float32 activations** from Node 1 to Node 2, and **736 float32 activations** from Node 2 to Node 3. Verify the exact exported model version before rebuilding the partition.

## Stage 5 — One-device microcontroller baselines

- `Deployment_CNN_global/deployment_CNN/deployment_CNN.ino`: early global CNN deployment with TensorFlow Lite Micro and a sensor.
- `Global_CNN_X_Test_quantized_int8/`: stored int8 model, `X_test_data.h`, labels and evaluation sketch.
- `Model_training/CNN_Quantized.ipynb`: separate reduced-model/quantization exploration; **do not assume the notebook and final paper baseline are bitwise identical**.
- Baseline measurements should distinguish full-model float32, int8 PTQ, and partitioned float32 inference.

## Stage 6 — Three-MCU distributed deployment

Historical revision (before removal): [commit 1572dcb](https://github.com/Airnazar/DDSNN/tree/1572dcb9dde89c13aab485005f243f2a7c0c479b/Deployment_submodels).

- `Deployment_submodels/sub_model_1/`: first node firmware and exported model header.
- `Deployment_submodels/sub_model_2/`: second node firmware and exported model header.
- `Deployment_submodels/sub_model_3/`: third node firmware and exported model header.
- Network follows a fixed Node 1 → Node 2 → Node 3 route over Wi-Fi.
- Historical sketches are experimental variants and contain passwords and IPs. **Do not copy them into a public release without sanitization and testing.**

## Stage 7 — Fixed `X_test` inference and distributed verification

Historical revision: [Evaluation with X_test_data](https://github.com/Airnazar/DDSNN/tree/1572dcb9dde89c13aab485005f243f2a7c0c479b/Evaluation%20with%20X_test_data).

This stage includes:
- `CNN_Global_X_Test/`: unpartitioned model tested against a stored `X_test_data.h` input and label header.
- `Deployment_submodels_X_test_data -JSON/`: three-node firmware sending intermediate outputs by JSON.
- Stored evaluation data: **606 windows = 181,800 scalar values**, each window containing 100 × 3 readings.
- Accuracy comparisons require the same test data, label mapping, model revision and preprocessing.

**Preservation and recovery:** The original historical directories were deleted from current `main` on March 30, 2026. A user-supplied **binary** variant was reviewed and revised into [`evaluation/x_test_binary/`](../evaluation/x_test_binary/), with actual Arduino sketches, test/model headers and documented timing. The JSON variant and the earlier experimental originals remain in Git history; the revised binary variant is not hardware-validated.

## Stage 8 — Transport and throughput refinement

The completed research additionally investigated:
- Persistent downstream TCP connections; temporary upstream transfers in a multi-source setting.
- TCP flow-control and a fixed-delay method (reported tuned delay: 30 ms).
- 606-window pipeline throughput measurements and separate individual sample latency measurements.
- A multi-source experiment with 202 test windows assigned to each of three devices.

**Missing from current Git revision:** validated final transport-optimization/multi-source firmware, measurement scripts, and raw timestamp logs. These must be recovered from the final experiment archive before the repository can claim full executable reproduction.

## Stage 9 — Publication and dissemination

The research was presented at **IEEE SmartNets 2025, Istanbul**. A journal manuscript was prepared/submitted in the accompanying research workflow. Verify the final article title, acceptance status, citation and DOI before filling `CITATION.cff` or describing it as published.

## Suggested clean release layout (target, not yet implemented)

```text
README.md
docs/
  development-stages.md
  results-and-methods.md
  reproducibility.md
  release-and-security.md
data_collection/              # historical acquisition code
Model_training/                # training and partitioning notebooks
Deployment_CNN_global/        # early single-device deployment
Global_CNN_X_Test_quantized_int8/
experiments/                   # to be populated with sanitized, validated versions
  01_single_device_float32/
  02_single_device_int8/
  03_three_node_f1_f2_f3/
  04_x_test_verification/
  05_tcp_flow_control/
  06_fixed_delay/
  07_multi_source/
```

**Important:** preserve original files and commit history privately during forensic reconstruction; create a separate **clean history** for public release if historical secrets cannot be safely purged.
