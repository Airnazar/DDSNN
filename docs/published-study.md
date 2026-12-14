# Published research — source of truth

**Published and experimentally validated:** Y. Bolat, I. Murray, Y. Ren and N. Ferdosian, “Decentralized Distributed Sequential Neural Networks Inference on Low-Power Microcontrollers in Wireless Sensor Networks: A Predictive Maintenance Case Study,” *Sensors*, **25**(15), 4595, 2025. [https://doi.org/10.3390/s25154595](https://doi.org/10.3390/s25154595).

**The experiments were actually conducted on ESP32-S3 hardware and evaluated on a real wireless sensor network.** They are not proposed experiments. The distinction between *published experiments* and *later repository refactoring or code maintenance* is essential; the latter does not invalidate or replace reported results.

## Primary four-class classification task

Four classes derived from real industrial water-pump vibration data:

1. Normal vibration
2. Low-intensity abnormal vibration
3. Medium-intensity abnormal vibration
4. High-intensity abnormal vibration

The companion [published pump vibration dataset](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-) additionally contains a motor-off data category, which should not be confused with the four output classes.

### Accuracy (published Table 2)

| Model | Four-class accuracy | Precision | Recall | F-score |
| --- | ---: | ---: | ---: | ---: |
| Original LeNet (float32) | **98.84%** | 98.58% | 98.55% | 98.65% |
| DDSNN (float32; 3 MCUs) | **98.84%** | 98.58% | 98.55% | 98.65% |
| Quantized int8 LeNet | **97.19%** | 96.64% | 97.72% | 97.08% |

The published analysis states that DDSNN produced identical predictions to the unpartitioned LeNet in this classification task. The paper additionally reports a binary-classification experiment (DDSNN and baseline 99.01%) as a separate scenario, but **the four-class evaluation is the primary implementation documented here**.

## On-device evaluation methodology

The original proof of feasibility included **real sensor measurements on an industrial water pump**. For controlled comparison of deployed predictions, the exact **held-out test windows** from the trained model's offline evaluation were stored on-device as `X_test_data.h`; the original labels are stored in `true_labels.h`. Each test window has 100 readings × three accelerometer axes (300 float32 inputs). The 606 test windows were replayed through the original, partitioned and quantized implementations.

The same fixed inputs and labels permit consistent model-to-model comparison and isolate deployment effects. This is **inference only**: the deployed network does not train on `X_test` or update its learned parameters during the experiment. Real pump sensing and controlled test-set replay answer complementary questions: application feasibility versus reproducible inference accuracy.

## Communication protocol and architecture

Three submodels **f1 → f2 → f3** run on separate ESP32-S3 MCUs and send **raw float32 binary activations** over Wi-Fi/TCP. Binary serialization avoids the overhead of stringifying thousands of float values as JSON. The packet format includes the fields needed to track samples and partitions; historical source variants use differing framing schemes. A copied sketch must match the packet format of its downstream counterpart.

The paper describes 3,072 float32 activations from Node 1 to Node 2 and 736 from Node 2 to Node 3 in its representative partition. A later uploaded Arduino experiment variant has an active Node 1 output of 1,536 floats; **do not assume these are bit-identical model exports without verifying them**.

## Published performance (Section 6)

| Metric | Published value |
| --- | ---: |
| Non-partitioned float32 LeNet comparative inference metric | 220.15 ms |
| Int8 quantized comparative inference metric | 111.31 ms |
| DDSNN TCP flow control pipeline completion interval | 133.13 ms |
| DDSNN fixed-delay pipeline completion interval | **102.45 ms** |
| TCP flow-control 606-sample total | 80.145 s |
| Fixed-delay 606-sample total | **61.676 s** |
| Fixed-delay measured throughput | **9.82 samples/s** |

**Terminology:** The paper refers to the 102.45-ms pipeline result as latency in its comparison, but Section 6.2 distinguishes pipelined throughput from single-sample end-to-end latency. In this repository we label this as the *pipeline completion interval* and preserve the paper's reported figures without silently redefining the experiment.

## Code provenance

- Final four-class materials supplied by the author: `Inference measurement(1).zip` (three submodel Arduino sketches and exported headers; `X_test`; four-class labels; quantized baseline; and timing variants).
- The original code represents **completed research**, and is being organized for public reproducibility, not redeveloped as a new unperformed experiment.
- The uploaded archive includes adjacent experimental variants with incompatible binary headers. Preserve original/sanitized versions and identify any compatibility fixes as separate post-publication revisions. A code refactor is **not** automatically the exact compiled firmware used for a published run.
- The GitHub repository contains hard-coded historical Wi-Fi credentials, so its legacy history cannot be exposed publicly without credential rotation and complete history sanitization. 

## Citation (BibTeX)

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
