# User guide

## What this project is today

wildblue FPV Streamer is an in-development C++ Linux video streaming server. Its immediate engineering focus is making a reliable camera-to-receiver video path. The current CI proves that the application builds for x86_64 and aarch64 Linux. Native x86_64 and aarch64 integration tests start the actual server with its sample-image fallback, send H.264 over UDP, and verify that a separate FFmpeg receiver decodes at least one frame. This is a synthetic-source test, not yet proof of physical camera or wireless operation.

The current implementation work uses FFmpeg software encoding and ordinary UDP as the baseline. WFB-ng and production hardware encoders are not currently verified features.

## Build on Ubuntu / Debian

Install the development dependencies:

~~~bash
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build pkg-config \
  libv4l-dev libavcodec-dev libavformat-dev libavutil-dev \
  libswscale-dev libjson-c-dev libopencv-dev
~~~

Build:

~~~bash
git clone https://github.com/wildblue/wbstreamingserver.git
cd wbstreamingserver
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target fpv-streamer --parallel
~~~

Check command-line options:

~~~bash
./build/fpv-streamer --help
~~~

## Reproducing the CI stream test

With the project built and the FFmpeg CLI installed, run:

~~~bash
bash .github/scripts/test_udp_stream.sh 15600
~~~

This launches the actual server with a missing camera device so it selects its sample-image fallback, then checks that a separate FFmpeg receiver decodes H.264 over loopback UDP. It is a development/CI diagnostic, not a physical-camera test.

## Current streaming configuration

The current development defaults are ordinary UDP to 127.0.0.1:5600. The target address can be configured through the stream configuration. Check the current config schema and generated example in the checked-out revision before changing deployment settings.

A local FFmpeg receiver command for an H.264 elementary stream is:

~~~bash
ffplay -fflags nobuffer -flags low_delay -framedrop -f h264 udp://0.0.0.0:5600
~~~

This command is a receiver-side diagnostic example, not a claim that end-to-end playback has already been validated. Codec/container settings must match the sender's actual output. If no video appears, collect verbose server logs, the effective configuration, receiver command/output, and the exact commit.

## Hardware and platform notes

Do not assume that ARM64 means a specific board is supported. V4L2 camera availability, kernel drivers, pixel formats, codec APIs, and vendor SDKs vary by platform. Hardware encoding is currently disabled where the implementation is only placeholder code. Software encoding may be too demanding for small SBCs; measure before deployment.

## Reporting a problem

Please include:
- board model and OS/kernel version;
- camera model and /dev/video* device;
- exact build commit and build command;
- effective configuration with passwords/tokens removed;
- server logs and receiver command/output;
- whether the failure is capture, encode, send, or receive/decode.

## Feature status

For the authoritative list of implemented, unverified, and planned features, see FACTS_AND_GAPS.md and BUILD_STATUS.md.
