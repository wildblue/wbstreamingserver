#include "video/pixel_converter.h"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#include <vector>

using fpv_streamer::convert_v4l2_to_yuv420;

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << std::endl;
        std::exit(1);
    }
}

void test_planar_stride_and_plane_order() {
    const int width = 4, height = 4;
    const uint32_t stride = 6;
    std::vector<uint8_t> source(stride * height + 2 * (stride / 2) * (height / 2), 0);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            source[y * stride + x] = static_cast<uint8_t>(16 + y * 4 + x);
    const size_t y_bytes = stride * height;
    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 2; ++col) {
            source[y_bytes + row * 3 + col] = static_cast<uint8_t>(40 + row * 2 + col);
            source[y_bytes + 6 + row * 3 + col] = static_cast<uint8_t>(80 + row * 2 + col);
        }
    }

    std::vector<uint8_t> output;
    std::string error;
    const bool yuv_ok = convert_v4l2_to_yuv420(V4L2_PIX_FMT_YUV420, width, height, stride,
                                               source.data(), source.size(), output, error);
    require(yuv_ok, error.c_str());
    require(output.size() == 24, "planar YUV420 output size");
    require(output[3] == 19 && output[4] == 20, "Y rows copied without padding");
    require(output[16] == 40 && output[20] == 80, "U and V planes retained");

    const bool yvu_ok = convert_v4l2_to_yuv420(V4L2_PIX_FMT_YVU420, width, height, stride,
                                               source.data(), source.size(), output, error);
    require(yvu_ok, error.c_str());
    require(output[16] == 80 && output[20] == 40, "YVU planes swapped to I420 order");
}

void test_yuyv_and_uyvy() {
    const int width = 4, height = 2;
    const uint32_t stride = 12; // includes four bytes of row padding
    std::vector<uint8_t> yuyv(stride * height, 0);
    for (int row = 0; row < height; ++row) {
        for (int pair = 0; pair < width / 2; ++pair) {
            uint8_t* p = yuyv.data() + row * stride + pair * 4;
            p[0] = 90; p[1] = 128; p[2] = 160; p[3] = 128;
        }
    }
    std::vector<uint8_t> output;
    std::string error;
    const bool yuyv_ok = convert_v4l2_to_yuv420(V4L2_PIX_FMT_YUYV, width, height, stride,
                                                yuyv.data(), yuyv.size(), output, error);
    require(yuyv_ok, error.c_str());
    require(output.size() == 12, "YUYV converts to tightly packed I420");

    std::vector<uint8_t> uyvy(yuyv.size(), 0);
    for (int row = 0; row < height; ++row) {
        for (int pair = 0; pair < width / 2; ++pair) {
            uint8_t* p = uyvy.data() + row * stride + pair * 4;
            p[0] = 128; p[1] = 90; p[2] = 128; p[3] = 160;
        }
    }
    const bool uyvy_ok = convert_v4l2_to_yuv420(V4L2_PIX_FMT_UYVY, width, height, stride,
                                                uyvy.data(), uyvy.size(), output, error);
    require(uyvy_ok, error.c_str());
    require(output.size() == 12, "UYVY converts to tightly packed I420");
}

void test_nv12_and_rgb() {
    const int width = 4, height = 4;
    const uint32_t stride = 6;
    std::vector<uint8_t> nv12(stride * height * 3 / 2, 128);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            nv12[y * stride + x] = 100;
    std::vector<uint8_t> output;
    std::string error;
    const bool nv12_ok = convert_v4l2_to_yuv420(V4L2_PIX_FMT_NV12, width, height, stride,
                                                nv12.data(), nv12.size(), output, error);
    require(nv12_ok, error.c_str());
    require(output.size() == 24 && output[0] == 100, "NV12 stride-aware conversion");

    std::vector<uint8_t> rgb(width * height * 3, 0);
    for (size_t i = 0; i < rgb.size(); i += 3) {
        rgb[i] = 255; rgb[i + 1] = 0; rgb[i + 2] = 0;
    }
    const bool rgb_ok = convert_v4l2_to_yuv420(V4L2_PIX_FMT_RGB24, width, height, width * 3,
                                               rgb.data(), rgb.size(), output, error);
    require(rgb_ok, error.c_str());
    require(output.size() == 24, "RGB24 converts to I420");

    std::vector<uint8_t> nv21(stride * height * 3 / 2, 128);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            nv21[y * stride + x] = 100;
    const bool nv21_ok = convert_v4l2_to_yuv420(V4L2_PIX_FMT_NV21, width, height, stride,
                                                nv21.data(), nv21.size(), output, error);
    require(nv21_ok, error.c_str());
    require(output.size() == 24, "NV21 converts to tightly packed I420");

    std::vector<uint8_t> bgr(width * height * 3, 0);
    for (size_t i = 0; i < bgr.size(); i += 3) {
        bgr[i] = 0; bgr[i + 1] = 0; bgr[i + 2] = 255;
    }
    const bool bgr_ok = convert_v4l2_to_yuv420(V4L2_PIX_FMT_BGR24, width, height, width * 3,
                                               bgr.data(), bgr.size(), output, error);
    require(bgr_ok, error.c_str());
    require(output.size() == 24, "BGR24 converts to I420");
}

void test_mjpeg() {
    cv::Mat image(4, 4, CV_8UC3, cv::Scalar(20, 80, 160));
    std::vector<uint8_t> jpeg;
    require(cv::imencode(".jpg", image, jpeg), "create synthetic JPEG input");
    std::vector<uint8_t> output;
    std::string error;
    const bool mjpeg_ok = convert_v4l2_to_yuv420(V4L2_PIX_FMT_MJPEG, 4, 4, 0,
                                                 jpeg.data(), jpeg.size(), output, error);
    require(mjpeg_ok, error.c_str());
    require(output.size() == 24, "MJPEG decodes and converts to I420");
}

void test_i420_and_yv12_to_bgr() {
    const int width = 4, height = 4;
    const size_t y_size = width * height;
    const size_t chroma_size = y_size / 4;
    std::vector<uint8_t> i420(y_size + 2 * chroma_size, 0);
    std::fill(i420.begin(), i420.begin() + y_size, 100);
    std::fill(i420.begin() + y_size, i420.begin() + y_size + chroma_size, 90); // U
    std::fill(i420.begin() + y_size + chroma_size, i420.end(), 180); // V
    std::vector<uint8_t> yv12(y_size + 2 * chroma_size, 0);
    std::fill(yv12.begin(), yv12.begin() + y_size, 100);
    std::fill(yv12.begin() + y_size, yv12.begin() + y_size + chroma_size, 180); // V
    std::fill(yv12.begin() + y_size + chroma_size, yv12.end(), 90); // U

    cv::Mat bgr_i420, bgr_yv12;
    std::string error;
    require(fpv_streamer::convert_yuv420_to_bgr(V4L2_PIX_FMT_YUV420, width, height,
                                                i420.data(), i420.size(), bgr_i420, error),
            error.c_str());
    require(fpv_streamer::convert_yuv420_to_bgr(V4L2_PIX_FMT_YVU420, width, height,
                                                yv12.data(), yv12.size(), bgr_yv12, error),
            error.c_str());
    require(bgr_i420.type() == CV_8UC3 && bgr_i420.cols == width && bgr_i420.rows == height,
            "I420 conversion returns an owned BGR image of the requested dimensions");
    require(cv::norm(bgr_i420, bgr_yv12, cv::NORM_INF) == 0,
            "I420 and equivalent YV12 plane ordering produce identical BGR output");
    require(bgr_i420.data != i420.data(), "BGR output does not alias source storage");

    cv::Mat invalid;
    require(!fpv_streamer::convert_yuv420_to_bgr(V4L2_PIX_FMT_YUV420, width, height,
                                                i420.data(), i420.size() - 1, invalid, error),
            "truncated I420 input is rejected before OpenCV reads it");
    require(invalid.empty(), "failed conversion leaves no partial output");
}

void test_invalid_inputs() {
    std::vector<uint8_t> source(8, 0), output;
    std::string error;
    require(!convert_v4l2_to_yuv420(V4L2_PIX_FMT_YUYV, 3, 2, 6,
                                    source.data(), source.size(), output, error),
            "odd dimensions rejected");
    require(!convert_v4l2_to_yuv420(V4L2_PIX_FMT_YUYV, 4, 2, 8,
                                    source.data(), 4, output, error),
            "truncated packed frame rejected");
    require(!convert_v4l2_to_yuv420(V4L2_PIX_FMT_H264, 4, 2, 0,
                                    source.data(), source.size(), output, error),
            "compressed H264 input rejected until decoder support exists");
    require(!convert_v4l2_to_yuv420(V4L2_PIX_FMT_NV12, 4, 4, 5,
                                    source.data(), source.size(), output, error),
            "odd NV12 stride rejected");
    require(!convert_v4l2_to_yuv420(V4L2_PIX_FMT_YUYV, 4, 2, 9,
                                    source.data(), source.size(), output, error),
            "odd packed 4:2:2 stride rejected");
    require(!convert_v4l2_to_yuv420(V4L2_PIX_FMT_YUV420, 4, 4, 6,
                                    source.data(), source.size(), output, error),
            "truncated planar YUV420 buffer rejected");
}

} // namespace

int main() {
    test_planar_stride_and_plane_order();
    test_yuyv_and_uyvy();
    test_nv12_and_rgb();
    test_mjpeg();
    test_i420_and_yv12_to_bgr();
    test_invalid_inputs();
    std::cout << "All V4L2 pixel conversion tests passed" << std::endl;
    return 0;
}
