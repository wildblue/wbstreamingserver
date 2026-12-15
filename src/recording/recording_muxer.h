#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

#include "video/encoder.h"

namespace fpv_streamer {

struct RecordingMuxerConfig {
    AVCodecID codec_id = AV_CODEC_ID_NONE;
    int width = 0;
    int height = 0;
    int bitrate = 0;
};

// Worker-thread-only output boundary. Implementations must not retain references
// to EncodedFrame data after write_packet returns.
class IRecordingMuxer {
public:
    virtual ~IRecordingMuxer() = default;
    virtual bool open_segment(const std::filesystem::path& final_path,
                              const RecordingMuxerConfig& config,
                              int64_t first_pts) = 0;
    virtual bool write_packet(const EncodedFrame& frame, int64_t pts,
                              int64_t dts, int64_t duration) = 0;
    virtual bool close_segment(bool finalize) = 0;
    virtual std::string get_last_error() const = 0;
};

std::unique_ptr<IRecordingMuxer> make_ffmpeg_recording_muxer();

} // namespace fpv_streamer
