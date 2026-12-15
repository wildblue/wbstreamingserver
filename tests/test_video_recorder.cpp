#include "recording/video_recorder.h"
#include "utils/utils.h"

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <mutex>
#include <spawn.h>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>

using namespace fpv_streamer;

extern char** environ;

namespace {

struct FakeMuxerState {
    std::mutex mutex;
    std::condition_variable condition;
    bool block_first_write = false;
    bool release_first_write = false;
    bool first_write_entered = false;
    bool fail_first_write = false;
    bool fail_open_segment = false;
    bool fail_finalize_segment = false;
    size_t write_attempts = 0;
    size_t successful_writes = 0;
    size_t close_calls = 0;
    bool last_close_finalize = true;
    std::string last_error;
    std::filesystem::path final_path;
    std::filesystem::path partial_path;
    std::vector<std::filesystem::path> final_paths;
    std::vector<std::filesystem::path> partial_paths;
    std::vector<int64_t> segment_first_pts;
    size_t open_calls = 0;
};

class FakeRecordingMuxer final : public IRecordingMuxer {
public:
    explicit FakeRecordingMuxer(std::shared_ptr<FakeMuxerState> state)
        : state_(std::move(state)) {}

    bool open_segment(const std::filesystem::path& final_path, const RecordingMuxerConfig&,
                      int64_t first_pts) override {
        std::lock_guard<std::mutex> lock(state_->mutex);
        state_->final_path = final_path;
        state_->partial_path = final_path;
        state_->partial_path += ".partial";
        state_->final_paths.push_back(state_->final_path);
        state_->partial_paths.push_back(state_->partial_path);
        state_->segment_first_pts.push_back(first_pts);
        ++state_->open_calls;
        if (state_->fail_open_segment) {
            state_->last_error = "injected segment-open failure";
            return false;
        }
        std::ofstream output(state_->partial_path, std::ios::binary);
        output << "test partial";
        if (!output) {
            state_->last_error = "cannot create fake partial file";
            return false;
        }
        return true;
    }

    bool write_packet(const EncodedFrame&, int64_t, int64_t, int64_t) override {
        std::unique_lock<std::mutex> lock(state_->mutex);
        ++state_->write_attempts;
        if (state_->block_first_write && state_->write_attempts == 1) {
            state_->first_write_entered = true;
            state_->condition.notify_all();
            state_->condition.wait(lock, [this] { return state_->release_first_write; });
        }
        if (state_->fail_first_write && state_->write_attempts == 1) {
            state_->last_error = "injected storage write failure";
            return false;
        }
        ++state_->successful_writes;
        state_->condition.notify_all();
        return true;
    }

    bool close_segment(bool finalize) override {
        std::lock_guard<std::mutex> lock(state_->mutex);
        ++state_->close_calls;
        state_->last_close_finalize = finalize;
        if (finalize && state_->fail_finalize_segment) {
            state_->last_error = "injected segment-finalize failure";
            return false;
        }
        if (finalize && !state_->partial_path.empty() &&
            std::filesystem::exists(state_->partial_path)) {
            std::error_code error;
            std::filesystem::rename(state_->partial_path, state_->final_path, error);
            if (error) {
                state_->last_error = "fake finalize failed: " + error.message();
                return false;
            }
        }
        return true;
    }

    std::string get_last_error() const override {
        std::lock_guard<std::mutex> lock(state_->mutex);
        return state_->last_error;
    }

private:
    std::shared_ptr<FakeMuxerState> state_;
};

EncodedFrame make_packet_at(uint32_t sequence, int64_t pts, bool keyframe) {
    EncodedFrame frame;
    frame.data = {static_cast<uint8_t>(sequence + 1)};
    frame.codec_id = AV_CODEC_ID_H264;
    frame.timestamp = static_cast<uint64_t>(pts);
    frame.pts_90k = pts;
    frame.dts_90k = pts;
    frame.duration_90k = 3000;
    frame.sequence = sequence;
    frame.is_keyframe = keyframe;
    return frame;
}

EncodedFrame make_test_packet(uint32_t sequence) {
    return make_packet_at(sequence, static_cast<int64_t>(sequence) * 3000,
                          sequence == 0);
}

bool wait_for_first_write(const std::shared_ptr<FakeMuxerState>& state) {
    std::unique_lock<std::mutex> lock(state->mutex);
    return state->condition.wait_for(lock, std::chrono::seconds(5),
                                     [&state] { return state->first_write_entered; });
}

void release_first_write(const std::shared_ptr<FakeMuxerState>& state) {
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        state->release_first_write = true;
    }
    state->condition.notify_all();
}

bool wait_for_successful_write(const std::shared_ptr<FakeMuxerState>& state) {
    std::unique_lock<std::mutex> lock(state->mutex);
    return state->condition.wait_for(lock, std::chrono::seconds(5),
                                     [&state] { return state->successful_writes > 0; });
}

int run_crash_child(const std::filesystem::path& output_dir,
                    const std::filesystem::path& ready_marker) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = output_dir.string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 4;
    recording.queue_max_bytes = 16;

    std::filesystem::create_directories(output_dir);
    auto state = std::make_shared<FakeMuxerState>();
    VideoRecorder recorder(recording, video, std::make_unique<FakeRecordingMuxer>(state));
    if (!recorder.initialize() || !recorder.enqueue(make_test_packet(0)) ||
        !wait_for_successful_write(state)) {
        return 2;
    }

    {
        std::ofstream marker(ready_marker, std::ios::binary);
        marker << "ready";
        marker.flush();
        if (!marker) {
            return 3;
        }
    }

    // The parent test kills this process while its muxer segment is still open.
    for (;;) {
        ::pause();
    }
}

bool test_process_crash_preserves_partial(const std::filesystem::path& output_root,
                                          const char* executable_path) {
    const auto output_dir = output_root / "process-crash";
    const auto ready_marker = output_dir / "child-ready";
    std::error_code error;
    std::filesystem::create_directories(output_dir, error);
    if (error) {
        std::cerr << "Cannot create process-crash test directory: " << error.message() << "\n";
        return false;
    }

    const auto executable = std::filesystem::canonical(executable_path, error);
    if (error) {
        std::cerr << "Cannot resolve recorder test executable: " << error.message() << "\n";
        return false;
    }

    std::string executable_arg = executable.string();
    std::string mode_arg = "--crash-child";
    std::string output_arg = output_dir.string();
    std::string marker_arg = ready_marker.string();
    char* child_argv[] = {
        executable_arg.data(), mode_arg.data(), output_arg.data(), marker_arg.data(), nullptr
    };
    pid_t child = -1;
    const int spawn_error =
        ::posix_spawn(&child, executable_arg.c_str(), nullptr, nullptr, child_argv, environ);
    if (spawn_error != 0) {
        std::cerr << "Could not spawn recorder crash child: " << spawn_error << "\n";
        return false;
    }

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    bool child_ready = false;
    while (std::chrono::steady_clock::now() < deadline) {
        if (std::filesystem::exists(ready_marker)) {
            child_ready = true;
            break;
        }
        int child_status = 0;
        const pid_t wait_result = ::waitpid(child, &child_status, WNOHANG);
        if (wait_result == child) {
            std::cerr << "Recorder crash child exited before opening its segment\n";
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    if (!child_ready) {
        ::kill(child, SIGKILL);
        int ignored_status = 0;
        ::waitpid(child, &ignored_status, 0);
        std::cerr << "Recorder crash child did not reach its ready marker\n";
        return false;
    }

    if (::kill(child, SIGKILL) != 0) {
        int ignored_status = 0;
        ::waitpid(child, &ignored_status, 0);
        std::cerr << "Could not SIGKILL recorder crash child\n";
        return false;
    }
    int child_status = 0;
    if (::waitpid(child, &child_status, 0) != child || !WIFSIGNALED(child_status) ||
        WTERMSIG(child_status) != SIGKILL) {
        std::cerr << "Recorder child did not terminate by SIGKILL as expected\n";
        return false;
    }

    std::vector<std::filesystem::path> partial_files;
    for (const auto& entry : std::filesystem::directory_iterator(output_dir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".partial") {
            partial_files.push_back(entry.path());
        }
    }
    if (partial_files.size() != 1) {
        std::cerr << "Expected exactly one crash-left partial file, found "
                  << partial_files.size() << "\n";
        return false;
    }

    const auto partial_path = partial_files.front();
    auto final_path = partial_path;
    final_path.replace_extension();
    const auto read_contents = [](const std::filesystem::path& path) {
        std::ifstream input(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(input),
                           std::istreambuf_iterator<char>());
    };
    const std::string original_contents = read_contents(partial_path);
    if (original_contents != "test partial" || std::filesystem::exists(final_path)) {
        std::cerr << "Crash did not leave the expected unfinalized partial segment\n";
        return false;
    }

    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.output_encoder = "h264";
    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = output_dir.string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 4;
    recording.queue_max_bytes = 16;
    auto state = std::make_shared<FakeMuxerState>();
    VideoRecorder recovery_probe(recording, video, std::make_unique<FakeRecordingMuxer>(state));
    if (!recovery_probe.initialize()) {
        recovery_probe.stop();
        std::cerr << "Fresh recorder could not initialize beside a crash-left partial\n";
        return false;
    }
    recovery_probe.stop();

    size_t open_calls = 0;
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        open_calls = state->open_calls;
    }
    if (!std::filesystem::exists(partial_path) || std::filesystem::exists(final_path) ||
        read_contents(partial_path) != original_contents || open_calls != 0) {
        std::cerr << "Fresh startup changed or auto-promoted the crash-left partial\n";
        return false;
    }

    std::cout << "PASS recorder preserves partial file after child-process SIGKILL\n";
    return true;
}

bool test_slow_muxer_queue_backpressure(const std::filesystem::path& output_root) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / "slow-muxer").string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 2;
    recording.queue_max_bytes = 4;

    auto state = std::make_shared<FakeMuxerState>();
    state->block_first_write = true;
    VideoRecorder recorder(recording, video, std::make_unique<FakeRecordingMuxer>(state));
    if (!recorder.initialize() || !recorder.enqueue(make_test_packet(0)) ||
        !wait_for_first_write(state)) {
        release_first_write(state);
        recorder.stop();
        std::cerr << "Slow-muxer worker did not enter its deterministic write gate\n";
        return false;
    }

    const bool accepted_one = recorder.enqueue(make_test_packet(1));
    const bool accepted_two = recorder.enqueue(make_test_packet(2));
    const bool rejected_three = !recorder.enqueue(make_test_packet(3));
    const bool queue_bounded = recorder.get_queue_depth() == 2 &&
                               recorder.get_queue_high_watermark() == 2 &&
                               recorder.get_frames_dropped() == 1;

    release_first_write(state);
    recorder.stop();

    if (!accepted_one || !accepted_two || !rejected_three || !queue_bounded ||
        !recorder.is_healthy() || recorder.get_frames_written() != 3 ||
        recorder.get_queue_depth() != 0) {
        std::cerr << "Slow-muxer backpressure mismatch: depth=" << recorder.get_queue_depth()
                  << " high_water=" << recorder.get_queue_high_watermark()
                  << " written=" << recorder.get_frames_written()
                  << " dropped=" << recorder.get_frames_dropped()
                  << " healthy=" << recorder.is_healthy() << "\n";
        return false;
    }

    bool finalized = false;
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        finalized = std::filesystem::exists(state->final_path);
    }
    if (!finalized) {
        std::cerr << "Slow-muxer test did not finalize its segment\n";
        return false;
    }

    std::cout << "PASS recorder queue remains bounded while muxer is blocked\n";
    return true;
}

bool test_slow_muxer_byte_budget(const std::filesystem::path& output_root) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / "byte-budget").string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 8;
    recording.queue_max_bytes = 2;

    auto state = std::make_shared<FakeMuxerState>();
    state->block_first_write = true;
    VideoRecorder recorder(recording, video, std::make_unique<FakeRecordingMuxer>(state));
    if (!recorder.initialize() || !recorder.enqueue(make_test_packet(0)) ||
        !wait_for_first_write(state)) {
        release_first_write(state);
        recorder.stop();
        std::cerr << "Byte-budget worker did not enter its deterministic write gate\n";
        return false;
    }

    const bool accepted_one = recorder.enqueue(make_test_packet(1));
    const bool accepted_two = recorder.enqueue(make_test_packet(2));
    const bool rejected_three = !recorder.enqueue(make_test_packet(3));
    const bool byte_budget_enforced = recorder.get_queue_depth() == 2 &&
                                      recorder.get_queue_high_watermark() == 2 &&
                                      recorder.get_frames_dropped() == 1;

    release_first_write(state);
    recorder.stop();

    if (!accepted_one || !accepted_two || !rejected_three || !byte_budget_enforced ||
        !recorder.is_healthy() || recorder.get_frames_written() != 3 ||
        recorder.get_frames_dropped() != 1 || recorder.get_queue_depth() != 0) {
        std::cerr << "Byte-budget backpressure mismatch: depth=" << recorder.get_queue_depth()
                  << " high_water=" << recorder.get_queue_high_watermark()
                  << " written=" << recorder.get_frames_written()
                  << " dropped=" << recorder.get_frames_dropped()
                  << " healthy=" << recorder.is_healthy() << "\n";
        return false;
    }

    std::cout << "PASS recorder enforces queued-byte budget while muxer is blocked\n";
    return true;
}

bool test_duration_rotation_preserves_timestamp_progression(
    const std::filesystem::path& output_root) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / "duration-rotation").string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 1;
    recording.queue_max_frames = 8;
    recording.queue_max_bytes = 64;

    auto state = std::make_shared<FakeMuxerState>();
    VideoRecorder recorder(recording, video, std::make_unique<FakeRecordingMuxer>(state));
    if (!recorder.initialize() ||
        !recorder.enqueue(make_packet_at(0, 0, true)) ||
        !recorder.enqueue(make_packet_at(1, 45000, false)) ||
        !recorder.enqueue(make_packet_at(2, 90000, true))) {
        recorder.stop();
        std::cerr << "Could not enqueue duration-rotation fixtures\n";
        return false;
    }
    recorder.stop();

    bool segments_finalized = false;
    bool timestamps_correct = false;
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        segments_finalized = state->open_calls == 2 && state->close_calls == 2 &&
                             state->final_paths.size() == 2 &&
                             std::filesystem::exists(state->final_paths[0]) &&
                             std::filesystem::exists(state->final_paths[1]) &&
                             !std::filesystem::exists(state->partial_paths[0]) &&
                             !std::filesystem::exists(state->partial_paths[1]);
        timestamps_correct = state->segment_first_pts.size() == 2 &&
                             state->segment_first_pts[0] == 0 &&
                             state->segment_first_pts[1] == 90000;
    }
    if (!recorder.is_healthy() || recorder.get_frames_written() != 3 ||
        recorder.get_frames_dropped() != 0 || !segments_finalized || !timestamps_correct) {
        std::cerr << "Duration rotation mismatch: written=" << recorder.get_frames_written()
                  << " dropped=" << recorder.get_frames_dropped()
                  << " healthy=" << recorder.is_healthy() << "\n";
        return false;
    }

    std::cout << "PASS recorder rotates on duration at a keyframe with monotonic timestamps\n";
    return true;
}

bool test_size_rotation_waits_for_keyframe(const std::filesystem::path& output_root) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / "size-rotation").string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 1;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 8;
    recording.queue_max_bytes = 2u * 1024u * 1024u;

    auto state = std::make_shared<FakeMuxerState>();
    VideoRecorder recorder(recording, video, std::make_unique<FakeRecordingMuxer>(state));

    auto threshold_packet = make_packet_at(0, 0, true);
    threshold_packet.data.resize(1024u * 1024u, 0x5a);
    if (!recorder.initialize() ||
        !recorder.enqueue(std::move(threshold_packet)) ||
        !recorder.enqueue(make_packet_at(1, 3000, false)) ||
        !recorder.enqueue(make_packet_at(2, 6000, true))) {
        recorder.stop();
        std::cerr << "Could not enqueue size-rotation fixtures\n";
        return false;
    }
    recorder.stop();

    bool segments_finalized = false;
    bool rotation_at_keyframe = false;
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        segments_finalized = state->open_calls == 2 && state->close_calls == 2 &&
                             state->final_paths.size() == 2 &&
                             std::filesystem::exists(state->final_paths[0]) &&
                             std::filesystem::exists(state->final_paths[1]) &&
                             !std::filesystem::exists(state->partial_paths[0]) &&
                             !std::filesystem::exists(state->partial_paths[1]);
        rotation_at_keyframe = state->segment_first_pts.size() == 2 &&
                               state->segment_first_pts[0] == 0 &&
                               state->segment_first_pts[1] == 6000;
    }
    if (!recorder.is_healthy() || recorder.get_frames_written() != 3 ||
        recorder.get_frames_dropped() != 0 || !segments_finalized || !rotation_at_keyframe) {
        std::cerr << "Size rotation mismatch: written=" << recorder.get_frames_written()
                  << " dropped=" << recorder.get_frames_dropped()
                  << " healthy=" << recorder.is_healthy() << "\n";
        return false;
    }

    std::cout << "PASS recorder waits for a keyframe after reaching the size threshold\n";
    return true;
}

bool test_non_monotonic_packet_aborts_active_segment(const std::filesystem::path& output_root) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / "non-monotonic").string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 4;
    recording.queue_max_bytes = 16;

    auto state = std::make_shared<FakeMuxerState>();
    VideoRecorder recorder(recording, video, std::make_unique<FakeRecordingMuxer>(state));
    if (!recorder.initialize() ||
        !recorder.enqueue(make_packet_at(0, 0, true)) ||
        !recorder.enqueue(make_packet_at(1, 3000, false)) ||
        !recorder.enqueue(make_packet_at(2, 3000, false))) {
        recorder.stop();
        std::cerr << "Could not enqueue non-monotonic timestamp fixtures\n";
        return false;
    }
    recorder.stop();

    bool partial_preserved = false;
    bool finalized_file_exists = false;
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        partial_preserved = !state->partial_paths.empty() &&
                            std::filesystem::exists(state->partial_paths.back());
        finalized_file_exists = !state->final_paths.empty() &&
                                std::filesystem::exists(state->final_paths.back());
    }
    if (recorder.is_healthy() || recorder.get_frames_written() != 2 ||
        !partial_preserved || finalized_file_exists ||
        recorder.get_last_error().find("timestamps") == std::string::npos) {
        std::cerr << "Non-monotonic timestamps were not rejected safely: written="
                  << recorder.get_frames_written() << " healthy=" << recorder.is_healthy()
                  << " error=" << recorder.get_last_error() << "\n";
        return false;
    }

    std::cout << "PASS recorder aborts segment on non-monotonic packet timestamps\n";
    return true;
}

bool test_startup_preserves_stale_partial_files(const std::filesystem::path& output_root) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / "stale-partial-preservation").string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 4;
    recording.queue_max_bytes = 16;

    std::filesystem::create_directories(recording.output_directory);
    const auto stale_partial =
        std::filesystem::path(recording.output_directory) / "interrupted_capture.ts.partial";
    const auto would_be_final =
        std::filesystem::path(recording.output_directory) / "interrupted_capture.ts";
    {
        std::ofstream output(stale_partial, std::ios::binary);
        output << "incomplete recording fixture";
        if (!output) {
            std::cerr << "Could not create stale partial fixture\n";
            return false;
        }
    }

    auto state = std::make_shared<FakeMuxerState>();
    VideoRecorder recorder(recording, video, std::make_unique<FakeRecordingMuxer>(state));
    if (!recorder.initialize()) {
        recorder.stop();
        std::cerr << "Recorder could not initialize with an existing partial file\n";
        return false;
    }
    recorder.stop();

    std::string contents;
    {
        std::ifstream input(stale_partial, std::ios::binary);
        contents.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    }
    if (!std::filesystem::exists(stale_partial) || std::filesystem::exists(would_be_final) ||
        contents != "incomplete recording fixture" || recorder.get_frames_written() != 0) {
        std::cerr << "Startup changed or promoted an existing partial recording\n";
        return false;
    }

    std::cout << "PASS recorder preserves stale partial files without auto-promotion\n";
    return true;
}

bool test_muxer_failure_aborts_partial_segment(const std::filesystem::path& output_root) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / "failed-muxer").string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 2;
    recording.queue_max_bytes = 4;

    auto state = std::make_shared<FakeMuxerState>();
    state->block_first_write = true;
    state->fail_first_write = true;
    VideoRecorder recorder(recording, video, std::make_unique<FakeRecordingMuxer>(state));
    if (!recorder.initialize() || !recorder.enqueue(make_test_packet(0)) ||
        !wait_for_first_write(state)) {
        release_first_write(state);
        recorder.stop();
        std::cerr << "Failure-injection worker did not enter its write gate\n";
        return false;
    }

    const bool queued_one = recorder.enqueue(make_test_packet(1));
    const bool queued_two = recorder.enqueue(make_test_packet(2));
    release_first_write(state);
    recorder.stop();

    bool aborted_without_finalize = false;
    size_t write_attempts = 0;
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        aborted_without_finalize = state->close_calls > 0 && !state->last_close_finalize;
        write_attempts = state->write_attempts;
    }
    bool partial_preserved = false;
    bool finalized_file_exists = false;
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        partial_preserved = std::filesystem::exists(state->partial_path);
        finalized_file_exists = std::filesystem::exists(state->final_path);
    }
    if (!queued_one || !queued_two || recorder.is_healthy() ||
        recorder.get_frames_written() != 0 || recorder.get_frames_dropped() != 2 ||
        write_attempts != 1 || !aborted_without_finalize || !partial_preserved ||
        finalized_file_exists ||
        recorder.get_last_error().find("injected storage write failure") == std::string::npos) {
        std::cerr << "Muxer failure was not isolated: written=" << recorder.get_frames_written()
                  << " dropped=" << recorder.get_frames_dropped()
                  << " healthy=" << recorder.is_healthy()
                  << " error=" << recorder.get_last_error() << "\n";
        return false;
    }

    std::cout << "PASS recorder aborts failed muxer segment and drops queued packets\n";
    return true;
}

bool test_muxer_open_failure_is_reported(const std::filesystem::path& output_root) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / "failed-open").string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 2;
    recording.queue_max_bytes = 4;

    auto state = std::make_shared<FakeMuxerState>();
    state->fail_open_segment = true;
    VideoRecorder recorder(recording, video, std::make_unique<FakeRecordingMuxer>(state));
    if (!recorder.initialize() || !recorder.enqueue(make_test_packet(0))) {
        recorder.stop();
        std::cerr << "Could not start segment-open failure fixture\n";
        return false;
    }
    recorder.stop();

    size_t open_calls = 0;
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        open_calls = state->open_calls;
    }
    bool output_created = false;
    for (const auto& entry : std::filesystem::directory_iterator(recording.output_directory)) {
        if (entry.is_regular_file()) output_created = true;
    }
    if (recorder.is_healthy() || open_calls != 1 || output_created ||
        recorder.get_frames_written() != 0 ||
        recorder.get_last_error().find("injected segment-open failure") == std::string::npos) {
        std::cerr << "Segment-open failure was not reported safely: healthy="
                  << recorder.is_healthy() << " open_calls=" << open_calls
                  << " error=" << recorder.get_last_error() << "\n";
        return false;
    }

    std::cout << "PASS recorder reports segment-open failure without creating output\n";
    return true;
}

bool test_muxer_finalize_failure_preserves_partial(const std::filesystem::path& output_root) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / "failed-finalize").string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 2;
    recording.queue_max_bytes = 4;

    auto state = std::make_shared<FakeMuxerState>();
    state->fail_finalize_segment = true;
    VideoRecorder recorder(recording, video, std::make_unique<FakeRecordingMuxer>(state));
    if (!recorder.initialize() || !recorder.enqueue(make_test_packet(0))) {
        recorder.stop();
        std::cerr << "Could not start segment-finalize failure fixture\n";
        return false;
    }
    recorder.stop();

    bool partial_preserved = false;
    bool final_absent = false;
    size_t close_calls = 0;
    {
        std::lock_guard<std::mutex> lock(state->mutex);
        partial_preserved = !state->partial_paths.empty() &&
                            std::filesystem::exists(state->partial_paths.front());
        final_absent = !state->final_paths.empty() &&
                       !std::filesystem::exists(state->final_paths.front());
        close_calls = state->close_calls;
    }
    if (recorder.is_healthy() || recorder.get_frames_written() != 1 ||
        !partial_preserved || !final_absent || close_calls != 1 ||
        recorder.get_last_error().find("injected segment-finalize failure") == std::string::npos) {
        std::cerr << "Segment-finalize failure was not reported safely: healthy="
                  << recorder.is_healthy() << " written=" << recorder.get_frames_written()
                  << " close_calls=" << close_calls << " error=" << recorder.get_last_error()
                  << "\n";
        return false;
    }

    std::cout << "PASS recorder preserves partial file when segment finalization fails\n";
    return true;
}

bool decode_recording(const std::filesystem::path& path, AVCodecID expected_codec) {
    AVFormatContext* input = nullptr;
    if (avformat_open_input(&input, path.c_str(), nullptr, nullptr) < 0) {
        std::cerr << "Cannot open recording: " << path << "\n";
        return false;
    }
    bool success = false;
    AVCodecContext* decoder_context = nullptr;
    AVPacket* packet = nullptr;
    AVFrame* decoded = nullptr;

    if (avformat_find_stream_info(input, nullptr) < 0) {
        std::cerr << "Cannot read recording stream information\n";
        goto cleanup;
    }

    {
        const int stream_index = av_find_best_stream(input, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
        if (stream_index < 0) {
            std::cerr << "No video stream found in recording\n";
            goto cleanup;
        }
        AVStream* stream = input->streams[stream_index];
        if (stream->codecpar->codec_id != expected_codec) {
            std::cerr << "Unexpected codec in recording\n";
            goto cleanup;
        }
        const AVCodec* decoder = avcodec_find_decoder(expected_codec);
        if (!decoder) {
            std::cerr << "Decoder unavailable for recorded codec\n";
            goto cleanup;
        }
        decoder_context = avcodec_alloc_context3(decoder);
        if (!decoder_context ||
            avcodec_parameters_to_context(decoder_context, stream->codecpar) < 0 ||
            avcodec_open2(decoder_context, decoder, nullptr) < 0) {
            std::cerr << "Cannot initialize recording decoder\n";
            goto cleanup;
        }

        packet = av_packet_alloc();
        decoded = av_frame_alloc();
        if (!packet || !decoded) {
            std::cerr << "Cannot allocate decode buffers\n";
            goto cleanup;
        }

        int decoded_frames = 0;
        auto drain_decoder = [&]() {
            while (true) {
                const int result = avcodec_receive_frame(decoder_context, decoded);
                if (result == AVERROR(EAGAIN) || result == AVERROR_EOF) {
                    break;
                }
                if (result < 0) {
                    return false;
                }
                ++decoded_frames;
                av_frame_unref(decoded);
            }
            return true;
        };

        while (av_read_frame(input, packet) >= 0) {
            if (packet->stream_index == stream_index) {
                int send_result = avcodec_send_packet(decoder_context, packet);
                if (send_result == AVERROR(EAGAIN)) {
                    if (!drain_decoder()) {
                        av_packet_unref(packet);
                        goto cleanup;
                    }
                    send_result = avcodec_send_packet(decoder_context, packet);
                }
                if (send_result < 0) {
                    av_packet_unref(packet);
                    goto cleanup;
                }
                if (!drain_decoder()) {
                    av_packet_unref(packet);
                    goto cleanup;
                }
            }
            av_packet_unref(packet);
        }
        if (avcodec_send_packet(decoder_context, nullptr) >= 0 && !drain_decoder()) {
            goto cleanup;
        }
        success = decoded_frames >= 20;
        if (!success) {
            std::cerr << "Too few decoded frames in recording: " << decoded_frames << "\n";
        }
    }

cleanup:
    av_packet_free(&packet);
    av_frame_free(&decoded);
    avcodec_free_context(&decoder_context);
    avformat_close_input(&input);
    return success;
}

bool test_reject_invalid_first_packet_timestamps(const std::filesystem::path& output_root) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.use_hardware_encoder = false;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / "invalid-timestamps").string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;

    VideoRecorder recorder(recording, video);
    if (!recorder.initialize()) {
        std::cerr << "Cannot initialize invalid-timestamp recorder: "
                  << recorder.get_last_error() << "\n";
        return false;
    }

    EncodedFrame packet;
    packet.data = {0, 0, 0, 1, 0x65};
    packet.codec_id = AV_CODEC_ID_H264;
    packet.timestamp = 9000;
    packet.pts_90k = 9000;
    packet.dts_90k = 6000;
    packet.duration_90k = 3000;
    packet.is_keyframe = true;
    if (!recorder.enqueue(std::move(packet))) {
        std::cerr << "Recorder rejected invalid timestamp fixture before worker validation\n";
        recorder.stop();
        return false;
    }

    recorder.stop();
    if (recorder.is_healthy() ||
        recorder.get_last_error().find("timestamps") == std::string::npos) {
        std::cerr << "Recorder did not reject invalid first-packet DTS/PTS\n";
        return false;
    }
    for (const auto& entry : std::filesystem::directory_iterator(recording.output_directory)) {
        if (entry.path().extension() == ".ts" || entry.path().extension() == ".partial") {
            std::cerr << "Invalid timestamp packet created an output segment: "
                      << entry.path() << "\n";
            return false;
        }
    }
    std::cout << "PASS recorder rejects invalid first-packet timestamps\n";
    return true;
}

bool test_reject_invalid_packets_and_oversize(const std::filesystem::path& output_root) {
    VideoConfig video;
    video.width = 320;
    video.height = 240;
    video.fps = 30;
    video.use_hardware_encoder = false;
    video.output_encoder = "h264";

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / "invalid-inputs").string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 2;
    recording.queue_max_bytes = 4;

    VideoRecorder recorder(recording, video);
    if (!recorder.initialize()) {
        std::cerr << "Cannot initialize invalid-input recorder: "
                  << recorder.get_last_error() << "\n";
        return false;
    }

    EncodedFrame wrong_codec;
    wrong_codec.data = {0x01};
    wrong_codec.codec_id = AV_CODEC_ID_HEVC;
    if (recorder.enqueue(std::move(wrong_codec))) {
        std::cerr << "Recorder accepted a packet with the wrong codec\n";
        recorder.stop();
        return false;
    }

    EncodedFrame oversized;
    oversized.data = {0x01, 0x02, 0x03, 0x04, 0x05};
    oversized.codec_id = AV_CODEC_ID_H264;
    if (recorder.enqueue(std::move(oversized))) {
        std::cerr << "Recorder accepted a packet larger than its byte queue limit\n";
        recorder.stop();
        return false;
    }

    EncodedFrame empty;
    empty.codec_id = AV_CODEC_ID_H264;
    if (recorder.enqueue(std::move(empty))) {
        std::cerr << "Recorder accepted an empty packet\n";
        recorder.stop();
        return false;
    }

    recorder.stop();
    if (recorder.get_frames_dropped() != 3 || !recorder.is_healthy()) {
        std::cerr << "Invalid packet accounting/health mismatch: dropped="
                  << recorder.get_frames_dropped() << " healthy=" << recorder.is_healthy()
                  << " error=" << recorder.get_last_error() << "\n";
        return false;
    }
    for (const auto& entry : std::filesystem::directory_iterator(recording.output_directory)) {
        if (entry.path().extension() == ".ts" || entry.path().extension() == ".partial") {
            std::cerr << "Rejected input unexpectedly created a recording segment: "
                      << entry.path() << "\n";
            return false;
        }
    }

    std::cout << "PASS recorder rejects wrong-codec, oversized and empty packets\n";
    return true;
}

bool run_codec(const std::string& name, AVCodecID codec_id,
               const std::filesystem::path& output_root) {
    constexpr int width = 320;
    constexpr int height = 240;
    constexpr int fps = 30;

    VideoConfig video;
    video.width = width;
    video.height = height;
    video.fps = fps;
    video.bitrate = 500000;
    video.use_hardware_encoder = false;
    video.output_encoder = name;
    video.encoder_type = name;
    video.h265_profile = 0;

    RecordingConfig recording;
    recording.enable_recording = true;
    recording.output_directory = (output_root / name).string();
    recording.format = "mpegts";
    recording.max_file_size_mb = 0;
    recording.max_file_duration_sec = 0;
    recording.queue_max_frames = 256;
    recording.queue_max_bytes = 32u * 1024u * 1024u;
    recording.auto_delete_old = false;

    VideoEncoder encoder(video);
    if (!encoder.initialize()) {
        std::cerr << "Cannot initialize " << name << " software encoder\n";
        return false;
    }

    VideoRecorder recorder(recording, video);
    if (!recorder.initialize()) {
        std::cerr << "Cannot initialize recorder: " << recorder.get_last_error() << "\n";
        encoder.stop();
        return false;
    }

    int encoded_packets = 0;
    size_t enqueue_rejections = 0;
    for (uint32_t sequence = 0; sequence < 90; ++sequence) {
        VideoFrame frame(width, height, 0,
                         static_cast<uint64_t>(sequence) * 1000000u / fps,
                         sequence);
        const size_t y_size = static_cast<size_t>(width) * height;
        const size_t uv_size = y_size / 4;
        frame.data.resize(y_size + uv_size * 2);

        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                frame.data[static_cast<size_t>(y) * width + x] =
                    static_cast<uint8_t>(32 + ((x + y + sequence * 3) % 192));
            }
        }
        std::fill(frame.data.begin() + y_size, frame.data.end(), 128);

        auto encoded = encoder.encode_frame(frame);
        if (!encoded || encoded->data.empty()) {
            continue;
        }
        ++encoded_packets;
        if (!recorder.enqueue(std::move(*encoded))) {
            ++enqueue_rejections;
            // enqueue() is intentionally non-blocking: a brief queue-mutex
            // collision is a valid drop on the live path, not an encoder or
            // muxer failure. Keep producing frames and verify recorder health
            // and the minimum decoded output after the worker has drained.
            if (!recorder.is_healthy()) {
                std::cerr << name << " recorder failed while enqueueing: "
                          << recorder.get_last_error() << "\n";
                recorder.stop();
                encoder.stop();
                return false;
            }
        }
    }

    recorder.stop();
    encoder.stop();

    if (!recorder.is_healthy()) {
        std::cerr << name << " recorder became unhealthy: "
                  << recorder.get_last_error() << "\n";
        return false;
    }
    if (enqueue_rejections > 0) {
        std::cout << name << " non-blocking enqueue rejections: "
                  << enqueue_rejections << "\n";
    }
    if (encoded_packets < 20 || recorder.get_frames_written() < 20) {
        std::cerr << name << " recording produced too few packets. Encoded="
                  << encoded_packets << " written=" << recorder.get_frames_written()
                  << " dropped=" << recorder.get_frames_dropped()
                  << " error=" << recorder.get_last_error() << "\n";
        return false;
    }

    std::filesystem::path recording_path;
    for (const auto& entry : std::filesystem::directory_iterator(recording.output_directory)) {
        if (entry.path().extension() == ".ts") {
            recording_path = entry.path();
            break;
        }
    }
    if (recording_path.empty()) {
        std::cerr << "No finalized .ts file was produced for " << name << "\n";
        return false;
    }
    for (const auto& entry : std::filesystem::directory_iterator(recording.output_directory)) {
        if (entry.path().extension() == ".partial") {
            std::cerr << "Unexpected partial recording remains: " << entry.path() << "\n";
            return false;
        }
    }

    if (!decode_recording(recording_path, codec_id)) {
        std::cerr << "FFmpeg could not decode recorded " << name << " stream\n";
        return false;
    }

    std::cout << "PASS " << name << ": " << recorder.get_frames_written()
              << " packets, " << recorder.get_bytes_written() << " bytes, decoded output "
              << recording_path << "\n";
    return true;
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 4 && std::string(argv[1]) == "--crash-child") {
        return run_crash_child(argv[2], argv[3]);
    }
    Logger::set_verbose(false);
    const auto root = std::filesystem::temp_directory_path() /
                      ("wb-video-recorder-test-" + std::to_string(::getpid()));
    std::error_code error;
    std::filesystem::remove_all(root, error);
    std::filesystem::create_directories(root, error);
    if (error) {
        std::cerr << "Cannot create test directory: " << error.message() << "\n";
        return 1;
    }

    const bool timestamps_ok = test_reject_invalid_first_packet_timestamps(root);
    const bool backpressure_ok = test_slow_muxer_queue_backpressure(root);
    const bool byte_budget_ok = test_slow_muxer_byte_budget(root);
    const bool rotation_ok = test_duration_rotation_preserves_timestamp_progression(root);
    const bool size_rotation_ok = test_size_rotation_waits_for_keyframe(root);
    const bool monotonic_ok = test_non_monotonic_packet_aborts_active_segment(root);
    const bool stale_partial_ok = test_startup_preserves_stale_partial_files(root);
    const bool process_crash_ok = test_process_crash_preserves_partial(root, argv[0]);
    const bool muxer_failure_ok = test_muxer_failure_aborts_partial_segment(root);
    const bool muxer_open_failure_ok = test_muxer_open_failure_is_reported(root);
    const bool muxer_finalize_failure_ok = test_muxer_finalize_failure_preserves_partial(root);
    const bool input_boundaries_ok = test_reject_invalid_packets_and_oversize(root);
    const bool h264_ok = run_codec("h264", AV_CODEC_ID_H264, root);
    const bool h265_ok = run_codec("h265", AV_CODEC_ID_HEVC, root);
    std::filesystem::remove_all(root, error);
    return timestamps_ok && input_boundaries_ok && backpressure_ok && byte_budget_ok && rotation_ok && size_rotation_ok && monotonic_ok && stale_partial_ok && process_crash_ok && muxer_failure_ok && muxer_open_failure_ok && muxer_finalize_failure_ok &&
                   h264_ok && h265_ok
               ? 0
               : 1;
}
