# wildblue FPV Streamer

An in-development C++ video streaming server for Linux systems, with FPV use as the long-term target.

**Current priority: make a real video stream work end to end.** The project previously contained broad feature descriptions that exceeded what had actually been implemented and tested. This README intentionally describes only the current verified state.

## Current status (2026-12-07)

- [x] CMake configure and compile on x86_64 Linux.
- [x] CMake configure and compile on aarch64 Linux.
- [x] CLI help smoke test on both architectures.
- [x] Synthetic sample source → FFmpeg H.264 → UDP → FFmpeg receiver decode on x86_64 and aarch64 CI.
- [ ] Physical V4L2 camera → receiver playback validation.
- [ ] WFB-ng interoperability.
- [ ] Production hardware encoder validation on a named board.

Latest verified CI: [run #51](https://github.com/wildblue/wbstreamingserver/actions/runs/47873911275), commit `009bf215dd74b1bd3cb7328acaf8245c8e44c922`. Both x86_64 and aarch64 jobs launched the actual server and verified that an FFmpeg receiver decoded H.264 over loopback UDP. Physical camera and named-board runtime validation remain outstanding.

## What exists today

The codebase contains a C++ server, V4L2 capture and sample-image fallback, FFmpeg software encoding, ordinary UDP transport, optional image-processing/detection modules, and a web management subsystem. The synthetic-source video path is end-to-end validated on native x86_64 and aarch64 runners. A separate development branch now adds V4L2 format negotiation and conversion to YUV420P; that code still needs CI validation and a physical-camera test.

**Important limitations:**
- The web-management API is currently unauthenticated in the original implementation. A loopback-only containment fix is in review; do not expose port 8080 to a LAN or the Internet.
- Current video transport is ordinary UDP, not WFB-ng.
- Legacy custom packet/FEC code is not proof of WFB-ng compatibility.
- Placeholder hardware encoder paths are disabled; use the FFmpeg software path for the current baseline.
- Latency, throughput, supported boards/codecs, detection training, recording, and full web-management claims are not yet established by reproducible tests.

## Build (Ubuntu / Debian)

~~~bash
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build pkg-config \
  libv4l-dev libavcodec-dev libavformat-dev libavutil-dev \
  libswscale-dev libjson-c-dev libopencv-dev

git clone https://github.com/wildblue/wbstreamingserver.git
cd wbstreamingserver
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target fpv-streamer --parallel
./build/fpv-streamer --help
~~~

## Documentation

Start at **[docs/INDEX.md](docs/INDEX.md)**.

Especially useful:
- [Human user guide](docs/USER_GUIDE.md)
- [Facts, gaps and feature claims](docs/FACTS_AND_GAPS.md)
- [Current build status and evidence](docs/BUILD_STATUS.md)\n- [Blocking issues and release gates](docs/BLOCKING_ISSUES.md)
- [Web management security containment PR #5](https://github.com/wildblue/wbstreamingserver/pull/5)
- [WFB-NG integration design PR #6](https://github.com/wildblue/wbstreamingserver/pull/6)
- [AI agent handoff](docs/AGENT_HANDOFF.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Governance and authorization](docs/GOVERNANCE.md)
- [Four-week development plan](docs/DEVELOPMENT_PLAN.md)
- [Contribution workflow](docs/CONTRIBUTING.md)

## Development

Build infrastructure is tracked in [PR #1](https://github.com/wildblue/wbstreamingserver/pull/1), end-to-end video validation in [PR #2](https://github.com/wildblue/wbstreamingserver/pull/2), and V4L2 buffer hardening in [PR #3](https://github.com/wildblue/wbstreamingserver/pull/3). Camera format conversion is being developed on feature/v4l2-format-support. Work on independent tasks in dedicated branches and integrate through pull requests. Do not merge to the default branch or publish releases without the repository owner's approval.

The first product acceptance gate is simple and strict: the server emits valid encoded frames and a separate receiver successfully decodes them. A green compiler alone is not enough.

## License

See [LICENSE](LICENSE).
