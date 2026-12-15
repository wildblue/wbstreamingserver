# Frame pipeline and raw/processed fan-out design

**Status:** Initial raw and processed frame fan-out interfaces and a generic consumer worker are implemented. The broader design remains a roadmap beyond these first runtime seams; validation status is tracked in the active pull request and CI.

**Related work:** Issue #32 (recording), Issue #29 (low-light enhancement), and the project requirement that slow storage or expensive enhancement must not stall the live video path.

## 1. Current state and problem

The current capture API returns a mutable `std::unique_ptr<VideoFrame>`. `VideoFrame` owns a byte vector plus width, height, pixel format, timestamp and sequence metadata. In `Server::frame_processing_thread()`, the same frame object is passed through lens correction, motion detection, object detection and compression before encoding. Several processors accept `VideoFrame&` and may modify its contents in place.

The current `VideoRecorder` records encoded packets after the stream send. It does not record the original captured pixels or an independently selectable processed-frame branch.

This creates a design constraint for future raw/processed recording and AI enhancement: the original capture must not be silently changed by a transform, and a slow consumer must not hold up capture or the live encoder.

## 2. Design goals

1. Preserve an immutable view of the captured frame for its entire lifetime.
2. Make raw and processed branches explicit, independently selectable consumers.
3. Keep capture, transforms, encoder, stream transport and recording loosely coupled.
4. Keep disk I/O and expensive transforms off the capture/low-latency path.
5. Bound every asynchronous queue and expose drop/latency metrics.
6. Carry sequence and timestamp provenance through every transform and encoded packet.
7. Permit CPU, GPU/NPU and future DMA-BUF implementations behind stable interfaces.
8. Keep the existing encoded-packet recorder as a separate sink; do not make frame capture depend on FFmpeg.

## 3. Proposed immutable frame contract

Avoid reusing the existing `FrameBuffer` name, which already identifies a queue class in `capture.h`. The proposed data types are:

```cpp
struct FrameMetadata {
    uint64_t sequence;
    uint64_t capture_time_ns;       // monotonic clock domain
    uint64_t source_timestamp;      // optional device timestamp
    uint32_t pixel_format_fourcc;
    int width;
    int height;
    std::array<uint32_t, 4> stride;
    std::array<size_t, 4> plane_offset;
    size_t bytes_used;
    FrameColorimetry colorimetry;
    FrameSource source;
};

class FrameStorage {
public:
    virtual ~FrameStorage() = default;
    virtual std::span<const uint8_t> plane(size_t index) const = 0;
};

struct FrameEnvelope {
    FrameMetadata metadata;
    std::shared_ptr<const FrameStorage> storage;
    FrameProvenance provenance;
};

using FrameRef = std::shared_ptr<const FrameEnvelope>;
```

This is a conceptual contract, not code ready to merge verbatim. Exact types should be selected during implementation after checking C++ standard support and the capture buffer ownership model.

**Ownership rule:** consumers receive `FrameRef` and may read it, but cannot mutate shared storage. A transform that needs writable pixels allocates or acquires its own output storage and returns a new immutable `FrameRef`. The original capture reference remains unchanged.

For V4L2 or DMA-BUF-backed frames, the storage object must keep the underlying buffer alive until the last consumer releases its reference. A driver buffer must never be re-queued while a consumer still references its memory. If that lifetime cannot be guaranteed, copy into owned storage at the capture boundary.

## 4. Proposed component boundaries

```text
VideoCapture
    |
    v
Captured FrameRef (immutable)
    |-------------------------------|
    |                               |
    v                               v
Raw Frame Sink                 Transform Chain
(optional recorder)            IFrameTransform
                                    |
                                    v
                            Processed FrameRef
                                    |
                         |----------+----------|
                         |                     |
                         v                     v
                    VideoEncoder         Processed Frame Sink
                         |
                         v
                 EncodedFrame
                    |       |
                    v       v
                 Stream   Encoded VideoRecorder
```

Suggested interfaces:

```cpp
class IFrameTransform {
public:
    virtual ~IFrameTransform() = default;
    virtual TransformResult process(FrameRef input) = 0;
};

class IFrameSink {
public:
    virtual ~IFrameSink() = default;
    virtual EnqueueResult submit(FrameRef frame) = 0;
};

class IFrameSource {
public:
    virtual ~IFrameSource() = default;
    virtual FrameRef capture() = 0;
};
```

The interfaces deliberately do not mention FFmpeg, OpenCV, a particular AI model, or a hardware vendor API. Implementations can adapt existing components behind them.

### Responsibility boundaries

| Component | Owns | Must not own |
|---|---|---|
| Capture adapter | Device interaction, capture timestamp, buffer lifetime | Encoder, model, recorder policy |
| Transform | One image operation and its output metadata | Capture device, disk, stream socket |
| Frame pipeline | Ordering, fan-out and branch policy | Codec implementation or filesystem details |
| Frame sink | Its own bounded queue and sink-specific work | Capture thread or transform internals |
| Video encoder | Pixel-to-coded-frame conversion | Raw frame retention or disk I/O |
| Encoded recorder | Encoded packet muxing and segment lifecycle | Mutable captured pixels or AI model state |

## 5. Raw and processed recording policy

Keep the existing encoded recording mode as the default. If frame recording is added, expose an explicit source selection rather than inferring it from whichever stage happens to call the recorder:

- `encoded`: current behavior; record encoded H.264/H.265 packets.
- `raw`: record the immutable captured frame before any transform.
- `processed`: record the output of the configured transform chain.
- `both`: use two independent frame sinks with independent bounded queues.

Do not force raw and processed frames through the existing encoded `VideoRecorder`; use a separate frame-recording sink or a well-defined adapter. The encoded recorder should continue to consume `EncodedFrame` only.

For `both`, both branches carry the same source sequence and capture timestamp. The processed branch additionally records transform identifiers/version metadata. This permits later comparison without confusing the two images.

## 6. Threading and backpressure policy

- Capture must never wait for disk I/O, model inference, or a consumer queue to drain.
- Every asynchronous branch has a fixed frame-count and byte-count limit.
- The live encode branch favors freshness: when saturated, discard stale queued frames according to an explicit latest-frame policy and increment a metric. Never accumulate seconds of latency.
- The recording branch uses a bounded FIFO. When full, reject the newest frame rather than blocking capture; record a gap/drop counter and sequence range.
- A slow raw recorder must not delay the processed encoder. A slow processed recorder must not delay raw capture.
- Transform implementations that use an asynchronous accelerator must expose bounded in-flight work and completion/failure metrics.
- No branch may retain an unbounded number of `FrameRef` instances; shared ownership does not remove memory limits.

The queue policy is a product decision and should be configurable only when there is a measured use case. Start with one documented policy per branch rather than many interacting knobs.

## 7. Metadata and timestamp rules

Every branch preserves the original capture sequence and monotonic capture time. A transform must not replace the capture timestamp with its completion time. If processing time is needed, record it separately.

At minimum, carry:
- capture sequence and monotonic timestamp;
- optional device timestamp and its clock domain;
- width, height, pixel format, plane offsets and strides;
- bytes used and colorimetry;
- source camera/device identifier;
- parent/source sequence and transform chain provenance for processed output.

The encoder remains responsible for coded-frame PTS/DTS/duration conversion to its output time base. Capture time, processing completion time and encoded packet timestamps must not be conflated.

## 8. Required tests before implementation is accepted

1. **Immutability:** a deliberately mutating transform cannot change the raw branch's pixel bytes.
2. **Fan-out identity:** raw and processed outputs retain the same source sequence and capture timestamp.
3. **Branch isolation:** a blocked raw recorder does not block the encoder branch; a blocked processed recorder does not block raw capture.
4. **Bounded memory:** frame-count and byte-count saturation produce deterministic drops and counters without unbounded growth.
5. **Lifetime:** capture memory remains valid until all references release it; V4L2 buffers are not re-queued too early.
6. **Ordering:** each branch's documented queue policy is respected under load.
7. **Timestamp provenance:** transforms preserve capture time and add separate processing-time metadata.
8. **Failure isolation:** a transform failure does not corrupt or discard the raw frame; a sink failure does not terminate capture.
9. **Pixel-format correctness:** stride, plane offsets, colorimetry and multi-planar formats survive adapters.
10. **Regression:** existing H.264/H.265 RTP/UDP decode and encoded recording tests remain green.

## 9. Migration plan

1. Add metadata/storage types and an adapter around the existing `VideoFrame`; do not change all call sites at once.
2. Add read-only frame views and a copy-on-write/owned-output adapter for legacy mutating processors.
3. Wrap current lens correction, motion/object detection and compression behind `IFrameTransform` adapters.
4. Introduce the pipeline orchestrator and preserve the current transform order.
5. Add a raw frame sink and processed frame sink with independent bounded queues.
6. Add explicit recording source configuration only after both sinks have deterministic tests.
7. Optimize copies and consider DMA-BUF/zero-copy only after lifetime and backpressure behavior is proven.

Each step should be a separate small PR with one interface owner. Do not simultaneously modify `VideoFrame`, `EncodedFrame`, the encoder contract and recorder contract.

## 10. Design principles to apply

This design follows the user's requested *Object-Oriented Analysis and Design from Head First* approach:

- Encapsulate what varies: capture backends, transforms, sinks and storage backends are separate strategies.
- Program to interfaces: pipeline code depends on `IFrameTransform` and `IFrameSink`, not concrete OpenCV/FFmpeg/model classes.
- Favor composition: the transform chain is assembled from small operations rather than a deep inheritance hierarchy.
- Single responsibility: capture, transformation, fan-out, encoding and recording each own one reason to change.
- Dependency inversion: high-level pipeline policy does not depend on vendor-specific hardware or disk implementations.
- Open/closed: add a new transform or sink by implementing its interface, not by adding conditionals throughout the server loop.

## Current limitation

The current processing chain still passes a mutable `VideoFrame&` through its stages and records only encoded packets. The initial raw/processed fan-out interfaces and immutable per-branch snapshots are now implemented in PRs #65 and #66; this does not imply zero-copy buffer retention, disk recording, or crash-safe frame recording.


## Implemented frame fan-out status (PRs #65 and #66)

PR #65 adds the raw capture-boundary seam; stacked PR #66 adds the processed branch:

- `Server::subscribe_raw_frames(max_frames, max_bytes, overflow_policy)` registers an independent raw consumer queue.
- `Server::subscribe_processed_frames(max_frames, max_bytes, overflow_policy)` registers an independent processed consumer queue.
- After `VideoCapture::capture_frame()` returns its owned frame, the server publishes the raw snapshot before lens correction, motion detection, object detection and compression.
- After the configured transform chain, the server publishes a separate processed snapshot before encoding.
- Each branch creates at most one immutable pixel copy per source frame and shares it across that branch's active consumer queues. No subscribers on a branch means no snapshot copy for that branch.
- Raw and processed branches preserve the same source sequence and capture timestamp but retain independent pixel contents, queues, budgets and drop metrics.
- Each consumer owns and drains its own `BoundedFrameQueue`; queue count/byte limits, overflow policy and drop metrics are independent.
- Server shutdown closes current consumer queues after the producer thread exits. Queues retain close-and-drain behavior, waking waiting workers; a later server restart can register fresh queues.
- Snapshot and delivery failures are contained inside the optional fan-out path and do not propagate through the frame-processing loop.

This adds raw and processed frame branches plus a generic consumer-worker primitive. It does not add a recorder/AI sink implementation, automatic worker registration, persistent storage path, zero-copy buffer retention, or hardware performance qualification. When subscribers are active, snapshot copying and short queue-lock operations still occur on the frame-processing thread. Measure the impact with representative resolutions, frame rates and consumer counts before enabling production sinks.



## Consumer worker seam

`FrameConsumerWorker` is a sink-agnostic adapter over one `BoundedFrameQueue`:

- A consumer supplies a frame callback and may supply an error observer; neither callback knows about capture, the server loop, or another sink.
- The worker owns a queue reference and one thread. The producer only enqueues into its bounded queue; it never invokes the sink callback.
- `stop()` closes the queue, wakes the worker, drains already accepted frames in FIFO order, and joins the thread.
- A sink exception is counted against that frame and does not terminate later processing. An optional error observer receives the failed source sequence and the original `std::exception_ptr`; errors from the observer are also contained.
- A worker is one-shot. Restart creates a new queue and worker, making queue lifecycle and subscription ownership explicit.
- The callback must return in bounded time. The worker cannot forcibly cancel arbitrary C++ sink code; a blocking disk/device sink will still delay orderly shutdown.

This is a generic execution seam, not a recorder or AI implementation. Sink-specific retries, persistence guarantees, cancellation, and hardware accelerator scheduling remain the responsibility of later adapters.


## Fan-out microbenchmark

`tools/benchmark_frame_fanout.cpp` provides a repeatable producer-side diagnostic for no subscribers, one consumer and two consumers at 640x480, 1280x720, 1920x1080 and 3200x1200. It reports mean/p50/p95/p99 publish latency, publish-only frames/s, full synchronous loop frames/s (including queue drain), publish-only copied MiB/s, snapshot-copy count and accepted deliveries.

Run after building `fpv-frame-fanout-benchmark`:

```sh
build/fpv-frame-fanout-benchmark 100
```

The benchmark drains consumer queues synchronously after each publish. It intentionally excludes worker scheduling, capture, transforms, encoder, disk, network and contention; it is a producer-side microbenchmark, not end-to-end latency or target-hardware qualification. CI runs a small diagnostic sample on x86_64 and aarch64 and uploads the CSV-like output as an artifact. Do not compare hosted-runner numbers as if they were physical-board measurements.


## Capture timestamp provenance

`VideoFrame::timestamp` remains a microsecond value. The accompanying `FrameTimestampMetadata` preserves the V4L2 timestamp kind (`Unknown`, `Monotonic` or `Copied`) and timestamp source (`Unknown`, `EndOfFrame` or `StartOfExposure`). `Copied` means the driver copied a timestamp from the corresponding output buffer; it does not identify that timestamp's clock domain. `FrameSnapshot` copies this metadata alongside the original timestamp value.

The sample-image fallback marks its generated `steady_clock` timestamp as monotonic and its capture source as unknown. Real V4L2 frames map `v4l2_buffer.flags` without guessing when the driver reports an unknown timestamp kind. Unit tests cover monotonic/SOE, copied/EOF and unknown-kind/EOF cases.

This preserves provenance; it does not convert timestamps into a shared clock, calibrate camera clocks, or prove synchronization between multiple devices. Consumers must not compare timestamps across different or unknown clock domains without an explicit conversion.


## Stereo source timing retention

`StereoFrame` now retains the original left/right capture timestamp values, timestamp kinds/sources and per-camera sequence numbers independently from its composite timestamp. The composite processing timestamp is generated after both source frames are captured and converted, and is marked as `steady_clock`/Monotonic; single-camera mode clears the absent right-source fields.

This is provenance retention only. `DualCameraManager::capture_stereo_frames()` still captures camera1 then camera2 sequentially; `frame_sync_worker()` still stores sequential latest frames without timestamp/sequence matching. `sync_latency_ms_` measures the pair-capture operation duration, not inter-camera skew. No frame-pairing queue, stale-frame retry policy or synchronization guarantee is implemented. The candidate validator added below checks one supplied pair against an explicit skew limit, but it does not select or pair frames. The unit test verifies that left/right source timing survives copying into `StereoFrame` and that single-camera mode clears absent right metadata.


## Stereo timestamp pair validator

`StereoFramePairValidator` validates one candidate left/right pair using an explicit caller-supplied maximum skew in microseconds. It compares timestamps only when both kinds are `Monotonic` and both sources identify the same known capture point (SOE/SOE or EOF/EOF). Unknown or Copied kinds, unknown sources and mismatched sources are rejected without calculating skew. Comparable candidates report absolute skew and which side is later; candidates within the configured limit are accepted for a later pairing stage, while over-limit candidates are rejected.

This is a pure candidate validator, not a frame-pairing queue or synchronizer. It does not acquire frames, buffer/retry stale frames, compare device sequence numbers, or change `DualCameraManager`. The caller must choose the skew threshold explicitly; no arbitrary default is imposed. Hardware clock behavior and actual inter-camera skew still require measurement.


## Bounded stereo candidate pairer

Issue #85 introduces a standalone `StereoFramePairer` that accepts ownership of timestamped left/right `VideoFrame` candidates. Each side has an explicit bounded queue capacity. When a comparable pair exceeds the configured skew, the older candidate is discarded and the newer candidate is retried against the next frame. Unknown/copied timestamp kinds, unknown capture points and mismatched capture points are not compared; the candidate pair is rejected and counted.

The component uses the pure `StereoFramePairValidator` contract and exposes pair/drop/incomparable counters. It does not copy pixel buffers, acquire camera frames, change `DualCameraManager`, calibrate camera clocks or guarantee synchronized exposure. Wiring it into live capture remains a separate integration work package after this isolated component is accepted.


## Injectable stereo capture coordinator

Issue #89 adds a synchronous `StereoCaptureCoordinator` over two `IVideoFrameSource` references. Each source must provide a non-blocking `try_capture_frame()`: null means no frame is ready on that poll. The coordinator polls both sources on every pass, transfers any returned frame ownership to `StereoFramePairer`, and emits at most one accepted pair.

The coordinator owns no thread and does not decide scheduling, consumer timeout, shutdown, device access or configuration. Its source references must outlive it. This keeps acquisition adapters, orchestration, timestamp pairing and the eventual DualCameraManager integration as separate responsibilities.
