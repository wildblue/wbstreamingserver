#pragma once

#include <memory>

#include "video/video_frame.h"

namespace fpv_streamer {

// Non-blocking boundary around a camera/device frame source. Returning nullptr
// means no frame is ready at this poll; implementations must not wait for one.
class IVideoFrameSource {
public:
    virtual ~IVideoFrameSource() = default;
    virtual std::unique_ptr<VideoFrame> try_capture_frame() = 0;
};

} // namespace fpv_streamer
