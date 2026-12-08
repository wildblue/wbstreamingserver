# V4L2 capture and pixel-format support

**Status:** Camera-independent conversion tests are being added to CI on `feature/v4l2-camera-current`. Physical camera validation remains open.

## Capture negotiation

The capture path queries V4L2 capabilities and enumerates supported formats before requesting buffers. The negotiated width, height, pixel format and bytes-per-line value are retained and used when converting each captured buffer. Buffer queue/dequeue and cleanup paths are handled explicitly; capture must not assume the requested format was accepted unchanged.

## Supported single-planar input formats

The converter produces tightly packed YUV420P for the software encoder:

- YUV420 and YVU420 planar 4:2:0, including negotiated row stride and U/V plane order.
- NV12 and NV21 semi-planar 4:2:0.
- YUYV and UYVY packed 4:2:2.
- RGB24 and BGR24.
- MJPEG/JPEG decoded through OpenCV, with negotiated dimensions checked.

Odd dimensions are rejected for 4:2:0 conversion. Buffer lengths and minimum row strides are validated before reading. Unsupported formats return an explicit error rather than being treated as YUV420.

## CI tests

The `fpv-pixel-converter-test` target uses synthetic buffers; it does not require a physical camera. The CTest suite checks padded planar strides, YUV/YVU plane ordering, packed 4:2:2, semi-planar 4:2:0, RGB conversion, JPEG decode and invalid/short buffers.

The hosted workflow builds and runs this test on x86_64 and aarch64. This proves conversion logic compiles and passes with the hosted OpenCV/FFmpeg toolchain, not that every camera driver reports correct metadata.

## Limitations and release gates

- Only single-planar V4L2 capture is currently implemented; V4L2 multi-planar capture remains open.
- Compressed H.264 V4L2 camera input is not accepted by the raw pixel converter. The supported path is raw pixel input → YUV420P → software encoder.
- No physical camera/device validation is claimed. Test the actual camera, kernel, driver, negotiated format, bytes-per-line, frame rate, buffer lifecycle and shutdown.
- Board-specific hardware encoder paths remain separate work and must not be inferred from this capture support.
- Long-running capture, unplug/replug recovery, multiple camera devices and target-board memory pressure still need device tests.
