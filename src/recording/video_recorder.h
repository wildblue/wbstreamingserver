#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>

extern "C" {
#include <libavformat/avformat.h>
}

#include "config/config_manager.h"
#include "video/encoder.h"

namespace fpv_streamer {

// Asynchronous, bounded recorder for the encoded H.264/H.265 stream.
// Disk I/O and muxing happen only on the worker thread, never on the live
// frame-processing thread.
class VideoRecorder {
public:
    VideoRecorder(const RecordingConfig& recording_config, const VideoConfig& video_config);
    ~VideoRecorder();

    VideoRecorder(const VideoRecorder&) = delete;
    VideoRecorder& operator=(const VideoRecorder&) = delete;

    bool initialize();
    bool enqueue(EncodedFrame&& frame);
    void stop();

    bool is_healthy() const { return healthy_.load(); }
    uint64_t get_frames_written() const { return frames_written_.load(); }
    uint64_t get_frames_dropped() const { return frames_dropped_.load(); }
    uint64_t get_bytes_written() const { return bytes_written_.load(); }
    std::string get_last_error() const;

private:
    void worker_loop();
    bool write_packet(const EncodedFrame& frame);
    bool open_segment(int64_t first_pts);
    bool close_segment();
    void set_error(const std::string& message);
    std::filesystem::path make_segment_path();

    RecordingConfig recording_config_;
    VideoConfig video_config_;
    AVCodecID codec_id_ = AV_CODEC_ID_NONE;

    std::atomic<bool> healthy_{false};
    std::atomic<bool> accepting_{false};
    std::atomic<bool> running_{false};
    std::atomic<uint64_t> frames_written_{0};
    std::atomic<uint64_t> frames_dropped_{0};
    std::atomic<uint64_t> bytes_written_{0};

    mutable std::mutex mutex_;
    std::condition_variable condition_;
    std::deque<EncodedFrame> queue_;
    size_t queued_bytes_ = 0;
    bool stopping_ = false;

    std::thread worker_;
    std::string last_error_;
    mutable std::mutex error_mutex_;

    AVFormatContext* format_context_ = nullptr;
    AVStream* stream_ = nullptr;
    bool header_written_ = false;
    std::filesystem::path partial_path_;
    std::filesystem::path final_path_;
    int64_t segment_start_pts_ = AV_NOPTS_VALUE;
    int64_t last_pts_ = AV_NOPTS_VALUE;
    uint64_t segment_bytes_ = 0;
    uint64_t segment_index_ = 0;
};

} // namespace fpv_streamer
