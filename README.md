# DDSNN — Published Decentralized Distributed Sequential Neural Network Research

**Research implementation and development archive** | Yernazar Bolat

**Peer-reviewed, published and experimentally validated research:** Bolat, Y.; Murray, I.; Ren, Y.; Ferdosian, N. *Decentralized Distributed Sequential Neural Networks Inference on Low-Power Microcontrollers in Wireless Sensor Networks: A Predictive Maintenance Case Study.* **Sensors** 2025, 25(15), 4595. https://doi.org/10.3390/s25154595

In our research, we investigated **decentralized, sequential, layer-partitioned deep neural network inference** across low-power microcontrollers connected by a wireless sensor network (WSN). Our objective was to execute a floating-point neural network on resource-constrained devices without relying on aggressive model compression or a centralized inference coordinator.

**Application:** vibration-based anomaly detection and predictive maintenance of an industrial water pump.

> **Important experiment distinction (December 2026):** The reviewed [final four-class inference ZIP](docs/final-four-class-inference-review.md) contains an additional, more recent **4-class** dataset/model family, a 4×4 confusion matrix and an int8 baseline. The currently staged [binary X_test evaluation](evaluation/x_test_binary/README.md) uses an **earlier two-class model**, and **must not** be used to reproduce four-class accuracy. The final uploaded Node 1/2/3 sketches also have a packet-format mismatch; see the audit before assembling a runnable release.

## Primary published multi-class experiment

**The definitive accuracy experiment is four-class vibration classification**: normal, low, medium and high induced vibration. The paper reports **98.84% accuracy for both original float32 LeNet and deployed three-node DDSNN**, compared with **97.19% for the int8 baseline**. These are results of **completed, validated experiments**, not expected outputs from a proposed future test.

The original dataset came from physical pump measurements. During controlled *on-device* evaluation, the same held-out `X_test` examples used in the trained model's offline assessment were fed to the deployed models, enabling exact prediction comparison and fixed reference labels. This is not training on test data: model weights remain fixed during inference.

**Source archive:** User-provided `Inference measurement(1).zip` includes the actual four-class Arduino sketches, f1/f2/f3 model headers, held-out evaluation examples, four-class labels and int8 baseline. [Four-class inference integration and source manifest](docs/final-four-class-inference-review.md) documents the archived firmware and packet variants. The earlier two-class material is retained strictly as developmental history.

## Research workflow

1. **Acquire vibration data:** ADXL345 accelerometer interfaced with an ESP32-S3; 100 Hz sampling, 100 readings per 1-second window, three acceleration axes.
2. **Prepare and analyze data:** process recorded time windows and evaluate candidate neural architectures.
3. **Train global CNN:** train the unpartitioned float32 network and evaluate on held-out data.
4. **Explore neural-network partitioning:** evaluate Sequential API and Functional API approaches, then form three sequential submodels.
5. **Establish baselines:** run unpartitioned float32 and quantized int8 CNN inference on a microcontroller.
6. **Deploy distributed inference:** map the three submodels to three ESP32-S3 nodes; forward intermediate activations over Wi-Fi.
7. **Validate inference:** run the same held-out `X_test` windows through baseline and distributed implementations and compare predictions/accuracy.
8. **Evaluate communication and application performance:** assess latency, throughput and binary/multi-class vibration anomaly detection.

Detailed evidence, available source locations and missing artifacts are distinguished in [development-stages.md](docs/development-stages.md).

## System architecture

```text
Accelerometer / X_test window (100 samples × 3 axes)
                  |
                  v
       ESP32-S3 Node 1: f1
          Conv1D + pooling
                  |
             activations
                  v
       ESP32-S3 Node 2: f2
      remaining feature layers
                  |
             activations
                  v
       ESP32-S3 Node 3: f3
       classification output
```

Nodes execute **sequentially** according to a predetermined route; this is not peer discovery, fault-tolerant rerouting or parallel execution of a single sample. Pipeline throughput and end-to-end latency are distinct measurements.

## Reported research results

| Evaluation | Reported result |
| --- | --- |
| Binary accuracy: DDSNN / float32 baseline | **99.01% / 99.01%** |
| Binary accuracy: quantized comparison | **98.68%** |
| Multi-class accuracy: DDSNN / float32 baseline | **98.84% / 98.84%** |
| Multi-class accuracy: quantized comparison | **97.19%** |
| Reported inter-arrival/throughput metric: DDSNN | **102.45 ms per completed inference** |
| Corresponding nonpartitioned float32 baseline metric | **220.15 ms** |
| Corresponding int8 baseline metric | **111.31 ms** |
| 606-sample pipeline run, TCP flow control | **80.145 s total; 7.56 samples/s** |
| 606-sample pipeline run, fixed-delay configuration | **61.676 s total; 9.82 samples/s** |

**Measurement caution:** The ~102.45 ms figure reflects pipeline completion spacing/throughput and **must not be described as the end-to-end latency of one sample**. Separate end-to-end latency trials reported higher values (see [results-and-methods.md](docs/results-and-methods.md)). These figures are taken from the associated research work and are not all independently reproducible from the files currently on `main`.

> **Architecture verification from the author's final multi-source `Additional setup.zip`:** Node 1 exports **48×64 = 3,072 float32 values**, Node 2 receives 3,072 and exports 736, matching the article's partition boundaries. The supplied Node 3 model, however, has **one binary output rather than four**. See [Additional-setup source audit and single-source simplification](docs/additional-setup-architecture.md). Its reverse raw-data paths from Nodes 2 and 3 will not be included in the minimal evaluation. This does not dispute the published four-class validation; the matching four-class model export is a separate artifact to identify.

## Four-class source code and experimental evidence

**[Four-class, single-source X_test evaluation (Arduino sketches)](evaluation/four_class_x_test/README.md)** — a reduced three-node source reconstruction based on our final 3,072 → 736 partition and four-class output. I removed the reverse raw-data paths introduced for the later multi-source experiment.

The model and held-out test-data headers required to compile this reconstruction are packaged in the author-provided **final release ZIP**; they are **not yet all available in this GitHub branch**. The resulting code has not been independently rebuilt and executed after combining exported partition models from different saved archives. Our **published hardware experiment and results remain completed and validated**.

- [Published study, methodology and citation](docs/published-study.md)
- [Final-source provenance and compatibility review](docs/additional-setup-architecture.md)
- [Earlier two-class demonstration (development archive)](evaluation/x_test_binary/README.md)
- [Real pump vibration dataset](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-)

## Code and data

### Code currently present on `main`

- [data_collection/](data_collection/) — ADXL345/ESP32-S3 collection sketch and a Python FastAPI receiver.
- [Feature Analysis.ipynb](Feature%20Analysis.ipynb) — exploratory feature analysis.
- [Model_training/](Model_training/) — global CNN, int8 quantization, Sequential/Functional API partitioning notebooks, and an LSTM autoencoder exploration.
- [Deployment_CNN_global/](Deployment_CNN_global/) — early single-device float32 deployment.
- [Global_CNN_X_Test_quantized_int8/](Global_CNN_X_Test_quantized_int8/) — quantized on-device test-data evaluation.
- [Quantized_small_model.ipynb](Quantized_small_model.ipynb) — an additional copy of a quantization notebook.
- [dataset_last.zip](dataset_last.zip) — historical dataset archive; consult the dedicated dataset repository for published dataset categories and descriptions.

### Historical code not present on current `main`

Earlier Git revisions include `Deployment_submodels/` (Node 1/2/3) and `Evaluation with X_test_data/` (global and distributed `X_test` evaluation sketches). The supplied **binary** `X_test` version has now been recreated as a separate, credential-free revised experiment in [`evaluation/x_test_binary/`](evaluation/x_test_binary/). Historical originals are retained in Git history but are not safe to publish without full history cleaning. See [release-and-security.md](docs/release-and-security.md).

## Related dataset repository

**[Accelerometer-based Motor Vibration Dataset for Deep Neural Network Anomaly Detection](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-)**

The companion repository hosts five recorded operating conditions: motor off, normal, and three induced vibration intensity levels (low, medium and high). The dataset's `README.md` documents the 100 Hz ADXL345 collection setup and CSV format. The experimental classification datasets/splits used for a particular model evaluation are subsets or transformations of these measurements; do not assume all five recording categories were used as model output classes.

## Documentation

- [Development stages and evidence](docs/development-stages.md)
- [Evaluation results and measurement definitions](docs/results-and-methods.md)
- [Reproducibility and repository map](docs/reproducibility.md)
- [Public-release checklist and security](docs/release-and-security.md)

## Citation

If using this code or dataset, please cite the corresponding peer-reviewed paper once its full bibliographic details and DOI are confirmed. **Citation:** Y. Bolat, I. Murray, Y. Ren, and N. Ferdosian, “Decentralized Distributed Sequential Neural Networks Inference on Low-Power Microcontrollers in Wireless Sensor Networks: A Predictive Maintenance Case Study,” *Sensors*, vol. 25, no. 15, article 4595, 2025. DOI: [10.3390/s25154595](https://doi.org/10.3390/s25154595).

## Reproduction scope

The published results were obtained in real Wi-Fi/ESP32-S3 experiments. Code organization and any sanitized or corrected release variants are downstream engineering changes and should **not** be mistaken for the exact original firmware unless explicitly marked. The currently staged `evaluation/x_test_binary/` contains the earlier **binary classifier**, not the published four-class evaluation; follow the [four-class source audit](docs/final-four-class-inference-review.md) for the definitive source archive while a public-friendly four-class source layout is prepared.

## License

**No open-source software license has yet been selected.** Public visibility does not, by itself, grant permission to reuse or redistribute the code.
