#pragma once

#include <atomic>
#include <cstddef>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "config/config_manager.h"
#include "recording/recording_muxer.h"
#include "video/encoder.h"

namespace fpv_streamer {

// Asynchronous, bounded recorder. The injected muxer is owned and called only
// by the worker thread, keeping storage and codec I/O outside the live path.
class VideoRecorder {
public:
    VideoRecorder(const RecordingConfig& recording_config, const VideoConfig& video_config,
                  std::unique_ptr<IRecordingMuxer> muxer = nullptr);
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
    size_t get_queue_depth() const { return queue_depth_.load(); }
    size_t get_queue_high_watermark() const { return queue_high_watermark_.load(); }
    std::string get_last_error() const;

private:
    void worker_loop();
    bool write_packet(const EncodedFrame& frame);
    bool open_segment(int64_t first_pts);
    bool close_segment(bool finalize = true);
    void set_error(const std::string& message);
    std::filesystem::path make_segment_path();

    RecordingConfig recording_config_;
    VideoConfig video_config_;
    AVCodecID codec_id_ = AV_CODEC_ID_NONE;
    std::unique_ptr<IRecordingMuxer> muxer_;

    std::atomic<bool> healthy_{false};
    std::atomic<bool> accepting_{false};
    std::atomic<bool> running_{false};
    std::atomic<uint64_t> frames_written_{0};
    std::atomic<uint64_t> frames_dropped_{0};
    std::atomic<uint64_t> bytes_written_{0};
    std::atomic<size_t> queue_depth_{0};
    std::atomic<size_t> queue_high_watermark_{0};

    mutable std::mutex mutex_;
    std::condition_variable condition_;
    std::deque<EncodedFrame> queue_;
    size_t queued_bytes_ = 0;
    bool stopping_ = false;

    std::thread worker_;
    std::string last_error_;
    mutable std::mutex error_mutex_;

    bool segment_open_ = false;
    int64_t segment_start_pts_ = AV_NOPTS_VALUE;
    int64_t last_pts_ = AV_NOPTS_VALUE;
    uint64_t segment_bytes_ = 0;
    uint64_t segment_index_ = 0;
};

} // namespace fpv_streamer
