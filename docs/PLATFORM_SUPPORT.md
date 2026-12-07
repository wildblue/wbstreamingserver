# Platform support and hardware encoder qualification

**Status date:** 2026-12-07  
**Policy:** only claim support backed by tests on the named runtime/board. Hosted aarch64 CI is not board qualification.

## Verified baseline

- Hosted Linux x86_64 and aarch64 build jobs compile the server and run CLI smoke tests.
- Synthetic hosted tests currently prove the sample-source → FFmpeg software H.264 encode → UDP/RTP transport → FFmpeg receiver decode path.
- V4L2 single-planar pixel conversion has synthetic tests; physical capture is not yet validated.
- Every hardware encoder backend in the current product code remains disabled: HardwareEncoder::initialize() returns false and the application falls back to FFmpeg software encoding. Device/library detection is not proof of an encoder backend.

## Allwinner A733 / VE2 investigation

### Silicon capability versus Linux integration

Allwinner's A733 product specifications list hardware H.264/H.265 encoding up to 4K30. The A733 datasheet additionally lists baseline MJPEG/JPEG encoding up to 4K15. These are silicon capability statements, not evidence that the current Linux image exposes a usable standard V4L2 encoder device.

The currently identified community Linux implementation uses the vendor CedarC/VE2 interface rather than a standard V4L2 M2M encoder node:

- [A733-Cedarc](https://github.com/mashiqi/A733-Cedarc) documents a command-line H.264 encoder tested on Orange Pi Zero 3W, Debian 12 and kernel 6.6.98-sun60iw2.
- It reads tightly packed NV12 frames from stdin and writes Annex-B H.264 to stdout.
- It requires /dev/cedar_dev_ve2 and /dev/dma_heap/system.
- The documented implementation is H.264 only. It does not establish a working H.265 or MJPEG encode interface for our project.
- The A733 VE2 device is not the same thing as /dev/video* V4L2 M2M; scanning for V4L2 encoder devices alone will not discover this backend.

### Redistribution boundary

The A733-Cedarc repository describes its original project code as MIT, but explicitly separates Allwinner/Radxa headers and CedarC runtime libraries extracted from a Radxa image. Its third-party notice says no written redistribution grant is included. We must not copy those vendor headers, libraries, runtime archives or extracted binaries into wbStreamingServer or publish them in our release artifacts without a documented redistribution grant.

An optional integration may depend on a separately installed vendor runtime or an external executable, but that still requires a stable API contract, robust process/pipe handling, codec-frame parsing, permission checks, version detection and tests on the actual target board.

### Current support status

| Platform/backend | Current status | What is still required |
|---|---|---|
| Generic Linux x86_64 | Software FFmpeg encode verified in hosted CI | Real camera and long-run transport tests |
| Generic Linux aarch64 | Software FFmpeg encode verified in hosted CI | Named-board qualification |
| Allwinner A733 CedarC/VE2 | Not integrated; H.264 external prototype identified | Validate on target board/kernel; define non-vendored runtime dependency and process/frame contract |
| Allwinner A733 H.265 | Silicon capability listed; product backend unverified | Obtain and validate supported vendor API/runtime and Annex-B HEVC output |
| Allwinner A733 MJPEG/JPEG | Silicon capability listed; product backend unverified | Obtain and validate supported vendor API/runtime and JPEG output |
| Rockchip MPP | Placeholder/detection only; backend disabled | Implement against supported MPP API and test on target |
| Rockchip RGA | Image-processing accelerator, not a video encoder | Do not advertise as an encoder |
| Raspberry Pi MMAL | Placeholder; backend disabled | Select a supported current Pi API and test on target |
| Generic V4L2 encoder | No complete production OUTPUT/CAPTURE streaming backend | Implement queue lifecycle, format negotiation and test on real hardware |

## A733 acceptance gate

1. Confirm exact board model, kernel build, device nodes and permissions.
2. Confirm vendor runtime provenance and redistribution terms before packaging anything.
3. Prove input buffer layout/stride, NV12 alignment, frame pacing and bounded latency.
4. Decode the complete output and compare decoded frames to source frames; exit code/frame count alone is insufficient.
5. Measure throughput, CPU use, latency, memory growth and recovery over a sustained run.
6. Verify H.264 first; treat H.265 and MJPEG as separate codec acceptance gates.
7. Test the complete camera → encoder → RTP/WFB-NG → receiver decode path on the named board.

## Sources

- [Allwinner A733 product specifications](https://www.allwinnertech.com/index.php?a=index&c=product&id=139)
- [A733 datasheet, Video Engine section](https://dl.radxa.com/cubie/a7a/docs/hw/datasheet/A733_Datasheet_V0.93.pdf)
- [A733-Cedarc H.264 encoder](https://github.com/mashiqi/A733-Cedarc)
- [A733-Cedarc vendor-material notes](https://github.com/mashiqi/A733-Cedarc/blob/main/vendor/README.md)
- [A733-Cedarc third-party notices](https://github.com/mashiqi/A733-Cedarc/blob/main/THIRD_PARTY_NOTICES.md)
