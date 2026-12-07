#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace fpv_streamer {
namespace rtp {

struct H264PayloadPacket {
    std::vector<uint8_t> payload;
    bool marker = false;
};

// Convert one Annex-B H.264 access unit into RFC 6184 single-NAL/FU-A payloads.
// RTP headers are added separately so packetization can be tested without sockets.
inline bool packetize_h264_annexb(const std::vector<uint8_t>& annex_b,
                                  std::vector<H264PayloadPacket>& output,
                                  std::string* error = nullptr,
                                  size_t max_rtp_packet_size = 1200) {
    constexpr size_t kRtpHeaderSize = 12;
    constexpr uint8_t kFuAType = 28;
    output.clear();

    auto reject = [&](const char* message) {
        if (error) *error = message;
        output.clear();
        return false;
    };

    if (max_rtp_packet_size < kRtpHeaderSize + 3 ||
        max_rtp_packet_size > 65507) {
        return reject("invalid RTP packet size limit");
    }
    if (annex_b.empty()) return reject("empty H.264 access unit");

    const size_t max_payload = max_rtp_packet_size - kRtpHeaderSize;
    struct NalUnit { size_t offset; size_t size; };

    auto find_start_code = [&](size_t from, size_t& code_size) -> size_t {
        for (size_t i = from; i + 2 < annex_b.size(); ++i) {
            if (i + 3 < annex_b.size() &&
                annex_b[i] == 0 && annex_b[i + 1] == 0 &&
                annex_b[i + 2] == 0 && annex_b[i + 3] == 1) {
                code_size = 4;
                return i;
            }
            if (annex_b[i] == 0 && annex_b[i + 1] == 0 && annex_b[i + 2] == 1) {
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
    if (start == std::string::npos) return reject("Annex-B start code not found");
    for (size_t i = 0; i < start; ++i) {
        if (annex_b[i] != 0) return reject("non-zero data before first start code");
    }

    while (start != std::string::npos) {
        const size_t nal_start = start + code_size;
        size_t next_code_size = 0;
        const size_t next_start = find_start_code(nal_start, next_code_size);
        size_t nal_end = next_start == std::string::npos ? annex_b.size() : next_start;
        while (nal_end > nal_start && annex_b[nal_end - 1] == 0) --nal_end;
        if (nal_end > nal_start) {
            const uint8_t header = annex_b[nal_start];
            const uint8_t type = header & 0x1f;
            if ((header & 0x80) != 0 || type == 0 || type > 23) {
                return reject("invalid or unsupported H.264 NAL unit");
            }
            nals.push_back({nal_start, nal_end - nal_start});
        }
        start = next_start;
        code_size = next_code_size;
    }
    if (nals.empty()) return reject("no H.264 NAL units found");

    for (size_t index = 0; index < nals.size(); ++index) {
        const auto& nal = nals[index];
        const uint8_t* data = annex_b.data() + nal.offset;
        const bool last_nal = index + 1 == nals.size();
        if (nal.size <= max_payload) {
            H264PayloadPacket packet;
            packet.payload.assign(data, data + nal.size);
            packet.marker = last_nal;
            output.push_back(std::move(packet));
            continue;
        }

        const uint8_t indicator = static_cast<uint8_t>((data[0] & 0xe0) | kFuAType);
        const uint8_t original_type = data[0] & 0x1f;
        size_t offset = 1;
        bool first = true;
        while (offset < nal.size) {
            const size_t chunk = std::min(max_payload - 2, nal.size - offset);
            const bool final = offset + chunk == nal.size;
            H264PayloadPacket packet;
            packet.payload.resize(2 + chunk);
            packet.payload[0] = indicator;
            packet.payload[1] = static_cast<uint8_t>(original_type |
                (first ? 0x80 : 0x00) | (final ? 0x40 : 0x00));
            std::memcpy(packet.payload.data() + 2, data + offset, chunk);
            packet.marker = last_nal && final;
            output.push_back(std::move(packet));
            first = false;
            offset += chunk;
        }
    }
    if (error) error->clear();
    return !output.empty();
}

inline std::vector<uint8_t> make_rtp_packet(const H264PayloadPacket& payload,
                                            uint16_t sequence,
                                            uint32_t timestamp,
                                            uint32_t ssrc) {
    std::vector<uint8_t> packet(12 + payload.payload.size());
    packet[0] = 0x80;
    packet[1] = static_cast<uint8_t>((payload.marker ? 0x80 : 0x00) | 96);
    packet[2] = static_cast<uint8_t>(sequence >> 8);
    packet[3] = static_cast<uint8_t>(sequence);
    packet[4] = static_cast<uint8_t>(timestamp >> 24);
    packet[5] = static_cast<uint8_t>(timestamp >> 16);
    packet[6] = static_cast<uint8_t>(timestamp >> 8);
    packet[7] = static_cast<uint8_t>(timestamp);
    packet[8] = static_cast<uint8_t>(ssrc >> 24);
    packet[9] = static_cast<uint8_t>(ssrc >> 16);
    packet[10] = static_cast<uint8_t>(ssrc >> 8);
    packet[11] = static_cast<uint8_t>(ssrc);
    std::copy(payload.payload.begin(), payload.payload.end(), packet.begin() + 12);
    return packet;
}

} // namespace rtp
} // namespace fpv_streamer
