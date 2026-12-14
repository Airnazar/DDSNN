# Minimal binary X_test evaluation — actual Arduino source files

This directory contains a **cleaned and revised version of the uploaded binary `Evaluation with X_test_data.zip`**, along with its original exported model headers and test data. It focuses on just two comparisons:

1. A **single-device float32 global CNN** on exactly the same held-out `X_test` windows.
2. The **same float32 network partitioned across three ESP32-S3 devices**, using raw binary TCP messages.

**Status:** code reviewed and structurally revised, **not compiled on real boards or benchmarked here**. It is a reference implementation of the accuracy / stop-and-wait latency experiment, not the later optimized fixed-delay/TCP-pipeline benchmark. Do not reproduce published performance numbers from this revision without re-running the experiment.

## Why feed `X_test` instead of collecting new live pump data during evaluation?

The research first explored inference with **real vibration measurements from an industrial water pump**, captured through the ADXL345. This confirms that the full sensor-to-microcontroller application is feasible, but spontaneous live samples are not enough for a **controlled accuracy comparison**: they are not guaranteed to be the same measurements used when evaluating the trained model, and their labels may be unavailable or uncertain.

For a fair and precise deployment evaluation, the frozen, **held-out `X_test` split (606 windows)** is embedded in the firmware and sent through the deployed network in exactly the same order and with the same preprocessing/labels used during model evaluation. Each one-second window contains **100 tri-axial observations = 300 float32 values**. The global CNN and the three-model DDSNN receive identical input values; the labels are used only after inference to calculate accuracy. **Test examples must not be used to update/train model weights**.

This controlled test measures whether partitioning, microcontroller execution and network transmission preserve predictions and allows direct accuracy comparison. It **does not** measure the accuracy of all possible live pump states or establish generalization to unseen pump equipment. The physical pump dataset is published separately at [Pump vibration dataset](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-).

## Repository structure

```text
evaluation/x_test_binary/
├── README.md
├── .gitignore
├── global_cnn/
│   ├── global_cnn.ino
│   ├── model.h                # exact model bytes supplied
│   ├── X_test_data.h          # 606 * 300 float32 values
│   └── true_labels.h          # 606 binary targets
├── node1/
│   ├── node1.ino
│   ├── protocol.h
│   ├── config.h.example      # copy to config.h
│   ├── model.h                # f1
│   └── X_test_data.h
├── node2/
│   ├── node2.ino
│   ├── protocol.h
│   ├── config.h.example
│   └── sub_model_2.h         # f2
└── node3/
    ├── node3.ino
    ├── protocol.h
    ├── config.h.example
    ├── sub_model_3.h         # f3
    └── true_labels.h
```

## On-device environment

- ESP32-S3 boards with Wi-Fi; the **global float32 CNN uses PSRAM** (enable it in board configuration).
- Arduino ESP32 core, TensorFlowLite_ESP32 / compatible TFLM library versions matching the model schema.
- Serial monitor: **115200 baud**.
- Exact board package/library versions require validation with the original research environment.

Arduino IDE: open each `.ino` in its matching sketch directory; make sure its matching `.h` files are in the **same directory**, and use the three nodes on the same network. Sketch directories have the same base name as their `.ino` file.

## Running the binary three-node experiment

1. Copy `config.h.example` to `config.h` in `node1`, `node2` and `node3`. Fill in Wi-Fi credentials locally, **never commit this file**. Record the IP shown by Node 2 and Node 3, and configure their addresses in the appropriate node configs.
2. Upload `node3/node3.ino` first (listener, port **12346**), then `node2/node2.ino` (listener, port **12345**), and finally `node1/node1.ino` (sender).
3. Node 1 reads each `X_test` window, executes `f1`, and forwards activations to Node 2. Node 2 executes `f2` and forwards to Node 3. Node 3 executes `f3`, scores the true label, and replies with the prediction. Replies return through Node 2 to Node 1.
4. After 606 unique, correctly sequenced windows, Node 3 prints `tp`, `tn`, `fp`, `fn`, and accuracy; Node 1 prints per-window round-trip timings and a summary. No 1.5-second artificial inter-sample delay is added.

### Binary TCP wire format (ESP32-S3 little-endian)

This deliberately keeps the original research packet layout, **without JSON**:

| Field | Type | Value | Bytes |
| --- | --- | --- | ---: |
| Chunk ID | `uint32_t` | 1–606 | 4 |
| Partition marker | `uint32_t` | 0 for f1→f2; 1 for f2→f3 | 4 |
| Intermediate activations | IEEE-754 `float32[]` | model output vector | 4 × count |

**Node 1 → 2:** 8 + 3072×4 = **12,296 bytes**.  
**Node 2 → 3:** 8 + 736×4 = **2,952 bytes**.

**Response (Node 3 → 2 → 1):** 4-byte chunk ID + 4-byte float32 positive-class probability = **8 bytes**.

The receiver uses a bounded read loop because TCP is a **byte stream**, not a message-oriented transport. One `read()` call is not guaranteed to receive a full packet. The implementation verifies expected message length, partition marker, sequence number, TFLM input/output types and sizes. Float32 payloads are sent raw; no JSON parsing, decimal serialization, or float quantization is performed. Endianness is assumed to match across these ESP32-S3 boards; other architectures need explicit serialization.

### What “latency” means here

- **Global CNN:** measured `Invoke()` time on the single device, without the artificial 1-second delay present in the original supplied sketch.
- **Node 1 DDSNN:** measured from just before `f1` input-copy/inference to receipt of Node 3's returned prediction via Node 2. This includes model execution, socket creation/transfer, network delay and the **round-trip reply**, so it is not identical to Node 3's one-way completion latency.
- **Node 3:** prints final accuracy and its own `Invoke()` mean.
- This one-window-at-a-time reference is **not a throughput-optimized pipeline**. Do not compare its timings directly to the published 102.45-ms completion-interval / 9.82-samples-per-second pipeline numbers.

For valid performance comparisons, use the same test examples and note the timing scope, firmware revision, Wi-Fi conditions, PSRAM configuration and board cores.

## Changes made relative to the supplied scripts

- Removed plaintext passwords and fixed private addresses; added local `config.h.example`.
- Replaced variable-length heap buffers and single-call TCP reads/writes with exact binary transfers and bounded timeouts.
- Removed hard-coded delay between samples.
- Added tensor type/length validation and ordered unique chunk-ID checks to avoid silently counting duplicates or malformed frames.
- Added a prediction acknowledgement back to Node 1 for reproducible same-clock round-trip timing.
- Kept the supplied original `model.h`, `sub_model_2.h`, `sub_model_3.h`, `X_test_data.h` and `true_labels.h` **byte-for-byte**.
- Preserved the supplied binary frame field order; response messages are a new evaluation aid and may produce different timing values from older firmware.

### Validation checklist

- [ ] Confirm all four models compile with the selected TFLM/Arduino versions.
- [ ] Confirm actual tensor dimensions in TFLM match the assumptions above.
- [ ] Run all 606 windows on global and distributed implementations.
- [ ] Compare **all 606 final predictions**, not just rounded aggregate accuracy.
- [ ] Report confusion matrix and accuracy for both implementations.
- [ ] Repeat and log timing trials with documented network conditions.
- [ ] Confirm clean public Git history before making DDSNN public.
