#!/usr/bin/env python3
"""Validate RTP/H.264 packet structure and forward packets to an FFmpeg receiver."""
import signal
import socket
import sys

if len(sys.argv) != 3:
    print("usage: validate_rtp.py INPUT_PORT OUTPUT_PORT", file=sys.stderr)
    sys.exit(2)

input_port = int(sys.argv[1])
output_port = int(sys.argv[2])
running = True

def stop(_signum, _frame):
    global running
    running = False

signal.signal(signal.SIGTERM, stop)
signal.signal(signal.SIGINT, stop)

receiver = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
receiver.bind(("127.0.0.1", input_port))
receiver.settimeout(0.2)
forwarder = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

last_sequence = None
expected_ssrc = None
current_timestamp = None
last_completed_timestamp = None
fu_open = False
packets = 0
frames = 0
fu_starts = 0
fu_ends = 0

def fail(message):
    print("FAIL: " + message, file=sys.stderr, flush=True)
    sys.exit(1)

while running:
    try:
        packet, _source = receiver.recvfrom(65535)
    except socket.timeout:
        continue
    except OSError as exc:
        if not running:
            break
        fail("UDP receive failed: " + str(exc))

    if len(packet) < 13 or len(packet) > 1200:
        fail("RTP packet length outside [13, 1200]")
    if packet[0] != 0x80:
        fail("unexpected RTP version, padding, extension or CSRC fields")
    if (packet[1] & 0x7f) != 96:
        fail("unexpected RTP payload type")

    sequence = int.from_bytes(packet[2:4], "big")
    timestamp = int.from_bytes(packet[4:8], "big")
    ssrc = int.from_bytes(packet[8:12], "big")
    marker = bool(packet[1] & 0x80)
    payload = packet[12:]

    if last_sequence is not None and sequence != ((last_sequence + 1) & 0xffff):
        fail("RTP sequence discontinuity: expected %d, received %d" %
             (((last_sequence + 1) & 0xffff), sequence))
    if expected_ssrc is None:
        expected_ssrc = ssrc
    elif ssrc != expected_ssrc:
        fail("SSRC changed during a single stream")

    if current_timestamp is None:
        if timestamp == last_completed_timestamp:
            fail("new access unit reused the previous RTP timestamp")
        current_timestamp = timestamp
    elif timestamp != current_timestamp:
        fail("RTP timestamp changed before the access-unit marker")

    nal_type = payload[0] & 0x1f
    if nal_type == 28:  # H.264 FU-A
        if len(payload) < 3:
            fail("truncated FU-A payload")
        fu_header = payload[1]
        fu_nal_type = fu_header & 0x1f
        if not (1 <= fu_nal_type <= 23):
            fail("invalid FU-A original NAL type %d" % fu_nal_type)
        start = bool(fu_header & 0x80)
        end = bool(fu_header & 0x40)
        if fu_header & 0x20:
            fail("FU-A reserved bit must be zero")
        if start:
            if fu_open:
                fail("FU-A start received before previous NAL ended")
            fu_open = True
            fu_starts += 1
        elif not fu_open:
            fail("FU-A continuation received without a start fragment")
        if end:
            if not fu_open:
                fail("FU-A end received without an open fragmented NAL")
            fu_open = False
            fu_ends += 1
    elif not (1 <= nal_type <= 23):
        fail("unsupported H.264 RTP NAL type %d" % nal_type)
    elif fu_open:
        fail("new NAL unit received before FU-A end fragment")

    try:
        forwarded = forwarder.sendto(packet, ("127.0.0.1", output_port))
    except OSError as exc:
        fail("RTP forward failed: " + str(exc))
    if forwarded != len(packet):
        fail("short RTP forward")

    packets += 1
    last_sequence = sequence
    if marker:
        if fu_open:
            fail("access-unit marker set before FU-A end fragment")
        frames += 1
        last_completed_timestamp = timestamp
        current_timestamp = None

receiver.close()
forwarder.close()
if packets == 0 or frames == 0:
    fail("no complete RTP access unit received")
if fu_ends == 0:
    fail("test stream did not complete any FU-A fragmentation")
if fu_starts < fu_ends or fu_starts - fu_ends > 1:
    fail("invalid FU-A start/end accounting")
if fu_open and fu_starts - fu_ends != 1:
    fail("incomplete FU-A fragmentation state")
print("PASS: validated %d RTP packets, %d access units and %d FU-A fragmented NALs" %
      (packets, frames, fu_starts), flush=True)
