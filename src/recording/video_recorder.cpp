#include "recording/video_recorder.h"

#include "utils/utils.h"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <ctime>
#include <limits>
#include <iomanip>
#include <sstream>
#include <system_error>
#include <unistd.h>

namespace fpv_streamer {

namespace {
constexpr int64_t kRtpClock = 90000;

std::string ffmpeg_error(int error) {
    char buffer[AV_ERROR_MAX_STRING_SIZE] = {};
    av_strerror(error, buffer, sizeof(buffer));
    return std::string(buffer);
}
}

VideoRecorder::VideoRecorder(const RecordingConfig& recording_config,
                             const VideoConfig& video_config)
    : recording_config_(recording_config), video_config_(video_config) {
    if (video_config_.output_encoder == "h264") {
        codec_id_ = AV_CODEC_ID_H264;
    } else if (video_config_.output_encoder == "h265") {
        codec_id_ = AV_CODEC_ID_HEVC;
    }
}

VideoRecorder::~VideoRecorder() {
    stop();
}

bool VideoRecorder::initialize() {
    if (!recording_config_.enable_recording) {
        set_error("Recording is disabled");
        return false;
    }
    if (recording_config_.format != "mpegts") {
        set_error("Only MPEG-TS recording is currently supported");
        return false;
    }
    if (codec_id_ != AV_CODEC_ID_H264 && codec_id_ != AV_CODEC_ID_HEVC) {
        set_error("Recording supports H.264 and H.265 only");
        return false;
    }
    if (video_config_.width <= 0 || video_config_.height <= 0 || video_config_.fps <= 0) {
        set_error("Invalid video dimensions or frame rate for recording");
        return false;
    }
    if (recording_config_.queue_max_frames <= 0 || recording_config_.queue_max_bytes == 0) {
        set_error("Recording queue limits must be greater than zero");
        return false;
    }

    std::error_code error;
    std::filesystem::create_directories(recording_config_.output_directory, error);
    if (error || !std::filesystem::is_directory(recording_config_.output_directory)) {
        set_error("Cannot create recording directory '" + recording_config_.output_directory +
                  "': " + (error ? error.message() : "not a directory"));
        return false;
    }
    if (::access(recording_config_.output_directory.c_str(), W_OK) != 0) {
        set_error("Recording directory is not writable: " + recording_config_.output_directory +
                  " (" + std::strerror(errno) + ")");
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = false;
        queued_bytes_ = 0;
        queue_.clear();
    }
    healthy_.store(true);
    accepting_.store(true);
    running_.store(true);

    try {
        worker_ = std::thread(&VideoRecorder::worker_loop, this);
    } catch (const std::exception& exception) {
        running_.store(false);
        accepting_.store(false);
        healthy_.store(false);
        set_error("Cannot start recorder worker: " + std::string(exception.what()));
        return false;
    }

    Logger::info("Video recorder initialized: MPEG-TS " +
                 std::string(codec_id_ == AV_CODEC_ID_H264 ? "H.264" : "H.265") +
                 " -> " + recording_config_.output_directory);
    return true;
}

bool VideoRecorder::enqueue(EncodedFrame&& frame) {
    if (!accepting_.load() || !healthy_.load() || frame.data.empty()) {
        frames_dropped_.fetch_add(1);
        return false;
    }
    if (frame.codec_id != codec_id_) {
        frames_dropped_.fetch_add(1);
        set_error("Encoded packet codec does not match configured recorder codec");
        return false;
    }
    if (frame.data.size() > recording_config_.queue_max_bytes ||
        frame.data.size() > static_cast<size_t>(std::numeric_limits<int>::max())) {
        frames_dropped_.fetch_add(1);
        return false;
    }

    std::unique_lock<std::mutex> lock(mutex_, std::try_to_lock);
    if (!lock.owns_lock()) {
        frames_dropped_.fetch_add(1);
        return false;
    }

    if (stopping_ || queue_.size() >= static_cast<size_t>(recording_config_.queue_max_frames) ||
        queued_bytes_ + frame.data.size() > recording_config_.queue_max_bytes) {
        frames_dropped_.fetch_add(1);
        return false;
    }

    queued_bytes_ += frame.data.size();
    queue_.push_back(std::move(frame));
    lock.unlock();
    condition_.notify_one();
    return true;
}

void VideoRecorder::stop() {
    accepting_.store(false);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
    }
    condition_.notify_all();

    if (worker_.joinable()) {
        worker_.join();
    }
    running_.store(false);
    close_segment();
}

void VideoRecorder::worker_loop() {
    while (true) {
        EncodedFrame frame;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            condition_.wait(lock, [this] { return stopping_ || !queue_.empty(); });
            if (queue_.empty() && stopping_) {
                break;
            }
            frame = std::move(queue_.front());
            queued_bytes_ -= frame.data.size();
            queue_.pop_front();
        }

        if (!healthy_.load()) {
            frames_dropped_.fetch_add(1);
            continue;
        }
        if (!write_packet(frame)) {
            healthy_.store(false);
            accepting_.store(false);
            close_segment();
        }
    }

    close_segment();
    running_.store(false);
}

bool VideoRecorder::write_packet(const EncodedFrame& frame) {
    const int64_t pts = frame.pts_90k != AV_NOPTS_VALUE
                            ? frame.pts_90k
                            : static_cast<int64_t>(frame.timestamp);
    const int64_t dts = frame.dts_90k != AV_NOPTS_VALUE ? frame.dts_90k : pts;
    const int64_t duration = frame.duration_90k > 0
                                 ? frame.duration_90k
                                 : std::max<int64_t>(1, kRtpClock / video_config_.fps);

    if (dts != pts || (last_pts_ != AV_NOPTS_VALUE && pts <= last_pts_)) {
        set_error("Non-monotonic or unsupported encoded packet timestamps");
        return false;
    }

    const uint64_t max_bytes = recording_config_.max_file_size_mb > 0
                                   ? static_cast<uint64_t>(recording_config_.max_file_size_mb) * 1024u * 1024u
                                   : 0;
    const bool duration_limit = recording_config_.max_file_duration_sec > 0 &&
                                segment_start_pts_ != AV_NOPTS_VALUE &&
                                pts - segment_start_pts_ >=
                                    static_cast<int64_t>(recording_config_.max_file_duration_sec) * kRtpClock;
    const bool size_limit = max_bytes > 0 && segment_bytes_ >= max_bytes;

    if (format_context_ && frame.is_keyframe && (duration_limit || size_limit)) {
        if (!close_segment()) {
            return false;
        }
    }
    if (!format_context_ && !open_segment(pts)) {
        return false;
    }

    AVPacket* packet = av_packet_alloc();
    if (!packet) {
        set_error("Cannot allocate FFmpeg packet for recording");
        return false;
    }

    int result = av_new_packet(packet, static_cast<int>(frame.data.size()));
    if (result < 0) {
        av_packet_free(&packet);
        set_error("Cannot allocate packet data: " + ffmpeg_error(result));
        return false;
    }
    std::memcpy(packet->data, frame.data.data(), frame.data.size());
    packet->stream_index = stream_->index;
    packet->pts = av_rescale_q(pts, AVRational{1, static_cast<int>(kRtpClock)}, stream_->time_base);
    packet->dts = av_rescale_q(dts, AVRational{1, static_cast<int>(kRtpClock)}, stream_->time_base);
    packet->duration = av_rescale_q(duration, AVRational{1, static_cast<int>(kRtpClock)}, stream_->time_base);
    if (frame.is_keyframe) {
        packet->flags |= AV_PKT_FLAG_KEY;
    }

    result = av_interleaved_write_frame(format_context_, packet);
    av_packet_free(&packet);
    if (result < 0) {
        set_error("FFmpeg muxing failed: " + ffmpeg_error(result));
        return false;
    }

    if (segment_start_pts_ == AV_NOPTS_VALUE) {
        segment_start_pts_ = pts;
    }
    last_pts_ = pts;
    segment_bytes_ += frame.data.size();
    frames_written_.fetch_add(1);
    bytes_written_.fetch_add(frame.data.size());
    return true;
}

bool VideoRecorder::open_segment(int64_t first_pts) {
    final_path_ = make_segment_path();
    partial_path_ = final_path_;
    partial_path_ += ".partial";

    int result = avformat_alloc_output_context2(&format_context_, nullptr, "mpegts",
                                                partial_path_.c_str());
    if (result < 0 || !format_context_) {
        set_error("Cannot allocate MPEG-TS muxer: " + ffmpeg_error(result));
        format_context_ = nullptr;
        return false;
    }

    stream_ = avformat_new_stream(format_context_, nullptr);
    if (!stream_) {
        set_error("Cannot create MPEG-TS video stream");
        close_segment();
        return false;
    }

    stream_->time_base = AVRational{1, static_cast<int>(kRtpClock)};
    stream_->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
    stream_->codecpar->codec_id = codec_id_;
    stream_->codecpar->codec_tag = 0;
    stream_->codecpar->width = video_config_.width;
    stream_->codecpar->height = video_config_.height;
    stream_->codecpar->format = AV_PIX_FMT_YUV420P;
    stream_->codecpar->bit_rate = video_config_.bitrate;

    if (!(format_context_->oformat->flags & AVFMT_NOFILE)) {
        result = avio_open(&format_context_->pb, partial_path_.c_str(), AVIO_FLAG_WRITE);
        if (result < 0) {
            set_error("Cannot open recording segment: " + ffmpeg_error(result));
            close_segment();
            return false;
        }
    }

    result = avformat_write_header(format_context_, nullptr);
    if (result < 0) {
        set_error("Cannot write MPEG-TS header: " + ffmpeg_error(result));
        close_segment();
        return false;
    }
    header_written_ = true;

    segment_start_pts_ = first_pts;
    segment_bytes_ = 0;
    Logger::info("Recording segment started: " + partial_path_.string());
    return true;
}

bool VideoRecorder::close_segment() {
    if (!format_context_) {
        stream_ = nullptr;
        return true;
    }

    bool success = header_written_;
    if (format_context_->pb && !(format_context_->oformat->flags & AVFMT_NOFILE)) {
        if (!header_written_) {
            set_error("Cannot finalize recording segment without a valid muxer header");
            success = false;
        }
        const int trailer_result = header_written_ ? av_write_trailer(format_context_) : 0;
        if (trailer_result < 0) {
            set_error("Cannot finalize recording segment: " + ffmpeg_error(trailer_result));
            success = false;
        }
        const int close_result = avio_closep(&format_context_->pb);
        if (close_result < 0) {
            set_error("Cannot close recording segment: " + ffmpeg_error(close_result));
            success = false;
        }
    }

    avformat_free_context(format_context_);
    format_context_ = nullptr;
    stream_ = nullptr;
    header_written_ = false;

    if (success && !partial_path_.empty() && std::filesystem::exists(partial_path_)) {
        std::error_code error;
        std::filesystem::rename(partial_path_, final_path_, error);
        if (error) {
            set_error("Cannot finalize recording filename: " + error.message());
            success = false;
        } else {
            Logger::info("Recording segment finalized: " + final_path_.string());
        }
    }
    partial_path_.clear();
    final_path_.clear();
    segment_start_pts_ = AV_NOPTS_VALUE;
    segment_bytes_ = 0;
    return success;
}

std::filesystem::path VideoRecorder::make_segment_path() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm local_time{};
    localtime_r(&time, &local_time);

    const std::string timestamp = [&local_time]() {
        std::ostringstream value;
        value << std::put_time(&local_time, "%Y%m%d_%H%M%S");
        return value.str();
    }();
    std::filesystem::path candidate;
    do {
        std::ostringstream name;
        name << "fpv_" << timestamp << "_" << segment_index_++ << ".ts";
        candidate = std::filesystem::path(recording_config_.output_directory) / name.str();
    } while (std::filesystem::exists(candidate) || std::filesystem::exists(candidate.string() + ".partial"));
    return candidate;
}

void VideoRecorder::set_error(const std::string& message) {
    {
        std::lock_guard<std::mutex> lock(error_mutex_);
        last_error_ = message;
    }
    Logger::error("Video recorder: " + message);
}

std::string VideoRecorder::get_last_error() const {
    std::lock_guard<std::mutex> lock(error_mutex_);
    return last_error_;
}

} // namespace fpv_streamer
