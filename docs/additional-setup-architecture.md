# Additional setup: confirmed 3,072-float partition (author's latest source)

**Source:** author-supplied `Additional setup.zip`, inspected December 2026. This is the **multi-source extension** of the published DDSNN idea: Node 1 performs `f1`, Node 2 performs `f2`, and Node 3 performs `f3`; Nodes 2 and 3 can additionally send their own locally collected raw windows back to Node 1 for inference. **Those reverse raw-data paths are NOT required for the requested single-source `X_test` demonstration.**

## Actual decoded TFLite tensors

| Model header | Input | Output | Interpretation |
| --- | --- | --- | --- |
| `sub_model_1/sub_model_1/sub_model_1.h` | `[1,100,3]` | **`[1,48,64]`** | **3,072** float32 activations |
| `sub_model_2/sub_model_2.h` | **`[1,48,64]`** | `[1,736]` | 736 float32 activations |
| `sub_model_3/sub_model_3/sub_model_3.h` | `[1,736]` | **`[1,1]`** | **Binary sigmoid** output |

These values were extracted from the FlatBuffer tensor metadata, not inferred from `#define` statements. The first partition matches the **48×64 / 3,072 floats** described in the published *Sensors* article. **However, the attached third model has one output, not four.** This particular three-model set is a **binary classifier**, even though the paper also reports completed and validated four-class experiments. A four-class Node 3 model from a different archive must not simply be substituted without verifying that all three partitions were generated from the same trained network.

## Communication and implementation in the multi-source sketches

- **Node1 → Node2:** persistent TCP, 8-byte header `int32 chunk_id, int32 partition_marker` plus `3072×4 = 12288` activation bytes (**12,296 bytes total**).
- **Node2 → Node3:** persistent TCP, 8-byte header plus `736×4 = 2944` activation bytes (**2,952 bytes total**).
- Node 1 uses `INTERMEDIATE_SIZE (48*64)`; Node 2 uses `INPUT_SIZE (48*64)`, `OUTPUT_SIZE 736`.
- `node1_data.h`, `node2_data.h`, `node3_data.h` each contain 202 windows; this is a three-source extension totaling 606 windows, **not** the same allocation as a single Node 1 holding all 606 `X_test` examples.
- Node 1's two `WiFiServer` instances (`RAW_PORT_2`, `RAW_PORT_3`) and Node 2's raw-data client are reverse data-acquisition paths. Remove them for the single-source benchmark.
- `Raw_data_sending_delay/` is a separate exploratory measurement utility; it is unnecessary for the requested single-source implementation.
- The attached Node 3 sketch appears to expect a `1-byte header + 736 floats` from a new client connection, then evaluates a binary sigmoid and attempts a return connection. **This is incompatible with Node 2's active persistent 8-byte header + 736-float stream.** It should not be copied unchanged as the downstream receiver in the simplified code.

## Correct single-source design to derive

```text
                  exactly the held-out X_test windows
                                |
                       Node 1: f1, [1,48,64]
                                |
                     binary TCP: 8 + 3072*4
                                |
                       Node 2: f2, [1,736]
                                |
                     binary TCP: 8 + 736*4
                                |
                       Node 3: f3
                                |
                       prediction / label check
```

**Remove:** Node 2→Node 1 raw upload, Node 3→Node 1 raw upload, per-node `202` input streams, reverse raw servers, and the separate raw transfer timer.

**Retain:** actual matching 3,072 and 736 tensor boundaries, the model initialization/arena requirements after validation, the fixed routing Node 1→Node 2→Node 3, persistent binary TCP, chunk identification, and the frozen held-out `X_test` evaluation principle.

## Relationship to the published four-class results

The **published four-class experiment is real and validated** (98.84% DDSNN accuracy). But this *particular* additional-setup archive does **not** contain a four-class output model. To publish executable source faithfully reproducing that exact four-class result, locate the **co-trained four-class** `f1/f2/f3` model export and corresponding data/labels, or independently verify a generated four-class partition against the original full CNN on every test sample. A 3,072-dimensional interface alone is not sufficient to establish that model weights match the four-class study.

## Release safety

The uploaded sketches contain historical Wi-Fi passwords and network addresses. Do not publish the original archive or old Git history unchanged. Sanitize firmware copies, rotate affected credentials and remove secrets throughout public history.
