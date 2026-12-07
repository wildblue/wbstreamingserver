# RTP/UDP video transport

**Status:** Phase 1 RTP groundwork passes hosted x86_64 and aarch64 end-to-end receiver decode. Verified by [Actions run #47925492536](https://github.com/wildblue/wbstreamingserver/actions/runs/47925492536). This is RTP over ordinary UDP, not WFB-NG.

## Configuration

Set:

```ini
stream.protocol=rtp
stream.target_address=127.0.0.1
stream.port=5600
```

The current implementation supports H.264 Annex-B elementary-stream input. It emits RTP version 2 packets with dynamic payload type 96 and a 90 kHz timestamp clock. A single H.264 NAL unit is carried directly when it fits; larger NAL units are fragmented using RFC 6184 FU-A. The marker bit is set on the final packet of each encoded access unit.

The RTP packet size is capped at 1200 bytes, including the 12-byte RTP header. This is intentionally conservative for common MTUs and below the upstream WFB-NG payload guidance; the exact deployed wfb_tx version and configuration still need to be checked.

## Receiver example

Create an SDP description matching the configured destination port:

```sdp
v=0
o=- 0 0 IN IP4 127.0.0.1
s=FPV Stream
c=IN IP4 127.0.0.1
t=0 0
m=video 5600 RTP/AVP 96
a=rtpmap:96 H264/90000
a=fmtp:96 packetization-mode=1
```

Then receive with FFmpeg:

```sh
ffmpeg -protocol_whitelist file,udp,rtp -i receiver.sdp -frames:v 1 -f null -
```

The CI end-to-end test starts the actual server with the sample-image fallback and requires a separate FFmpeg process to decode a frame through this RTP path. Run #47925492536 passed on both x86_64 and aarch64; both job logs contain the receiver decode and clean-shutdown PASS messages.

## Scope and limitations

- The legacy `stream.protocol=udp` mode remains raw elementary-stream bytes split into UDP datagrams. It is not RTP.
- `stream.protocol=rtp` currently supports H.264 Annex-B only. H.265/HEVC, MJPEG, AVCC input and SDP generation/distribution are not implemented.
- This is not WFB-NG. It does not configure radios, start `wfb_tx`/`wfb_rx`, provide FEC, encryption, link telemetry or RF recovery.
- A successful loopback RTP decode does not prove interoperability with a specific WFB-NG release or radio adapter.
- The RTP timestamp is derived from captured frame sequence and configured frame rate in the 90 kHz clock domain. Hardware timestamp accuracy and discontinuity behavior still need physical-device testing.
- RTP/UDP has no retransmission. Packet loss can damage an access unit; WFB-NG must provide its own radio-link FEC/recovery when integrated.

## Next acceptance gates

1. Add packetizer-focused tests for 3-byte/4-byte Annex-B start codes, single-NAL packets, FU-A start/middle/end flags, sequence wrap, timestamp progression and marker placement.
3. Validate a long-running receiver and packet-size limits.
4. Connect RTP/UDP output to a real upstream `wfb_tx` process and decode at `wfb_rx` before claiming WFB-NG support.


## HEVC / H.265 RTP transport

This branch adds explicit stream.protocol=rtp-h265 using RFC 7798 non-interleaved HEVC packetization. Single-NAL packets preserve the two-byte HEVC header; oversized NALs use FU type 49 with preserved F/LayerId/TID and correct start/end bits. DONL is omitted (sprop-max-don-diff=0), and the RTP marker is set only on the final packet of an access unit. FFmpeg packet PTS is rescaled from the configured codec time base to the required 90 kHz RTP clock.

The CI workflow runs both H.264 and H.265 through the actual server and independent FFmpeg RTP receivers. Existing stream.protocol=rtp remains the H.264 compatibility mode. HEVC must use stream.protocol=rtp-h265 and video.output_encoder=h265. This remains RTP/UDP, not WFB-NG.
