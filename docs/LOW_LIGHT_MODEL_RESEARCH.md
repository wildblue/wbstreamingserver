# Low-light enhancement model research (Issue #30)

**Status:** Preliminary research; no model selected for production  
**Updated:** 2026-12-15  
**Parent:** [Issue #29 — low-light enhancement and A733 NPU](https://github.com/wildblue/wbstreamingserver/issues/29)  
**Work package:** [Issue #30 — model, license and dataset benchmark](https://github.com/wildblue/wbstreamingserver/issues/30)

## Executive finding

Do not adopt the commonly suggested official Zero-DCE or Zero-DCE++ repositories for a redistributable commercial product without a separate written license grant. Their official project READMEs explicitly restrict the implementation to academic/non-commercial use. This is a material product constraint, not a technical detail.

The strongest currently verified permissive-code baseline is the official Retinexformer implementation (MIT-licensed source). However, the license for each pretrained checkpoint must be verified independently, and its transformer-based architecture is not yet demonstrated to fit a low-latency A733 camera pipeline. Treat it as a quality/reference baseline, not the assumed embedded winner.

A small MIT-licensed third-party Zero-DCE reimplementation exists, but it is not the official implementation and its checkpoint provenance/redistribution terms are not yet established. It is a candidate for code review and reproducible retraining, not a cleared dependency.

No pretrained weights or datasets should be committed to this repository until their provenance and redistribution terms are established.

## Candidate comparison

| Candidate | Source / model characteristics | Code licence finding | Weight licence finding | Current disposition |
|---|---|---|---|---|
| Official Zero-DCE | Lightweight zero-reference curve estimation; attractive for edge deployment and low dependency footprint | Official repository says academic research only / CC BY-NC 4.0 | Must be assessed separately; no commercial clearance inferred | Exclude from redistributable product absent written permission |
| Official Zero-DCE++ | More compact depthwise/pointwise design than original Zero-DCE; designed for efficient inference | Official repository says academic research only / CC BY-NC 4.0 | Must be assessed separately; no commercial clearance inferred | Exclude from redistributable product absent written permission |
| Retinexformer | One-stage Retinex illumination modelling plus illumination-guided transformer restoration; strong quality/reference candidate | Official source repository has MIT `LICENSE.txt` | Checkpoint terms are not automatically established by source-code MIT licence; verify Hugging Face model card and each file's provenance before use | Keep as quality baseline; likely not first embedded candidate without latency/memory evidence |
| Third-party MIT Zero-DCE reimplementation (bsun0802) | Reimplementation of curve-estimation approach; possible small CPU baseline | Repository README states MIT | Checkpoint provenance and weight licence require independent review; source licence alone is insufficient | Review code, reproduce training, and generate our own weights before any adoption |
| Classical gamma / CLAHE | Deterministic non-neural baselines; low compute and useful safety fallback | Implemented independently in project code; review OpenCV dependency/licence already used by project | Not applicable | Mandatory baseline and runtime fallback |

### Source references

- Official Zero-DCE repository and its non-commercial restriction: https://github.com/Li-Chongyi/Zero-DCE
- Official Zero-DCE++ repository and its non-commercial restriction: https://github.com/Li-Chongyi/Zero-DCE_extension
- Retinexformer official source and MIT licence: https://github.com/caiyuanhao1998/Retinexformer
- Retinexformer licence file: https://github.com/caiyuanhao1998/Retinexformer/blob/master/LICENSE.txt
- Third-party MIT Zero-DCE reimplementation: https://github.com/bsun0802/Zero-DCE
- Retinexformer paper: https://arxiv.org/abs/2303.06705
- Zero-DCE++ paper: https://arxiv.org/abs/2103.00860

## Dataset candidates and restrictions

| Dataset | Useful property | Current licence / provenance assessment | Intended use |
|---|---|---|---|
| LOL-v1 | Paired low-/normal-light still images; useful for basic exposure and colour comparisons | Original distribution terms must be checked; a mirror or benchmark paper citation is not a redistribution licence | Evaluation only after source terms are confirmed |
| LOL-v2 real | More challenging paired real-captured scenes; public mirror reports 689 train and 100 test pairs | A Hugging Face mirror labels its copy Apache-2.0, but its card says the data was sourced from Google Drive and a third-party collection. Do not treat that mirror label as authoritative permission for the original source | Evaluation only; retain exact source and terms in experiment manifest |
| SID (See-in-the-Dark) | Raw short-exposure night images with long-exposure references; useful for sensor-noise research | Dataset site describes the data but no clear commercial redistribution grant was established in this review | Optional research evaluation; avoid republishing |
| SDSD | Dynamic paired low-light/normal-light video; particularly relevant for temporal flicker and motion stability. Official repo describes 70 indoor and 80 outdoor video pairs | Official repository points to hosted downloads but no explicit dataset licence was found in the reviewed material | Request/confirm terms before use; no redistribution |

References:
- LOL-v2 mirror card: https://huggingface.co/datasets/okhater/lolv2-real
- SID project page: https://cchen156.github.io/SID
- SDSD official repository: https://github.com/JIA-Lab-research/SDSD

**Dataset policy:** Record the exact download origin, version/hash, split, usage terms and any attribution requirements. Keep dataset files outside Git. Do not upload sample frames or test clips to public CI artifacts unless the dataset terms explicitly allow redistribution.

## Benchmark protocol

The benchmark must distinguish image quality from suitability for real-time video. A model that brightens still images but flickers, smears motion or exceeds the frame budget is not acceptable.

### 1. Baselines and input contract

- Gamma-only baseline with fixed gamma values selected before the test.
- CLAHE baseline with fixed, documented tile and clip settings.
- Candidate learned models only after code and weight licensing review.
- Use the same decoded RGB input for every candidate. Define channel order, pixel range, bit depth, resize/interpolation policy and colour space explicitly.
- Preserve the original captured frame. Enhancement must produce a separate output buffer; it must never overwrite raw capture data.
- Evaluate at 640x480, 1280x720 and 1920x1080 where supported. Record any model-specific downscaling and upscaling.

### 2. Image-quality measures

For paired reference data:
- PSNR and SSIM, reported per-image and as dataset aggregates.
- Colour error (for example Delta E in a documented colour space) where colour references are reliable.
- Edge/detail retention and saturation clipping checks.

For unpaired real scenes:
- NIQE and BRISQUE may be reported as secondary indicators, not as sole quality scores.
- Include blinded human comparison for noise, shadow visibility, colour fidelity, halos, clipped highlights and naturalness.
- Explicitly inspect dark noise amplification and bright-light transitions.

### 3. Video and temporal stability

Use the paired dynamic sequences from SDSD if dataset terms permit, plus deterministic synthetic clips with controlled brightness ramps, motion, and exposure transitions.

Measure:
- Frame-to-frame luminance and chroma variation in static regions.
- Temporal warping error using motion-compensated adjacent frames.
- Flicker around moving edges and bright/dark boundaries.
- Motion smear, ghosting and detail loss.
- Scene-cut recovery and exposure-transition behaviour.

A still-image score cannot substitute for this section.

### 4. Performance and resource measurements

Record on each test device:
- Model file size and runtime memory high-water mark.
- Warm-up time and per-frame p50/p95/p99 latency.
- Sustained throughput and dropped/late frames over at least a 10-minute run.
- CPU utilisation, NPU utilisation where observable, temperature and throttling.
- End-to-end capture-to-encoded-frame latency, not just isolated inference time.

Engineering budgets to test (not claims of current performance):
- 30 fps: 33.3 ms total frame interval.
- 60 fps: 16.7 ms total frame interval.
- Enhancement must be optional and bounded; on overload, bypass or drop enhancement work rather than blocking the live-stream path.

### 5. Reproducibility

Each run must record:
- Git commit, model source commit, model file SHA-256, runtime and compiler versions.
- Dataset source, licence/terms, split and file hashes.
- Input dimensions, pixel format, preprocessing and output conversion.
- Device/SoC, OS/kernel, CPU governor, NPU driver/runtime versions.
- Full metrics CSV, logs, benchmark command and test-sequence manifest.

Do not publish performance numbers without the device and exact model/runtime details.

## A733 NPU implications

Allwinner advertises a 3 TOPS NPU for the A733 family, but TOPS alone says nothing about whether a particular model can be deployed efficiently.

Radxa documents A733/T527 model execution through NBG files and VIPLite. The board image must provide a matching kernel VIP driver and userspace runtime. Validate the exact board image and library ABI before writing the adapter. Keep CPU and bypass modes working when the NPU is absent.

References:
- Allwinner A733 specifications: https://www.allwinnertech.com/index.php?a=index&c=product&id=139
- Radxa A733/T527 `vpm_run` documentation: https://docs.radxa.com/en/cubie/a7z/app-dev/npu-dev/cubie-vpm-run

## Recommendation and next experiment

1. Keep gamma and CLAHE as deterministic baselines and safe fallback.
2. Use Retinexformer as an openly licensed *code* quality reference, but do not assume its checkpoints are redistributable or that its architecture fits the embedded latency budget.
3. Audit the third-party MIT Zero-DCE reimplementation and reproduce its weights from permitted training data if its code is sound. This may provide a smaller CPU/NPU conversion candidate than a transformer.
4. Exclude official Zero-DCE/Zero-DCE++ weights and source from a commercial redistributable build unless written permission is obtained.
5. Before model selection, run the protocol above on a representative video set and then on the actual A733 board. No model is selected yet.

This document is preliminary research. It does not claim that low-light enhancement is implemented, that any model is real-time, or that A733 NPU inference works.

## License-source recheck — 2026-12-14

The upstream repository pages were rechecked during this refresh:

- The official [Zero-DCE README](https://github.com/Li-Chongyi/Zero-DCE) states that its implementation is for non-commercial use and identifies the Attribution-NonCommercial 4.0 terms. The official [Zero-DCE++ README](https://github.com/Li-Chongyi/Zero-DCE_extension) gives the same academic-research-only restriction. Do not include either official implementation in a redistributable commercial build without written permission.
- The [Retinexformer source repository](https://github.com/caiyuanhao1998/Retinexformer) contains an MIT `LICENSE.txt`. Its [Hugging Face model repository](https://huggingface.co/CaiYuanhao/Retinexformer) lists multiple checkpoints, but the source-code licence does not by itself establish the rights to each checkpoint or its training data. Verify each weight file and provenance separately.
- The [bsun0802 Zero-DCE reimplementation](https://github.com/bsun0802/Zero-DCE) states that the project is MIT-licensed and provides a trained checkpoint in the repository. Its README separately says that its optimized version's source is under a business licence. Do not treat that optimized derivative as MIT, and do not infer that the included checkpoint or its training data is cleared for redistribution from the repository-level code licence alone.
- This is a source-screening snapshot, not legal advice. Recheck exact source commits, licence files, checkpoint file terms and dataset terms before adoption or redistribution.

No candidate is selected, no model weights are bundled, and no dataset is added to the repository.


## CPU benchmark harness — 2026-12-15

A framework-independent CPU benchmark runner now exists at `tools/lowlight_benchmark.py`. It deliberately uses only the Python standard library and loads model code through an external adapter. It does not download, bundle or redistribute a model, checkpoint or dataset.

The adapter contract is:
- `load_model(model_path, device="cpu")` — load user-supplied weights/runtime.
- `load_cases(input_dir, reference_dir)` — return cases with an `id`, `input`, and optional reference, sequence, timestamp and clip group.
- `enhance(model, input_data)` — return the enhanced output.
- Optional `evaluate(case, output)` — return numeric per-case quality metrics such as PSNR/SSIM/colour error when the adapter has suitable reference data.
- Optional `temporal_metrics(records)` — return numeric sequence-level metrics such as static-region flicker or motion-compensated temporal error.

The runner reports model file size/load time, CPU time, peak process RSS, throughput, per-frame mean/p50/p95/p99/max latency, aggregated adapter quality metrics and adapter temporal metrics. It writes `results.json` and `results.csv`.

Example command (paths and adapter are supplied by the operator):

```sh
python3 tools/lowlight_benchmark.py \
  --adapter /path/to/adapter.py \
  --model /path/to/user-supplied-model \
  --inputs /path/to/permitted-inputs \
  --references /path/to/permitted-references \
  --output /path/to/benchmark-results \
  --device cpu
```

The CI test uses only a deterministic synthetic identity adapter and temporary byte fixtures. It validates the adapter contract, CPU selection, latency/resource output, CSV/JSON generation, and metric aggregation. Its exact-match/sequence-continuity values are harness self-tests—not image-quality or temporal-quality claims about any enhancement model.

**Limitations:** the harness does not implement PSNR, SSIM, LPIPS, NIQE, optical-flow warping or video flicker metrics itself. A reviewed adapter must provide the relevant numeric metrics using legally permitted image/video data. It also does not benchmark an A733 NPU, GPU, camera pipeline or live encoder. No candidate model or weights are selected by this work.


## Upstream license and dataset recheck — 2026-12-15

The primary upstream pages were checked again:

- The official [Zero-DCE README](https://github.com/Li-Chongyi/Zero-DCE) says the implementation is for non-commercial use and labels the code academic-research-only under Attribution-NonCommercial 4.0. The official [Zero-DCE++ README](https://github.com/Li-Chongyi/Zero-DCE_extension) carries the same academic-research-only / Attribution-NonCommercial 4.0 restriction. These remain excluded from a commercial redistributable build without a separate written grant.
- The [Retinexformer source repository](https://github.com/caiyuanhao1998/Retinexformer) is marked MIT and its [LICENSE.txt](https://github.com/caiyuanhao1998/Retinexformer/blob/master/LICENSE.txt) contains the MIT grant for the source code.
- The current [Retinexformer Hugging Face model card](https://huggingface.co/CaiYuanhao/Retinexformer) lists nine PyTorch checkpoints for LOL-v1, LOL-v2 real/synthetic, SID, SMID, SDSD indoor/outdoor, FiveK and NTIRE. The visible model card does not provide an explicit checkpoint licence grant. Therefore, the source-code MIT licence still does **not** clear the separate checkpoint files or the training data behind them.
- The [LOL-v2-real Hugging Face mirror](https://huggingface.co/datasets/okhater/lolv2-real) declares Apache-2.0 metadata, but its own dataset card says the images were downloaded from a Google Drive folder and maintained in a third-party collection. That mirror metadata alone does not establish that the mirror operator had authority to relicense the original images. Treat the dataset as not cleared until the original rights holder/source terms are confirmed.
- The [official SDSD repository](https://github.com/JIA-Lab-research/SDSD) describes 70 indoor and 80 outdoor paired video sequences and provides hosted download locations, but its README does not state an explicit dataset licence. Keep it out of bundled or public CI data pending written permission or authoritative terms.

**Disposition unchanged:** no official Zero-DCE/Zero-DCE++ code or weights, Retinexformer checkpoint, LOL-v2 mirror, or SDSD data is bundled. The CPU harness accepts externally supplied model/data paths; it does not grant rights to them. This is a technical source-screening record, not legal advice.
