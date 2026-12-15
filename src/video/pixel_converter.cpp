#include "video/pixel_converter.h"

#include <algorithm>
#include <cstring>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

namespace fpv_streamer {
namespace {

bool copy_planar_420(const uint8_t* source, size_t source_size,
                     int width, int height, uint32_t stride,
                     bool vu_order, std::vector<uint8_t>& output,
                     std::string& error) {
    if (stride < static_cast<uint32_t>(width) || (stride & 1U)) {
        error = "invalid planar YUV420 stride";
        return false;
    }
    const size_t y_bytes = static_cast<size_t>(stride) * height;
    const size_t c_stride = stride / 2;
    const size_t c_bytes = c_stride * (height / 2);
    if (source_size < y_bytes + 2 * c_bytes) {
        error = "buffer is shorter than negotiated planar YUV420 layout";
        return false;
    }

    const size_t y_size = static_cast<size_t>(width) * height;
    const size_t c_size = y_size / 4;
    output.resize(y_size + 2 * c_size);
    for (int row = 0; row < height; ++row) {
        std::memcpy(output.data() + static_cast<size_t>(row) * width,
                    source + static_cast<size_t>(row) * stride, width);
    }

    const uint8_t* first = source + y_bytes;
    const uint8_t* second = first + c_bytes;
    uint8_t* u = output.data() + y_size;
    uint8_t* v = u + c_size;
    for (int row = 0; row < height / 2; ++row) {
        const uint8_t* first_row = first + static_cast<size_t>(row) * c_stride;
        const uint8_t* second_row = second + static_cast<size_t>(row) * c_stride;
        uint8_t* u_row = u + static_cast<size_t>(row) * (width / 2);
        uint8_t* v_row = v + static_cast<size_t>(row) * (width / 2);
        std::memcpy(vu_order ? v_row : u_row, first_row, width / 2);
        std::memcpy(vu_order ? u_row : v_row, second_row, width / 2);
    }
    return true;
}

bool bgr_to_i420(const cv::Mat& bgr, std::vector<uint8_t>& output,
                 std::string& error) {
    if (bgr.empty() || bgr.type() != CV_8UC3 ||
        (bgr.cols & 1) || (bgr.rows & 1)) {
        error = "decoded image must be non-empty, 8-bit BGR, and have even dimensions";
        return false;
    }
    cv::Mat i420;
    cv::cvtColor(bgr, i420, cv::COLOR_BGR2YUV_I420);
    const size_t expected = static_cast<size_t>(bgr.cols) * bgr.rows * 3 / 2;
    if (!i420.isContinuous() || i420.total() != expected) {
        error = "OpenCV returned an unexpected I420 image layout";
        return false;
    }
    output.assign(i420.data, i420.data + expected);
    return true;
}

} // namespace

bool convert_v4l2_to_yuv420(uint32_t pixel_format,
                            int width,
                            int height,
                            uint32_t bytes_per_line,
                            const uint8_t* source,
                            size_t source_size,
                            std::vector<uint8_t>& output,
                            std::string& error) {
    output.clear();
    error.clear();
    if (!source || source_size == 0 || width <= 0 || height <= 0 ||
        (width & 1) || (height & 1)) {
        error = "invalid source buffer or dimensions (YUV420 requires even width and height)";
        return false;
    }

    const uint32_t stride = bytes_per_line ? bytes_per_line : static_cast<uint32_t>(width);

    if (pixel_format == V4L2_PIX_FMT_YUV420 || pixel_format == V4L2_PIX_FMT_YVU420) {
        return copy_planar_420(source, source_size, width, height, stride,
                               pixel_format == V4L2_PIX_FMT_YVU420, output, error);
    }

    if (pixel_format == V4L2_PIX_FMT_MJPEG || pixel_format == V4L2_PIX_FMT_JPEG) {
        std::vector<uint8_t> encoded(source, source + source_size);
        cv::Mat decoded = cv::imdecode(encoded, cv::IMREAD_COLOR);
        if (decoded.empty()) {
            error = "could not decode MJPEG/JPEG frame";
            return false;
        }
        if (decoded.cols != width || decoded.rows != height) {
            error = "decoded MJPEG dimensions differ from negotiated V4L2 dimensions";
            return false;
        }
        return bgr_to_i420(decoded, output, error);
    }

    cv::Mat bgr;
    if (pixel_format == V4L2_PIX_FMT_YUYV || pixel_format == V4L2_PIX_FMT_UYVY) {
        const uint32_t min_stride = static_cast<uint32_t>(width) * 2;
        const uint32_t row_stride = bytes_per_line ? bytes_per_line : min_stride;
        if (row_stride < min_stride || (row_stride & 1U) ||
            source_size < static_cast<size_t>(row_stride) * height) {
            error = "buffer is shorter than negotiated packed 4:2:2 layout";
            return false;
        }
        cv::Mat packed(height, width, CV_8UC2,
                       const_cast<uint8_t*>(source), row_stride);
        cv::cvtColor(packed, bgr, pixel_format == V4L2_PIX_FMT_YUYV
                                  ? cv::COLOR_YUV2BGR_YUY2
                                  : cv::COLOR_YUV2BGR_UYVY);
    } else if (pixel_format == V4L2_PIX_FMT_NV12 || pixel_format == V4L2_PIX_FMT_NV21) {
        const uint32_t row_stride = bytes_per_line ? bytes_per_line : static_cast<uint32_t>(width);
        if (row_stride < static_cast<uint32_t>(width) || (row_stride & 1U) || source_size <
            static_cast<size_t>(row_stride) * height * 3 / 2) {
            error = "buffer is shorter than negotiated semi-planar 4:2:0 layout";
            return false;
        }
        cv::Mat semi_planar(height * 3 / 2, width, CV_8UC1,
                            const_cast<uint8_t*>(source), row_stride);
        cv::cvtColor(semi_planar, bgr, pixel_format == V4L2_PIX_FMT_NV12
                                      ? cv::COLOR_YUV2BGR_NV12
                                      : cv::COLOR_YUV2BGR_NV21);
    } else if (pixel_format == V4L2_PIX_FMT_BGR24 || pixel_format == V4L2_PIX_FMT_RGB24) {
        const uint32_t min_stride = static_cast<uint32_t>(width) * 3;
        const uint32_t row_stride = bytes_per_line ? bytes_per_line : min_stride;
        if (row_stride < min_stride || source_size < static_cast<size_t>(row_stride) * height) {
            error = "buffer is shorter than negotiated 24-bit RGB layout";
            return false;
        }
        cv::Mat packed(height, width, CV_8UC3, const_cast<uint8_t*>(source), row_stride);
        if (pixel_format == V4L2_PIX_FMT_BGR24) {
            bgr = packed;
        } else {
            cv::cvtColor(packed, bgr, cv::COLOR_RGB2BGR);
        }
    } else {
        error = "unsupported V4L2 pixel format fourcc=" + std::to_string(pixel_format);
        return false;
    }

    return bgr_to_i420(bgr, output, error);
}

bool convert_yuv420_to_bgr(uint32_t pixel_format,
                            int width,
                            int height,
                            const uint8_t* source,
                            size_t source_size,
                            cv::Mat& output,
                            std::string& error) {
    output.release();
    error.clear();
    if (!source || width <= 0 || height <= 0 || (width & 1) || (height & 1)) {
        error = "invalid YUV420 source or dimensions";
        return false;
    }
    if (pixel_format != V4L2_PIX_FMT_YUV420 && pixel_format != V4L2_PIX_FMT_YVU420) {
        error = "pixel format is not planar YUV420/YVU420";
        return false;
    }
    const size_t expected = static_cast<size_t>(width) * height * 3 / 2;
    if (source_size < expected) {
        error = "buffer is shorter than tightly packed YUV420 layout";
        return false;
    }
    cv::Mat planar(height * 3 / 2, width, CV_8UC1,
                   const_cast<uint8_t*>(source));
    const int conversion = pixel_format == V4L2_PIX_FMT_YUV420
        ? cv::COLOR_YUV2BGR_I420 : cv::COLOR_YUV2BGR_YV12;
    cv::cvtColor(planar, output, conversion);
    if (output.empty() || output.type() != CV_8UC3 ||
        output.cols != width || output.rows != height) {
        output.release();
        error = "OpenCV returned an unexpected BGR image layout";
        return false;
    }
    return true;
}

} // namespace fpv_streamer
