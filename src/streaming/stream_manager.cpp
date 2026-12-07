#include "streaming/stream_manager.h"
#include "utils/utils.h"
#include <algorithm>
#include <cstring>
#include <fcntl.h>
#include <sys/time.h>
#include <errno.h>

namespace fpv_streamer {

// WFBStream implementation
WFBStream::WFBStream(const StreamConfig& config) 
    : config_(config)
    , socket_fd_(-1)
    , target_port_(config.port)
    , rtp_ssrc_(static_cast<uint32_t>(::getpid()) ^ 0x57424650u)
    , running_(false)
    , connected_(false) {
    
    target_address_ = config.target_address;
}

WFBStream::~WFBStream() {
    stop();
}

bool WFBStream::initialize() {
    Logger::info("Initializing UDP video stream");
    
    if (!setup_wfb_socket()) {
        Logger::error("Failed to setup WFB socket");
        return false;
    }
    
    set_socket_options();
    optimize_for_latency();
    
    // Mark the socket active before starting the monitor thread. Starting
    // the thread first creates a race where it can observe running_ == false
    // and exit permanently.
    running_.store(true);
    connected_.store(true);
    monitor_thread_ = std::thread(&WFBStream::monitor_connection, this);
    
    Logger::info("UDP video stream initialized: " + target_address_ + ":" + std::to_string(target_port_));
    return true;
}

void WFBStream::stop() {
    if (!running_.load()) {
        return;
    }
    
    Logger::info("Stopping UDP video stream");
    running_.store(false);
    connected_.store(false);
    
    if (monitor_thread_.joinable()) {
        monitor_thread_.join();
    }
    
    if (socket_fd_ >= 0) {
        close(socket_fd_);
        socket_fd_ = -1;
    }
    
    Logger::info("UDP video stream stopped");
}

bool WFBStream::is_healthy() const {
    return running_.load() && socket_fd_ >= 0;
}

bool WFBStream::send_frame(const EncodedFrame& frame) {
    if (!is_healthy() || frame.data.empty()) {
        return false;
    }

    if (config_.protocol == "rtp") {
        return send_rtp_h264_frame(frame);
    }
    if (config_.protocol != "udp") {
        Logger::error("Unsupported stream protocol '" + config_.protocol +
                      "'. Supported modes are udp and rtp; WFB-ng is not implemented.");
        return false;
    }

    // Legacy raw elementary-stream UDP mode. This is not RTP and is not
    // suitable as the input to wfb_tx; use protocol=rtp for that path.
    constexpr size_t max_datagram = 1200;
    size_t offset = 0;
    while (offset < frame.data.size()) {
        const size_t chunk_size = std::min(max_datagram, frame.data.size() - offset);
        const ssize_t sent = sendto(socket_fd_, frame.data.data() + offset, chunk_size, 0,
                                    reinterpret_cast<const sockaddr*>(&target_addr_),
                                    sizeof(target_addr_));
        if (sent != static_cast<ssize_t>(chunk_size)) {
            Logger::warn("UDP video send failed: " + std::string(strerror(errno)));
            return false;
        }

        {
            std::lock_guard<std::mutex> lock(stats_mutex_);
            stats_.packets_sent++;
            stats_.fragments_sent++;
            stats_.bytes_sent += static_cast<uint64_t>(sent);
        }
        packets_sent_.fetch_add(1);
        total_bytes_sent_.fetch_add(static_cast<uint64_t>(sent));
        offset += chunk_size;
    }

    current_sequence_.fetch_add(1);
    last_packet_time_ = std::chrono::high_resolution_clock::now();
    return true;
}

bool WFBStream::send_rtp_h264_frame(const EncodedFrame& frame) {
    constexpr size_t kRtpHeaderSize = 12;
    constexpr size_t kMaxRtpPacketSize = 1200;
    constexpr size_t kMaxPayloadSize = kMaxRtpPacketSize - kRtpHeaderSize;
    constexpr uint8_t kPayloadType = 96;
    constexpr uint8_t kFuAType = 28;

    struct NalUnit { size_t offset; size_t size; };

    auto find_start_code = [&](size_t from, size_t& code_size) -> size_t {
        for (size_t i = from; i + 2 < frame.data.size(); ++i) {
            if (i + 3 < frame.data.size() &&
                frame.data[i] == 0 && frame.data[i + 1] == 0 &&
                frame.data[i + 2] == 0 && frame.data[i + 3] == 1) {
                code_size = 4;
                return i;
            }
            if (frame.data[i] == 0 && frame.data[i + 1] == 0 && frame.data[i + 2] == 1) {
                code_size = 3;
                return i;
            }
        }
        code_size = 0;
        return std::string::npos;
    };

    std::vector<NalUnit> nals;
    size_t code_size = 0;
    size_t start = find_start_code(0, code_size);
    if (start == std::string::npos) {
        Logger::warn("RTP/H.264 mode requires Annex-B start codes");
        return false;
    }
    for (size_t i = 0; i < start; ++i) {
        if (frame.data[i] != 0) {
            Logger::warn("Unexpected data before first H.264 start code");
            return false;
        }
    }

    while (start != std::string::npos) {
        const size_t nal_start = start + code_size;
        size_t next_code_size = 0;
        const size_t next_start = find_start_code(nal_start, next_code_size);
        size_t nal_end = next_start == std::string::npos ? frame.data.size() : next_start;
        while (nal_end > nal_start && frame.data[nal_end - 1] == 0) {
            --nal_end;
        }
        if (nal_end > nal_start) {
            const uint8_t nal_header = frame.data[nal_start];
            const uint8_t nal_type = nal_header & 0x1f;
            if ((nal_header & 0x80) != 0 || nal_type == 0 || nal_type > 23) {
                Logger::warn("Invalid or unsupported H.264 NAL unit in RTP packetizer");
                return false;
            }
            nals.push_back({nal_start, nal_end - nal_start});
        }
        start = next_start;
        code_size = next_code_size;
    }

    if (nals.empty()) {
        Logger::warn("No H.264 NAL units found for RTP packetization");
        return false;
    }

    const uint32_t rtp_timestamp = static_cast<uint32_t>(frame.timestamp);
    auto send_payload = [&](const uint8_t* payload, size_t payload_size, bool marker) -> bool {
        std::vector<uint8_t> packet(kRtpHeaderSize + payload_size);
        packet[0] = 0x80;
        packet[1] = static_cast<uint8_t>((marker ? 0x80 : 0x00) | kPayloadType);
        const uint16_t sequence = current_sequence_.fetch_add(1);
        packet[2] = static_cast<uint8_t>(sequence >> 8);
        packet[3] = static_cast<uint8_t>(sequence);
        packet[4] = static_cast<uint8_t>(rtp_timestamp >> 24);
        packet[5] = static_cast<uint8_t>(rtp_timestamp >> 16);
        packet[6] = static_cast<uint8_t>(rtp_timestamp >> 8);
        packet[7] = static_cast<uint8_t>(rtp_timestamp);
        packet[8] = static_cast<uint8_t>(rtp_ssrc_ >> 24);
        packet[9] = static_cast<uint8_t>(rtp_ssrc_ >> 16);
        packet[10] = static_cast<uint8_t>(rtp_ssrc_ >> 8);
        packet[11] = static_cast<uint8_t>(rtp_ssrc_);
        std::memcpy(packet.data() + kRtpHeaderSize, payload, payload_size);

        const ssize_t sent = sendto(socket_fd_, packet.data(), packet.size(), 0,
                                    reinterpret_cast<const sockaddr*>(&target_addr_),
                                    sizeof(target_addr_));
        if (sent != static_cast<ssize_t>(packet.size())) {
            Logger::warn("RTP/UDP send failed: " + std::string(strerror(errno)));
            return false;
        }
        {
            std::lock_guard<std::mutex> lock(stats_mutex_);
            stats_.packets_sent++;
            stats_.fragments_sent++;
            stats_.bytes_sent += static_cast<uint64_t>(sent);
            stats_.current_sequence = static_cast<uint32_t>(sequence) + 1;
        }
        packets_sent_.fetch_add(1);
        total_bytes_sent_.fetch_add(static_cast<uint64_t>(sent));
        last_packet_time_ = std::chrono::high_resolution_clock::now();
        return true;
    };

    for (size_t nal_index = 0; nal_index < nals.size(); ++nal_index) {
        const NalUnit& nal = nals[nal_index];
        const uint8_t* data = frame.data.data() + nal.offset;
        const bool last_nal = nal_index + 1 == nals.size();
        if (nal.size <= kMaxPayloadSize) {
            if (!send_payload(data, nal.size, last_nal)) return false;
            continue;
        }

        const uint8_t fu_indicator = static_cast<uint8_t>((data[0] & 0xe0) | kFuAType);
        const uint8_t nal_type = data[0] & 0x1f;
        size_t offset = 1;
        bool first_fragment = true;
        while (offset < nal.size) {
            const size_t chunk_size = std::min(kMaxPayloadSize - 2, nal.size - offset);
            const bool final_fragment = offset + chunk_size == nal.size;
            std::vector<uint8_t> fu_payload(2 + chunk_size);
            fu_payload[0] = fu_indicator;
            fu_payload[1] = static_cast<uint8_t>(nal_type |
                (first_fragment ? 0x80 : 0x00) |
                (final_fragment ? 0x40 : 0x00));
            std::memcpy(fu_payload.data() + 2, data + offset, chunk_size);
            if (!send_payload(fu_payload.data(), fu_payload.size(), last_nal && final_fragment)) {
                return false;
            }
            first_fragment = false;
            offset += chunk_size;
        }
    }

    return true;
}

bool WFBStream::send_data(const void* data, size_t size, uint8_t packet_type) {
    if (!is_healthy()) {
        return false;
    }
    
    auto packets = fragment_data(data, size, packet_type);
    
    // Apply FEC for important data
    if (packet_type == 2 && config_.enable_fec) { // Config data
        apply_fec(packets);
    }
    
    for (const auto& packet : packets) {
        send_packet_fragment(packet);
    }
    
    return true;
}

void WFBStream::update_config(const StreamConfig& config) {
    config_ = config;
    
    // Update socket options if needed
    set_socket_options();
    
    Logger::info("WFB config updated");
}

void WFBStream::set_target_address(const std::string& address, int port) {
    target_address_ = address;
    target_port_ = port;
    
    // Update target address structure
    memset(&target_addr_, 0, sizeof(target_addr_));
    target_addr_.sin_family = AF_INET;
    target_addr_.sin_port = htons(target_port_);
    
    if (address == "255.255.255.255") {
        // Broadcast address
        target_addr_.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    } else {
        // Unicast address
        if (inet_pton(AF_INET, address.c_str(), &target_addr_.sin_addr) <= 0) {
            Logger::warn("Invalid target address: " + address);
        }
    }
}

bool WFBStream::setup_wfb_socket() {
    // Send-only socket: do not bind the destination port, so a local viewer
    // such as ffplay can bind and receive on that port.
    socket_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_fd_ < 0) {
        Logger::error("Failed to create UDP socket: " + std::string(strerror(errno)));
        return false;
    }

    set_target_address(config_.target_address, config_.port);
    Logger::info("UDP video sender ready for " + target_address_ + ":" +
                 std::to_string(target_port_));
    return true;
}

void WFBStream::set_socket_options() {
    // Set socket to non-blocking
    int flags = fcntl(socket_fd_, F_GETFL, 0);
    fcntl(socket_fd_, F_SETFL, flags | O_NONBLOCK);
    
    // Enable broadcast
    int broadcast = 1;
    setsockopt(socket_fd_, SOL_SOCKET, SO_BROADCAST, &broadcast, sizeof(broadcast));
    
    // Set send buffer size
    setsockopt(socket_fd_, SOL_SOCKET, SO_SNDBUF, &config_.buffer_size, sizeof(config_.buffer_size));
    
    // Disable TCP_NODELAY for better performance
    int no_delay = 1;
    setsockopt(socket_fd_, IPPROTO_TCP, TCP_NODELAY, &no_delay, sizeof(no_delay));
    
    Logger::info("Socket options configured");
}

void WFBStream::optimize_for_latency() {
    Logger::info("Optimizing WFB for ultra-low latency");
    
    // Reduce buffer sizes for low latency
    int sndbuf = 8192;
    setsockopt(socket_fd_, SOL_SOCKET, SO_SNDBUF, &sndbuf, sizeof(sndbuf));
    
    // Set socket priority for real-time traffic
    int priority = 6; // High priority
    setsockopt(socket_fd_, SOL_SOCKET, SO_PRIORITY, &priority, sizeof(priority));
    
    // Disable Nagle's algorithm (already done with TCP_NODELAY)
    // Set specific QoS if available
    Logger::info("WFB latency optimization complete");
}

void WFBStream::send_packet_fragment(const WFBPacket& packet) {
    if (!is_healthy()) {
        return;
    }
    
    // Set timestamp
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    const_cast<WFBPacket&>(packet).timestamp = tv.tv_sec * 1000000LL + tv.tv_usec;
    
    // Send packet
    ssize_t sent = sendto(socket_fd_, &packet, sizeof(WFBPacket), 0,
                         (sockaddr*)&target_addr_, sizeof(target_addr_));
    
    if (sent > 0) {
        {
            std::lock_guard<std::mutex> lock(stats_mutex_);
            stats_.packets_sent++;
            stats_.fragments_sent++;
            stats_.bytes_sent += sent;
        }
        
        packets_sent_.fetch_add(1);
        total_bytes_sent_.fetch_add(sent);
        last_packet_time_ = std::chrono::high_resolution_clock::now();
    } else if (errno != EAGAIN && errno != EWOULDBLOCK) {
        Logger::warn("Send failed: " + std::string(strerror(errno)));
    }
}

bool WFBStream::send_packet(const WFBPacket& packet) {
    if (!is_healthy()) {
        return false;
    }
    
    // Set timestamp
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    const_cast<WFBPacket&>(packet).timestamp = tv.tv_sec * 1000000LL + tv.tv_usec;
    
    // Send packet
    ssize_t sent = sendto(socket_fd_, &packet, sizeof(WFBPacket), 0,
                         (sockaddr*)&target_addr_, sizeof(target_addr_));
    
    if (sent > 0) {
        Logger::debug("Sent packet: " + std::to_string(sent) + " bytes");
        stats_.packets_sent++;
        stats_.bytes_sent += sent;
        
        packets_sent_.fetch_add(1);
        total_bytes_sent_.fetch_add(sent);
        last_packet_time_ = std::chrono::high_resolution_clock::now();
        return true;
    } else if (errno != EAGAIN && errno != EWOULDBLOCK) {
        Logger::warn("Send failed: " + std::string(strerror(errno)));
        return false;
    }
    return false;
}

std::vector<WFBPacket> WFBStream::fragment_data(const void* data, size_t size, uint8_t packet_type) {
    std::vector<WFBPacket> packets;
    
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    size_t remaining = size;
    size_t offset = 0;
    
    uint16_t total_fragments = (remaining + sizeof(WFBPacket::data) - 1) / sizeof(WFBPacket::data);
    
    while (remaining > 0) {
        WFBPacket packet;
        packet.sequence_number = current_sequence_.load();
        packet.total_fragments = total_fragments;
        packet.fragment_number = packets.size();
        packet.packet_type = packet_type;
        
        size_t fragment_size = std::min(remaining, sizeof(packet.data));
        packet.data_length = fragment_size;
        memcpy(packet.data, bytes + offset, fragment_size);
        
        packets.push_back(packet);
        
        offset += fragment_size;
        remaining -= fragment_size;
    }
    
    return packets;
}

bool WFBStream::apply_fec(std::vector<WFBPacket>& packets) {
    if (packets.size() <= 1) {
        return false;
    }
    
    // Simple FEC implementation - in practice, this would use Reed-Solomon
    int redundancy = std::min(config_.fec_redundancy, (int)packets.size() / 2);
    
    // Create redundant packets
    for (int i = 0; i < redundancy; i++) {
        WFBPacket fec_packet;
        fec_packet.sequence_number = current_sequence_.load();
        fec_packet.total_fragments = packets.size() + redundancy;
        fec_packet.fragment_number = packets.size() + i;
        fec_packet.packet_type = 255; // FEC packet type
        
        // Simple XOR-based FEC
        memset(fec_packet.data, 0, sizeof(fec_packet.data));
        for (const auto& packet : packets) {
            for (size_t j = 0; j < packet.data_length && j < sizeof(fec_packet.data); j++) {
                fec_packet.data[j] ^= packet.data[j];
            }
        }
        fec_packet.data_length = sizeof(fec_packet.data);
        
        packets.push_back(fec_packet);
    }
    
    Logger::debug("Applied FEC with " + std::to_string(redundancy) + " redundant packets");
    return true;
}

void WFBStream::monitor_connection() {
    Logger::info("UDP transport monitor started");

    while (running_.load()) {
        update_statistics();
        // UDP has no receiver handshake. "Connected" only means the local
        // sending socket is available, not that a remote viewer is present.
        connected_.store(is_healthy());
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    Logger::info("UDP transport monitor stopped");
}

void WFBStream::update_statistics() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    
    auto now = std::chrono::high_resolution_clock::now();
    static auto last_update = now;
    
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_update);
    if (elapsed.count() >= 1000) { // Update every second
        uint64_t packets = packets_sent_.load();
        uint64_t bytes = total_bytes_sent_.load();
        
        stats_.packets_sent = packets;
        stats_.bytes_sent = bytes;
        stats_.throughput_mbps = (bytes * 8.0) / 1000000.0;
        stats_.current_sequence = current_sequence_.load();
        stats_.fec_redundancy = config_.fec_redundancy;
        
        last_update = now;
    }
}

// StreamManager implementation
StreamManager::StreamManager(const StreamConfig& config) 
    : config_(config)
    , healthy_(false) {
}

StreamManager::~StreamManager() {
    stop();
}

bool StreamManager::initialize() {
    Logger::info("Initializing Stream Manager");
    
    stream_ = std::make_unique<WFBStream>(config_);
    if (!stream_->initialize()) {
        Logger::error("Failed to initialize WFB stream");
        return false;
    }
    
    // Publish healthy state before the worker checks its loop condition.
    healthy_.store(true);
    stats_thread_ = std::thread(&StreamManager::optimize_performance, this);
    Logger::info("Stream Manager initialized successfully");
    return true;
}

void StreamManager::stop() {
    if (!healthy_.load()) {
        return;
    }
    
    Logger::info("Stopping Stream Manager");
    healthy_.store(false);
    
    if (stats_thread_.joinable()) {
        stats_thread_.join();
    }
    
    if (stream_) {
        stream_->stop();
        stream_.reset();
    }
    
    Logger::info("Stream Manager stopped");
}

void StreamManager::restart() {
    Logger::info("Restarting Stream Manager");
    stop();
    
    std::this_thread::sleep_for(std::chrono::seconds(1));
    
    if (initialize()) {
        Logger::info("Stream Manager restarted successfully");
    } else {
        Logger::error("Failed to restart Stream Manager");
    }
}

bool StreamManager::send_frame(const EncodedFrame& frame) {
    if (!healthy_.load() || !stream_) {
        return false;
    }
    
    return stream_->send_frame(frame);
}

bool StreamManager::send_config(const void* config_data, size_t size) {
    if (!healthy_.load() || !stream_) {
        return false;
    }
    
    return stream_->send_data(config_data, size, 2); // 2 = config packet type
}

uint64_t StreamManager::get_bytes_sent() const {
    if (stream_) {
        return stream_->get_bytes_sent();
    }
    return 0;
}

const StreamStats& StreamManager::get_stats() const {
    static StreamStats empty_stats;
    if (stream_) {
        return stream_->get_stats();
    }
    return empty_stats;
}

void StreamManager::set_target(const std::string& address, int port) {
    if (stream_) {
        stream_->set_target_address(address, port);
    }
    Logger::info("Stream target updated: " + address + ":" + std::to_string(port));
}

void StreamManager::disconnect() {
    if (stream_) {
        stream_->stop();
    }
    Logger::info("Stream disconnected");
}

void StreamManager::reconnect() {
    if (stream_) {
        stream_->initialize();
    }
    Logger::info("Stream reconnected");
}

void StreamManager::optimize_performance() {
    Logger::info("Stream performance optimization started");
    
    while (healthy_.load()) {
        try {
            // Update configuration based on statistics
            if (stream_) {
                update_config_from_stats();
            }
            
            std::this_thread::sleep_for(std::chrono::seconds(2));
            
        } catch (const std::exception& e) {
            Logger::error("Exception in performance optimization: " + std::string(e.what()));
        }
    }
    
    Logger::info("Stream performance optimization stopped");
}

void StreamManager::update_config_from_stats() {
    // Adjust FEC based on packet loss
    // Adjust bitrate based on throughput
    // This would implement adaptive streaming logic
    
    // For now, just log statistics
    auto stats = get_stats();
    
    static auto last_log = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    
    if (std::chrono::duration_cast<std::chrono::seconds>(now - last_log).count() >= 5) {
        Logger::info("Stream stats - Packets: " + std::to_string(stats.packets_sent) + 
                    ", Throughput: " + std::to_string(stats.throughput_mbps) + " Mbps");
        last_log = now;
    }
}

} // namespace fpv_streamer