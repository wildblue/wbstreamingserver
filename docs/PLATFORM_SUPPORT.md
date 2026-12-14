# Platform support and hardware encoder qualification

**Status date:** 2026-12-14  
**Policy:** only claim support backed by tests on the named runtime/board. Hosted aarch64 CI is not board qualification.

## Verified baseline

- Hosted Linux x86_64 and aarch64 build jobs compile the server and run CLI smoke tests.
- Synthetic hosted tests currently prove the sample-source → FFmpeg software H.264 encode → UDP/RTP transport → FFmpeg receiver decode path.
- V4L2 single-planar pixel conversion has synthetic tests; physical capture is not yet validated.
- Every hardware encoder backend in the current product code remains disabled: HardwareEncoder::initialize() returns false and the application falls back to FFmpeg software encoding. Device/library detection is not proof of an encoder backend.

## Package and distribution support

**Package qualification checkpoint:** 2026-12-14. The evidence below is hosted CI in disposable Ubuntu/Fedora userlands, not bare-metal service or hardware qualification.

| Artifact / target | Status | Evidence and limits |
|---|---|---|
| Ubuntu 24.04 x86_64 DEB | CI install/upgrade/rollback tested | Build, CTests, package metadata, install, upgrade, downgrade, config preservation and systemd unit parsing pass in [run #49253784215](https://github.com/wildblue/wbstreamingserver/actions/runs/49253784215). |
| Ubuntu 24.04 aarch64 DEB | CI install/upgrade/rollback tested | Same workflow on hosted aarch64; not a native end-user board test. |
| Fedora 45 x86_64 RPM | Native Fedora userland build and DNF lifecycle test pass; **not shipped** | [Run #49253784215](https://github.com/wildblue/wbstreamingserver/actions/runs/49253784215) builds in Fedora 45, resolves dependencies with DNF, and tests install/upgrade/downgrade, config retention, systemd unit parsing and erase. |
| Ubuntu-generated RPMs | Mechanics-only; **not shipped** | RPM tooling tests on Ubuntu use `--nodeps`; they are not dependency-resolution evidence and their FFmpeg 6/OpenCV 4.6 SONAMEs do not match Fedora 45. |
| aarch64 RPM | Unqualified; not shipped | No native aarch64 RPM distribution environment has passed dependency/install tests. |
| RHEL 9 / other RPM distributions | Unqualified / unsupported | Do not infer compatibility from Fedora 45. RHEL 9's glibc 2.34 is below the current package baseline (glibc 2.38). |

### Fedora 45 test environment and boundaries

The Fedora job uses a disposable Fedora 45 x86_64 userland. The recorded repository build packages are FFmpeg-free 9.0.3-1.fc45, OpenCV 4.13.0-11.fc45, libv4l 1.32.0-4.fc45 and json-c 0.18-9.fc45. The native RPM requires FFmpeg 9 SONAMEs (`libavcodec.so.63`, `libavformat.so.63`, `libavutil.so.61`, `libswscale.so.10`), OpenCV 4.13 SONAMEs and glibc 2.38. It is not interchangeable with the Ubuntu-generated RPM.

Fedora's `libavcodec-free` runtime package and `ffmpeg-free-devel` package declare GPL-3.0-or-later ([Fedora Packages: libavcodec-free](https://packages.fedoraproject.org/pkgs/ffmpeg/libavcodec-free/); [ffmpeg-free-devel](https://packages.fedoraproject.org/pkgs/ffmpeg/ffmpeg-free-devel/)). The native package is therefore a **test-only result** until the combined-binary licensing and runtime codec feature set are reviewed. The release workflow publishes no RPM binary; it records the Fedora build/dependency evidence only. Do not distribute an RPM based on this test build without explicit licence clearance.

The Fedora tests verify package dependency resolution, CLI startup, systemd unit syntax, version transitions, config retention and package erase. The container is not booted with systemd as PID 1, so service activation, daemon reload and real service lifecycle are not qualified. The Fedora job does not run H.264/H.265 functional encoder tests.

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
