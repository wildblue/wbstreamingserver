#include "streaming/h265_rtp_packetizer.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
using fpv_streamer::rtp::RtpPayloadPacket;using fpv_streamer::rtp::make_rtp_packet;using fpv_streamer::rtp::packetize_h265_annexb;
namespace{int failures=0;void check(bool v,const char*m){if(!v){std::cerr<<"FAIL: "<<m<<'\n';++failures;}}}
int main(){
 std::vector<uint8_t> mixed={0,0,0,1,0x26,0x01,0xaa,0xbb,0,0,1,0x02,0x01,0xcc};
 std::vector<RtpPayloadPacket> packets;std::string error;
 check(packetize_h265_annexb(mixed,packets,&error),"mixed Annex-B start codes accepted");
 check(packets.size()==2,"two HEVC NALs produce single-NAL packets");
 if(packets.size()==2){check(!packets[0].marker,"first marker clear");check(packets[1].marker,"last marker set");check(packets[0].payload[0]==0x26&&packets[0].payload[1]==1,"single-NAL header preserved");}
 std::vector<uint8_t> large={0,0,0,1,0x26,0x01};for(size_t i=0;i<2500;++i)large.push_back(static_cast<uint8_t>((i%251)+1));
 check(packetize_h265_annexb(large,packets,&error),"large HEVC NAL packetizes");check(packets.size()==3,"large NAL becomes three FU packets");
 std::vector<uint8_t> rebuilt;
 if(packets.size()==3){
  rebuilt.push_back(static_cast<uint8_t>((packets[0].payload[0]&0x81)|((packets[0].payload[2]&0x3f)<<1)));rebuilt.push_back(packets[0].payload[1]);
  for(size_t i=0;i<packets.size();++i){const auto&p=packets[i];check(p.payload.size()<=1188,"1200-byte RTP ceiling");check(((p.payload[0]>>1)&0x3f)==49,"FU payload type 49");uint8_t fu=p.payload[2];check(((fu&0x80)!=0)==(i==0),"FU start only first");check(((fu&0x40)!=0)==(i+1==packets.size()),"FU end only final");check(p.marker==(i+1==packets.size()),"marker only final AU packet");check(p.payload.size()>3,"FU payload nonempty, no DONL");rebuilt.insert(rebuilt.end(),p.payload.begin()+3,p.payload.end());}
  check(rebuilt.size()==large.size()-4,"FU reconstructed size");check(std::equal(rebuilt.begin(),rebuilt.end(),large.begin()+4),"FU reconstruction preserves original NAL");
 }
 RtpPayloadPacket tiny{{0x26,1,0xaa},true};auto last=make_rtp_packet(tiny,65535,0x12345678,0x90abcdef);auto wrap=make_rtp_packet(tiny,0,0x12345678,0x90abcdef);
 check(last.size()==15&&last[0]==0x80&&last[1]==0xe0,"RTP v2 marker/PT");check(last[2]==0xff&&last[3]==0xff,"seq 65535");check(wrap[2]==0&&wrap[3]==0,"sequence wraps");check(last[4]==0x12&&last[7]==0x78,"timestamp BE");check(last[8]==0x90&&last[11]==0xef,"SSRC BE");
 check(!packetize_h265_annexb({0x26,1,0xaa},packets,&error),"raw NAL rejected");check(!packetize_h265_annexb({0,0,1,0xa6,1},packets,&error),"forbidden bit rejected");check(!packetize_h265_annexb({0,0,1,0x26,0},packets,&error),"zero TID rejected");check(!packetize_h265_annexb({0,0,1,0x26},packets,&error),"truncated header rejected");check(!packetize_h265_annexb(mixed,packets,&error,15),"small MTU rejected");check(packets.empty(),"failure clears output");
 if(failures){std::cerr<<failures<<" HEVC tests failed\n";return EXIT_FAILURE;}std::cout<<"PASS: RFC 7798 HEVC RTP packetizer tests\n";return EXIT_SUCCESS;
}
