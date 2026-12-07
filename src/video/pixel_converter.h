#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <linux/videodev2.h>

namespace fpv_streamer {

// Convert one single-planar V4L2 capture buffer into tightly packed YUV420P.
// bytes_per_line is the negotiated V4L2 bytesperline value. The output is
// exactly width*height*3/2 bytes, with no row padding.
bool convert_v4l2_to_yuv420(uint32_t pixel_format,
                            int width,
                            int height,
                            uint32_t bytes_per_line,
                            const uint8_t* source,
                            size_t source_size,
                            std::vector<uint8_t>& output,
                            std::string& error);

} // namespace fpv_streamer
