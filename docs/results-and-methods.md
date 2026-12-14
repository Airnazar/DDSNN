# Evaluation results and measurement interpretation

The following figures were recorded in the associated master's research work. They are **research-reported** until the final scripts and log files are assembled into a fully reproducible release.

## Classification accuracy

| Model | Binary | Multi-class |
| --- | ---: | ---: |
| Unpartitioned float32 CNN | 99.01% | 98.84% |
| Three-node DDSNN float32 | 99.01% | 98.84% |
| Quantized CNN comparison | 98.68% | 97.19% |

Classification accuracy and computational speed should be reported separately. The model output mapping and input splits must be matched before comparing code versions.

## Throughput / pipeline completion interval

Reported average intervals between completed predictions in the comparative evaluation:

| Configuration | Interval per completed prediction |
| --- | ---: |
| DDSNN (pipeline) | 102.45 ms |
| Unpartitioned float32 baseline | 220.15 ms |
| Quantized baseline | 111.31 ms |

The reciprocal of an interval in seconds gives approximate **steady-state throughput**. A pipeline with multiple samples in flight can have a short completion interval while each individual sample experiences a longer end-to-end latency.

## Transport evaluation over 606 windows

| Three-node communication approach | Total for 606 windows | Throughput |
| --- | ---: | ---: |
| TCP flow-control method | 80.145 s | 7.56 samples/s |
| Fixed-delay method | 61.676 s | 9.82 samples/s |

The fixed-delay experiment used a tuned **30 ms delay**. Throughput results from different configurations or test protocols should not be combined into a single unmatched speed claim.

## End-to-end sample latency

A separate 50-sample latency experiment reported:

| Transport setting | Average end-to-end latency |
| --- | ---: |
| Fixed-delay | 338.7 ms |
| TCP flow-control | 572.6 ms |

**Do not label the 102.45 ms pipeline completion spacing as single-sample end-to-end latency.**

## Implementation facts recorded in research

- Three ESP32-S3 nodes execute sequential segments; Node 2 was the computational bottleneck in the reported implementation.
- Reported approximate per-node compute times: Node 1 **26 ms**, Node 2 **80 ms**, Node 3 **2.65 ms**.
- Reported tensor arenas: Node 1 **60 KB**, Node 2 **60 KB**, Node 3 **32 KB**.
- Reported floating point mode: **float32** for the partitioned architecture; quantized int8 is a comparison baseline.
- These are experiment-specific measurements rather than guaranteed values for every firmware revision.

## Missing supporting artifacts

For rigorous reproduction, the project still needs the exact evaluation-ready trained model files/headers, train/test split indices and class mapping, final firmware for each communication mode, final Arduino/TFLM dependency versions, scripts for timing analysis, and unmodified results logs. A notebook's saved output should not be treated as a substitute for a reproducible experimental protocol.
