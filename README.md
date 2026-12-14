# Decentralized Distributed Sequential Neural Network (DDSNN)

**Yernazar Bolat · Iain Murray · Yifei Ren · Nasim Ferdosian**

We developed and experimentally validated a three-node, decentralized sequential neural-network inference framework running on ESP32-S3 microcontrollers over Wi-Fi. Our case study uses real vibration measurements from an industrial water pump to investigate edge intelligence for predictive maintenance.

**Published paper:** Y. Bolat, I. Murray, Y. Ren and N. Ferdosian, “Decentralized Distributed Sequential Neural Networks Inference on Low-Power Microcontrollers in Wireless Sensor Networks: A Predictive Maintenance Case Study,” *Sensors* 2025, **25**(15), 4595. [DOI: 10.3390/s25154595](https://doi.org/10.3390/s25154595).

## Source organization

We organize our source according to the actual research workflow, using the original project folders:

1. **[data_collection/](data_collection/)** — sensor acquisition and Python receiver.
2. **[Model_training/](Model_training/)** — feature analysis, global CNN training, quantization and model partitioning.
3. **[Deployment_CNN_global/](Deployment_CNN_global/)** — single-device **four-class float32 X_test evaluation sketch**, using the same four-class labels as DDSNN ([source and model-header instructions](Deployment_CNN_global/README.md)). The original four-class float32 `model.h` export must be supplied to replace the older binary header.
4. **[Global_CNN_X_Test_quantized_int8/](Global_CNN_X_Test_quantized_int8/)** — on-device quantized CNN comparison.
5. **[Deployment_submodels/](Deployment_submodels/)** — ESP32-S3 Arduino implementation for our three sequential submodels, plus frozen evaluation inputs and labels.

### DDSNN four-class evaluation

```text
X_test  (606 windows × 100 readings × 3 axes)
                    |
         Node 1: f1, 300 → 3072
                    |
             binary float32 TCP
                    v
         Node 2: f2, 3072 → 736
                    |
             binary float32 TCP
                    v
         Node 3: f3, 736 → 4 classes
                    |
           predictions and accuracy
```

We transmit intermediate activations as **raw binary float32 arrays**, rather than JSON. Each TCP packet carries an 8-byte chunk ID/partition header and a fixed tensor payload. The first partition transmits 3,072 floats (12,288 bytes); the second transmits 736 floats (2,944 bytes).

We originally used **live vibration readings from a real industrial pump** to demonstrate the application. For precise and repeatable on-device accuracy comparisons, we then replayed the **same held-out `X_test` examples** used in offline trained-model evaluation: 606 windows with 300 input values each. Labels were used to score the output, never to retrain model weights during deployed inference.

**Companion dataset:** [Accelerometer-based Motor Vibration Dataset](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-). The four model output classes are normal vibration and low-, medium-, and high-intensity abnormal vibration.

### Published results

| Configuration | Four-class accuracy |
| --- | ---: |
| Original CNN, float32 | **98.84%** |
| DDSNN, three ESP32-S3 nodes, float32 | **98.84%** |
| Quantized CNN, int8 | **97.19%** |

Our fixed-delay pipeline processed 606 windows in **61.676 s (9.82 samples/s)**; the TCP flow-control run took **80.145 s (7.56 samples/s)**. The 102.45-ms comparison figure describes the average interval between completed pipeline results, not isolated end-to-end latency.

### Arduino configuration

Open `Deployment_submodels/sub_model_1/sub_model_1/sub_model_1.ino`, `sub_model_2/sub_model_2/sub_model_2.ino`, and `sub_model_3/sub_model_3/sub_model_3.ino` in Arduino IDE with their matching model headers. Copy each `config.h.example` to `config.h` locally, set the Wi-Fi network and node IPs, and flash Node 3, Node 2, then Node 1. The experimental code uses fixed float32 tensor sizes and checks TCP packet boundaries.

The original experiment was completed and validated for our published paper. The source here is a consolidated, simplified, single-source evaluation variant that removes the later reverse raw-data paths from Node 2 and Node 3.

**Model headers:** The exact Node 1 `sub_model_1.h` and four-class Node 3 `sub_model_3.h` from the author's saved export archive still need to be copied into their respective sketch folders; these two files are not yet present in the GitHub tree. The other model/test headers are included. We should not publish the repository as a standalone compilable release until all headers are present.

**Security:** Historic Git commits contain Wi-Fi credentials. Rotate affected passwords and sanitize Git history before making this repository public.
