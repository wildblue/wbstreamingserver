#pragma once
#include "streaming/rtp_packet.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>
namespace fpv_streamer { namespace rtp {
// RFC 7798 non-interleaved HEVC packetization; DONL is omitted (sprop-max-don-diff=0).
inline bool packetize_h265_annexb(const std::vector<uint8_t>& annex_b,std::vector<RtpPayloadPacket>& output,std::string* error=nullptr,size_t max_rtp_packet_size=1200) {
 constexpr size_t hdr=12; constexpr uint8_t fu_type=49; output.clear();
 auto reject=[&](const char* m){if(error)*error=m;output.clear();return false;};
 if(max_rtp_packet_size<hdr+4||max_rtp_packet_size>65507)return reject("invalid RTP packet size limit");
 if(annex_b.empty())return reject("empty H.265 access unit");
 const size_t max_payload=max_rtp_packet_size-hdr;
 struct Nal{size_t offset;size_t size;};
 auto find=[&](size_t from,size_t& n)->size_t{
  for(size_t i=from;i+2<annex_b.size();++i){
   if(i+3<annex_b.size()&&annex_b[i]==0&&annex_b[i+1]==0&&annex_b[i+2]==0&&annex_b[i+3]==1){n=4;return i;}
   if(annex_b[i]==0&&annex_b[i+1]==0&&annex_b[i+2]==1){n=3;return i;}
  } n=0;return std::string::npos;
 };
 std::vector<Nal> nals;size_t code=0;size_t start=find(0,code);
 if(start==std::string::npos)return reject("Annex-B start code not found");
 for(size_t i=0;i<start;++i)if(annex_b[i]!=0)return reject("non-zero data before first start code");
 while(start!=std::string::npos){
  size_t ns=start+code,next_code=0,next=find(ns,next_code);
  size_t end=next==std::string::npos?annex_b.size():next;
  while(end>ns&&annex_b[end-1]==0)--end;
  if(end>ns){
   if(end-ns<2)return reject("truncated H.265 NAL header");
   uint8_t a=annex_b[ns],b=annex_b[ns+1],type=static_cast<uint8_t>((a>>1)&0x3f);
   if((a&0x80)!=0||type>=48||(b&7)==0)return reject("invalid or unsupported H.265 NAL unit");
   nals.push_back({ns,end-ns});
  }
  start=next;code=next_code;
 }
 if(nals.empty())return reject("no H.265 NAL units found");
 for(size_t i=0;i<nals.size();++i){
  const auto& nal=nals[i];const uint8_t* p=annex_b.data()+nal.offset;bool last=i+1==nals.size();
  if(nal.size<=max_payload){RtpPayloadPacket out;out.payload.assign(p,p+nal.size);out.marker=last;output.push_back(std::move(out));continue;}
  uint8_t ph0=static_cast<uint8_t>((p[0]&0x81)|(fu_type<<1)),ph1=p[1],type=static_cast<uint8_t>((p[0]>>1)&0x3f);
  size_t offset=2;bool first=true;
  while(offset<nal.size){
   size_t chunk=std::min(max_payload-3,nal.size-offset);bool final=offset+chunk==nal.size;
   RtpPayloadPacket out;out.payload.resize(3+chunk);out.payload[0]=ph0;out.payload[1]=ph1;
   out.payload[2]=static_cast<uint8_t>(type|(first?0x80:0)|(final?0x40:0));
   std::memcpy(out.payload.data()+3,p+offset,chunk);out.marker=last&&final;output.push_back(std::move(out));
   first=false;offset+=chunk;
  }
 }
 if(error)error->clear();return !output.empty();
}
} }
