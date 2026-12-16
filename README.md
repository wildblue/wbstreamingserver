# wildblue FPV Streamer

An in-development C++ video streaming server for Linux systems, with FPV use as the long-term target. This README separates verified behavior from planned features.

## Current status — 16 December 2026

Latest exact-main scheduled validation: [Actions run #49656993326](https://github.com/wildblue/wbstreamingserver/actions/runs/49656993326), source commit `dbd8c76501bbe76028b5c66cd74bca8592ebc680`. x86_64, aarch64 and Fedora 45 jobs passed configure, compilation, CTest, package build/metadata and install/upgrade/rollback/configuration-preservation tests, CLI smoke test, H.264/H.265 RTP/UDP receiver decode, RTP impairment/sustained receiver tests and artifact uploads.

### Implemented and CI-tested

- Native x86_64 and aarch64 builds, CTest suites and hosted package lifecycle tests.
- H.264/H.265 FFmpeg software encoding, RTP packetization over ordinary UDP and FFmpeg receiver decode; deterministic loopback impairment tests.
- Experimental DEB packages for amd64 and arm64. They target Ubuntu 24.04-era dependencies (including glibc 2.38, FFmpeg 6 and OpenCV 4.6); other distro baselines are not qualified.
- A bounded asynchronous software-encoded H.264/H.265 MPEG-TS recorder, packet queue, `.partial` finalization semantics and synthetic muxer/backpressure/rotation/failure tests.
- Immutable frame snapshots, bounded per-consumer queues, raw-frame fan-out before transforms, processed-frame fan-out after transforms, and a generic asynchronous consumer-worker seam. No raw/processed recorder sink is wired yet.
- Capture timestamp provenance, timestamp compatibility validation, bounded stereo candidate pairing and an injectable dual-source coordinator.

### Partial, experimental or not qualified

- Dual-camera timestamp-pairing integration is under review in [PR #92](https://github.com/wildblue/wbstreamingserver/pull/92). Its current head is not validated and the branch is dirty against main; no physical camera synchronization claim is made.
- The CPU low-light benchmark harness exists, but its test adapter is synthetic identity. No cleared model/weights/dataset, real CPU enhancement reference, temporal-stability results or Allwinner A733 NPU runtime validation exists.
- Fedora 45 native RPM build/dependency/install tests pass in CI, but no RPM binary is distributed pending licensing/runtime codec review. aarch64 RPM and RHEL are unqualified.
- Web management remains localhost-only pending authentication/session/CSRF and deployment threat-model completion.
- The recorder still records processed software-encoded packets, not raw/processed frame snapshots; real filesystem exhaustion/permission faults, crash recovery, long slow-storage soak and hardware encoder metadata qualification remain open.

### Not implemented or hardware-unverified

- Physical V4L2 camera qualification.
- WFB-NG interoperability, real RF tests, FEC and end-to-end flight validation.
- Hardware encoder qualification on a named board.
- A733 NPU inference and model distribution.
- Production management API security.
- A public release or stable production-readiness claim.

No GitHub Release or `v0.0.1` tag exists. The manual release workflow must be dispatched from `main` with `v0.0.1`; it creates the tag only after both architecture package/test jobs and the native Fedora 45 RPM qualification pass. Publication still requires separate explicit owner authorization.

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

Experimental amd64 and arm64 DEB packages are built and lifecycle-tested in CI. RPM packages are test-only and are not shipped. The first intended release is **v0.0.1**, but no release tag or GitHub Release exists; publication requires separate owner authorization and the release workflow gates described in [the package guide](docs/RELEASING.md).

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
