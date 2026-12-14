# Final four-class inference archive: review notes

## Latest replacement ZIP check — `Deployment_submodels_X_test_data -binary_4class(1).zip`

The author supplied another archive. **Its model tensors are internally compatible, but its active Arduino sketches are not wire-compatible end-to-end.** This supersedes the *preceding archive's* statement that all three active scripts used `chunkID + partition + payload`.

**Decoded from the three TFLite FlatBuffers:**

| File | Input | Output |
|---|---|---|
| `sub_model_1/sub_model_1/model.h` | `[1,100,3]` | `[1,48,32]` = 1,536 floats |
| `sub_model_2/sub_model_2/sub_model_2.h` | `[1,48,32]` | `[1,736]` |
| `sub_model_3/sub_model_3/sub_model_3.h` | `[1,736]` | `[1,4]` |

**Actual active .ino framing:**
- **Node1→Node2:** Node1 writes a 4-byte `payloadLen=6144`, then 1,536 float32 values; Node2 reads the same. These two match.
- **Node2→Node3:** Node2 writes a 4-byte `outBytes=2944` then 736 float32 values. Node3, however, reads 4-byte `chunkID`, 4-byte `pVal` then 736 float32 values. These do **not** match (2948 vs 2952 total bytes). The first 4 bytes of Node2's packet would be misinterpreted as a chunk ID.
- The alternative `delay_adjust_method_no_lz4_no_int8.txt` files for Node1 and Node2 use a **16-byte header** (`chunkID, partition, timestamp, length`); Node3 also does not implement this header.
- Data integrity: `X_test_data.h` has **181,800 values** (=606×300); `true_labels.h` has **606 labels**, from classes 0–3.
- The extracted Node1 output `48×32` remains different from the **48×64 (3,072 floats)** representative boundary described in Figure 6 / Section 4.5 of the published *Sensors* article. This cannot be resolved merely by adjusting the payload count; it represents a different exported model configuration.

**Research status:** The published hardware experiment is completed and validated. This audit identifies an incompatible *combination of archived source files*, not a problem with the published experimental findings. A correct GitHub release must either recover the exact mutually compatible published sketches or explicitly mark fixes as a later reconstruction. Never present the active three `.ino` files from this ZIP as a directly working pairwise pipeline unchanged.


## Author-supplied replacement archive checked: December 2026

**New source:** `Deployment_submodels_X_test_data -binary_4class.zip` (uploaded after `Inference measurement(1).zip`). This archive resolves the disputed Node 1 activation length: I decoded the actual **TensorFlow Lite FlatBuffer tensor shapes** embedded in all three C model headers.

| Submodel asset | Input tensor shape | Output tensor shape |
| --- | --- | --- |
| Node 1 `model.h` | `[1,100,3]` | **`[1,48,32]` = 1,536 float32 values** |
| Node 2 `sub_model_2.h` | **`[1,48,32]`** | `[1,736]` |
| Node 3 `sub_model_3.h` | `[1,736]` | **`[1,4]` four-class output** |

The `48×32 = 1,536` activation vector is **correct for these supplied model binaries**. The earlier paper/configuration figure `48×64 = 3,072` must not be substituted into these sketches. The actual training/export revision corresponding to each partition size should be documented separately; no evidence from the current attachment supports 3,072 for this model set.

**Wire format in this newly attached archive is consistent between all three sketches:** Node 1 sends `int chunkID + int partition(0) + 1536 float32` (6152 bytes); Node 2 receives exactly that structure, then sends `int chunkID + int partition(1) + 736 float32` (2952 bytes); Node 3 reads the same. **The previous claim of a Node 2 → Node 3 framing mismatch applies to a different earlier ZIP, not to this new attached version.**

**Remaining source issues in the newly attached Node 1 sketch:** the `MCU2_IP` string is missing a closing quote/semicolon; `MCU2_PORT` and `packet_send_delay` are referenced but not defined within the supplied sketch. Wi-Fi credentials are hardcoded in all three files. These are specific issues with the uploaded text, not evidence that the published research was not conducted. Before redistribution, create a sanitized corrected copy while preserving the author's source as provenance.


**Published hardware research verified:** [Bolat et al., Sensors 2025, 25(15), 4595](https://doi.org/10.3390/s25154595). The paper establishes that the four-class on-device evaluation was completed and validated. The compatibility findings below concern archived code variants, not whether the published experiment happened.

**Source examined:** user-provided `Inference measurement(1).zip` (December 2026). This is a **separate, later four-class experiment** and must **not** be conflated with the earlier **binary-classification** code in `evaluation/x_test_binary/`.

## Confirmed experiment components

- `Deployment_submodels_X_test_data -binary_4class/`: Node 1, Node 2 and Node 3 Arduino sketches, three float32 submodel headers, `X_test_data.h`, `true_labels.h`, and experimental fixed-delay scripts.
- `Global_CNN_quantized_int8/`: 4-class int8 baseline firmware, `model.h`, `X_test_data.h`, `true_labels.h`.
- `606` held-out evaluation windows; `100` timestamps × `3` axes per window; `181800` scalar input values.
- The Node 3 code evaluates **four output classes** (0–3), using `argmax` and a **4×4 confusion matrix**.
- The original Node 1 active sketch uses **30 ms** send pacing and sends `48×32 = 1536` float32 activation values to Node 2 (**6144 bytes**, excluding its 4-byte length prefix).
- Node 3 expects **736 float32** values after an 8-byte `chunk ID + partition marker` header, totaling **2952 bytes**.
- The alternate `delay_adjust_method_no_lz4_no_int8.txt` scripts have a **different 16-byte wire header**: `chunk_id | partition | t_send | byte_len`. These are experimental variants, not interchangeable with the active files.
- LZ4 source files are present but the identified delay scripts explicitly indicate **no LZ4 / no int8** in the partitioned path. The quantized CNN is a separate baseline.

## Critical mismatches requiring repair before deployment

1. **Different TCP frame formats in adjacent active files.** Active Node 1 sends `int32 payloadBytes + float32[1536]`; active Node 2 expects this length-prefixed input. Active Node 2 forwards `int32 payloadBytes + float32[736]`, while the supplied Node 3 expects `int32 chunkID + int32 pVal + float32[736]`. These two Node 2→3 formats are incompatible, and the final node cannot reliably associate predictions with true labels.
2. **Alternate delay experiment uses a third format.** The Node 1/Node 2 text variants send a 16-byte header plus activations. The supplied active Node 3 still expects an 8-byte header, so it cannot be mixed directly with those variants either.
3. **Different partition boundary from earlier binary archive.** This final four-class Node 1 code sends **1536 floats**, whereas the earlier staged `evaluation/x_test_binary/` expects **3072**. They are different trained model/export configurations and cannot share one hard-coded protocol or parameter count.
4. **Four-class output.** The earlier evaluation branch uses a one-float sigmoid and binary confusion counts; final four-class firmware needs four output scores and a 4×4 confusion matrix.
5. **Unsafe credentials.** Wi-Fi credentials and site-specific IPs occur in original Arduino code and historical Git commits. Do not publish original source or Git history unchanged. Rotate affected credentials.
6. **Latency comparability.** The quantized baseline currently includes a `delay(1000)` outside `Invoke()`; inference-only measurements exclude that delay, but wall-clock throughput measurements would not. Also distinguish per-node compute time, end-to-end sample latency, and pipeline completion interval.
7. **Prediction integrity.** Use strict `readExact` / `writeExact` framing, correct length and class dimension checks, unique chunk IDs and bounds-checked label indexing. Never score a sample by an unrelated fabricated ID.

## Recommended authoritative public organization

Keep the archive small and transparent:

```text
evaluation/
  x_test_binary/          # early binary-classification reference (retain, label explicitly)
  x_test_4class/          # FINAL 4-class version; add after harmonizing code and model headers
    node1/
    node2/
    node3/
    quantized_cnn/
    README.md
```

The **final 4-class code/model assets have not yet been committed to this repository**. This note is an audit of the supplied ZIP and a specification for safely producing a compatible, validated implementation. Do not report the protocol conflict as resolved until the actual code has been harmonized and tested on hardware.

## Why the fixed X_test is central to accuracy evaluation

Initial live inference uses real industrial pump vibration data to establish feasibility. For a controlled deployment comparison, deploy the exact held-out `X_test` input windows used to evaluate the trained original model and keep the same labels, ordering and preprocessing. This tests whether inference across distributed f1 → f2 → f3 reproduces the original predictions, not merely whether the live pump is running. The labels must **not** be used to train or adapt model weights during inference.

See [companion recorded pump vibration dataset](https://github.com/Airnazar/PredictiveMaintenance_Vibration_WaterPump_2025-v1.0-).
