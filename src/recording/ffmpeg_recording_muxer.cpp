#include "recording/recording_muxer.h"

#include "utils/utils.h"

#include <cstring>
#include <system_error>

extern "C" {
#include <libavformat/avformat.h>
}

namespace fpv_streamer {

namespace {
constexpr int64_t kRtpClock = 90000;
}

class FfmpegRecordingMuxer final : public IRecordingMuxer {
public:
    ~FfmpegRecordingMuxer() override { close_segment(false); }

    bool open_segment(const std::filesystem::path& final_path,
                      const RecordingMuxerConfig& config,
                      int64_t first_pts) override {
        if (format_context_ && !close_segment(false)) {
            return false;
        }

        final_path_ = final_path;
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
            close_segment(false);
            return false;
        }

        stream_->time_base = AVRational{1, static_cast<int>(kRtpClock)};
        stream_->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
        stream_->codecpar->codec_id = config.codec_id;
        stream_->codecpar->codec_tag = 0;
        stream_->codecpar->width = config.width;
        stream_->codecpar->height = config.height;
        stream_->codecpar->format = AV_PIX_FMT_YUV420P;
        stream_->codecpar->bit_rate = config.bitrate;

        if (!(format_context_->oformat->flags & AVFMT_NOFILE)) {
            result = avio_open(&format_context_->pb, partial_path_.c_str(), AVIO_FLAG_WRITE);
            if (result < 0) {
                set_error("Cannot open recording segment: " + ffmpeg_error(result));
                close_segment(false);
                return false;
            }
        }

        result = avformat_write_header(format_context_, nullptr);
        if (result < 0) {
            set_error("Cannot write MPEG-TS header: " + ffmpeg_error(result));
            close_segment(false);
            return false;
        }
        header_written_ = true;
        Logger::info("Recording segment started: " + partial_path_.string());
        (void)first_pts;
        return true;
    }

    bool write_packet(const EncodedFrame& frame, int64_t pts,
                      int64_t dts, int64_t duration) override {
        if (!format_context_ || !stream_ || !header_written_) {
            set_error("Recording muxer is not open");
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
        packet->pts = av_rescale_q(pts, AVRational{1, static_cast<int>(kRtpClock)},
                                   stream_->time_base);
        packet->dts = av_rescale_q(dts, AVRational{1, static_cast<int>(kRtpClock)},
                                   stream_->time_base);
        packet->duration = av_rescale_q(duration, AVRational{1, static_cast<int>(kRtpClock)},
                                        stream_->time_base);
        if (frame.is_keyframe) {
            packet->flags |= AV_PKT_FLAG_KEY;
        }

        result = av_interleaved_write_frame(format_context_, packet);
        av_packet_free(&packet);
        if (result < 0) {
            set_error("FFmpeg muxing failed: " + ffmpeg_error(result));
            return false;
        }
        return true;
    }

    bool close_segment(bool finalize) override {
        if (!format_context_) {
            stream_ = nullptr;
            return true;
        }

        bool success = true;
        if (format_context_->pb && !(format_context_->oformat->flags & AVFMT_NOFILE)) {
            if (finalize && !header_written_) {
                set_error("Cannot finalize recording segment without a valid muxer header");
                success = false;
            }
            const int trailer_result = (header_written_ && finalize) ? av_write_trailer(format_context_) : 0;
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

        if (success && finalize && !partial_path_.empty() && std::filesystem::exists(partial_path_)) {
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
        return success;
    }

    std::string get_last_error() const override { return last_error_; }

private:
    static std::string ffmpeg_error(int error) {
        char buffer[AV_ERROR_MAX_STRING_SIZE] = {};
        av_strerror(error, buffer, sizeof(buffer));
        return std::string(buffer);
    }

    void set_error(const std::string& message) {
        last_error_ = message;
        Logger::error("Video recorder muxer: " + message);
    }

    AVFormatContext* format_context_ = nullptr;
    AVStream* stream_ = nullptr;
    bool header_written_ = false;
    std::filesystem::path partial_path_;
    std::filesystem::path final_path_;
    std::string last_error_;
};

std::unique_ptr<IRecordingMuxer> make_ffmpeg_recording_muxer() {
    return std::make_unique<FfmpegRecordingMuxer>();
}

} // namespace fpv_streamer
