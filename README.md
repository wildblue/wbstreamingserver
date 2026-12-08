# wildblue FPV Streamer

An in-development C++ video streaming server for Linux systems, with FPV use as the long-term target. This README describes verified behavior separately from planned features.

## Current status — 8 December 2026

<badge>Verified hosted baseline</badge>

- [x] Native x86_64 and aarch64 CMake builds.
- [x] CTest suites for RTP packetizers, V4L2 pixel conversion, web request/security regressions and RTP impairment accounting.
- [x] Actual server → FFmpeg software encoder → H.264 RTP/UDP → FFmpeg receiver decode.
- [x] Actual server → FFmpeg software encoder → H.265 RTP/UDP → FFmpeg receiver decode.
- [x] Eight-second deterministic RTP impairment session with injected loss, duplication, reordering and jitter.
- [x] CI artifacts and diagnostic logs on both architectures.
- [ ] Physical V4L2 camera qualification.
- [ ] WFB-NG interoperability and real RF validation.
- [ ] Hardware encoder qualification on a named board.
- [ ] Authentication/session/CSRF completion for the management API.
- [ ] Validated package install/upgrade/rollback and first public release.
- [ ] Low-light AI enhancement and A733 NPU inference.

Latest mainline CI: [run #181](https://github.com/wildblue/wbstreamingserver/actions/runs/47950482675), exact commit `69a1ad30721b346464c82087cf14e9bc7b0e2c87`. Both x86_64 and aarch64 passed dependency installation, configure, compilation, all CTests, CLI smoke test, H.264/H.265 receiver decode, the impaired RTP receiver test, diagnostics and build artifact uploads.

## What is currently implemented

The repository contains a C++ server, V4L2 single-planar capture and pixel conversion, sample-image fallback, FFmpeg software encoding, H.264/H.265 RTP packetization over ordinary UDP, a loopback-only web-management subsystem with parser hardening, and CI integration tests.

**Important boundaries:**

- RTP/UDP is ordinary IP transport; it is not WFB-NG.
- The impairment test is a short deterministic loopback test, not retransmission/FEC, long-duration soak, receiver recovery or RF qualification.
- Hosted aarch64 CI is not validation of a specific ARM board.
- Hardware encoder paths are not qualified; software FFmpeg is the verified baseline.
- Physical cameras, multi-planar V4L2, compressed H.264 camera input and board-specific media stacks remain open.
- Web management must remain localhost-only until authentication, sessions, CSRF and deployment security are complete.
- Recording and low-light enhancement are not yet qualified product features.

## Build from source (Ubuntu / Debian)

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build pkg-config ffmpeg \
  libv4l-dev libavcodec-dev libavformat-dev libavutil-dev \
  libswscale-dev libjson-c-dev libopencv-dev

git clone https://github.com/wildblue/wbstreamingserver.git
cd wbstreamingserver
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
./build/fpv-streamer --help
```

## Packages and releases

The project is adding native DEB and RPM packages for amd64 and arm64. The first intended version is **v0.0.1**. The release workflow and package install/upgrade checks are still under review; no first release is published yet.

See [Linux package and release guide](docs/RELEASING.md) and the [visual development timeline](docs/ROADMAP_TIMELINE.md).

## Planned low-light AI enhancement

[Issue #29](https://github.com/wildblue/wbstreamingserver/issues/29) tracks an optional low-light enhancement stage shared by the streaming and recording paths. The plan is to retain original frames, benchmark a compact model, provide a CPU reference implementation, and add an Allwinner A733 VIP9000/VIPLite backend only after matching board runtime and kernel-driver compatibility is proven. This feature is planned, not implemented.

## Documentation and development

Start at [docs/INDEX.md](docs/INDEX.md).

- [Human user guide](docs/USER_GUIDE.md)
- [Architecture and data path](docs/ARCHITECTURE.md)
- [Build/test evidence](docs/BUILD_STATUS.md)
- [Visual roadmap and timeline](docs/ROADMAP_TIMELINE.md)
- [Release and package guide](docs/RELEASING.md)
- [Blocking issues](docs/BLOCKING_ISSUES.md)
- [AI agent handoff](docs/AGENT_HANDOFF.md)
- [Multi-agent coordination](docs/AGENT_COORDINATION.md)

The default branch is `main` (not `master`). Work proceeds through dedicated issue-linked branches and pull requests. A green build is necessary but does not by itself establish production readiness.

## License

See [LICENSE](LICENSE).
