#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
namespace fpv_streamer { namespace rtp {
struct RtpPayloadPacket { std::vector<uint8_t> payload; bool marker = false; };
inline std::vector<uint8_t> make_rtp_packet(const RtpPayloadPacket& payload,uint16_t sequence,uint32_t timestamp,uint32_t ssrc) {
 std::vector<uint8_t> packet(12+payload.payload.size()); packet[0]=0x80;
 packet[1]=static_cast<uint8_t>((payload.marker?0x80:0x00)|96);
 packet[2]=static_cast<uint8_t>(sequence>>8); packet[3]=static_cast<uint8_t>(sequence);
 packet[4]=static_cast<uint8_t>(timestamp>>24); packet[5]=static_cast<uint8_t>(timestamp>>16);
 packet[6]=static_cast<uint8_t>(timestamp>>8); packet[7]=static_cast<uint8_t>(timestamp);
 packet[8]=static_cast<uint8_t>(ssrc>>24); packet[9]=static_cast<uint8_t>(ssrc>>16);
 packet[10]=static_cast<uint8_t>(ssrc>>8); packet[11]=static_cast<uint8_t>(ssrc);
 std::copy(payload.payload.begin(),payload.payload.end(),packet.begin()+12); return packet;
}
} }
