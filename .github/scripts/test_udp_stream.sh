#!/usr/bin/env bash
set -Eeuo pipefail

PORT="${1:-15600}"
CODEC="${2:-h264}"
case "$CODEC" in
  h264) STREAM_PROTOCOL="rtp"; RTP_CODEC="H264"; USE_VALIDATOR=1 ;;
  h265) STREAM_PROTOCOL="rtp-h265"; RTP_CODEC="H265"; USE_VALIDATOR=0 ;;
  *) echo "Unsupported test codec: $CODEC" >&2; exit 2 ;;
esac
LOG_DIR="${FPV_TEST_LOG_DIR:-${RUNNER_TEMP:-/tmp}/fpv-udp-e2e}"
mkdir -p "$LOG_DIR"
CONFIG_FILE="$LOG_DIR/stream-test.conf"
SERVER_LOG="$LOG_DIR/server.log"
RECEIVER_LOG="$LOG_DIR/receiver.log"
VALIDATOR_LOG="$LOG_DIR/rtp-validator.log"
SDP_FILE="$LOG_DIR/receiver.sdp"
RTP_FORWARD_PORT=$((PORT + 2))
RECEIVER_PORT="$PORT"
SERVER_PID=""
RECEIVER_PID=""
VALIDATOR_PID=""

if [[ "$USE_VALIDATOR" -eq 1 ]]; then
  RECEIVER_PORT="$RTP_FORWARD_PORT"
fi

cleanup() {
  if [[ -n "$SERVER_PID" ]] && kill -0 "$SERVER_PID" 2>/dev/null; then
    kill -TERM "$SERVER_PID" 2>/dev/null || true
    wait "$SERVER_PID" 2>/dev/null || true
  fi
  if [[ -n "$RECEIVER_PID" ]] && kill -0 "$RECEIVER_PID" 2>/dev/null; then
    kill "$RECEIVER_PID" 2>/dev/null || true
    wait "$RECEIVER_PID" 2>/dev/null || true
  fi
  if [[ -n "$VALIDATOR_PID" ]] && kill -0 "$VALIDATOR_PID" 2>/dev/null; then
    kill -TERM "$VALIDATOR_PID" 2>/dev/null || true
    wait "$VALIDATOR_PID" 2>/dev/null || true
  fi
}
trap cleanup EXIT

cat > "$CONFIG_FILE" <<EOF
video.device_path=/dev/wb-fpv-ci-no-camera
video.width=640
video.height=480
video.fps=15
video.bitrate=1200000
video.output_encoder=$CODEC
video.use_hardware_encoder=false
video.enable_region_compression=false
stream.protocol=$STREAM_PROTOCOL
stream.target_address=127.0.0.1
stream.port=$PORT
web.port=0
EOF

if ! command -v ffmpeg >/dev/null 2>&1 || ! command -v python3 >/dev/null 2>&1; then
  echo "ffmpeg and python3 are required for the RTP receiver test" >&2
  exit 2
fi

cat > "$SDP_FILE" <<EOF
v=0
o=- 0 0 IN IP4 127.0.0.1
s=FPV Stream
c=IN IP4 127.0.0.1
t=0 0
m=video $RECEIVER_PORT RTP/AVP 96
a=rtpmap:96 $RTP_CODEC/90000
EOF
if [[ "$CODEC" == "h264" ]]; then
  echo "a=fmtp:96 packetization-mode=1" >> "$SDP_FILE"
fi

if [[ "$USE_VALIDATOR" -eq 1 ]]; then
  echo "Starting H.264 RTP packet validator proxy on 127.0.0.1:$PORT -> $RECEIVER_PORT"
  python3 .github/scripts/validate_rtp.py "$PORT" "$RECEIVER_PORT" >"$VALIDATOR_LOG" 2>&1 &
  VALIDATOR_PID=$!
  sleep 0.5
fi

echo "Starting FFmpeg RTP/$RTP_CODEC receiver on 127.0.0.1:$RECEIVER_PORT"
timeout 25s ffmpeg -nostdin -hide_banner -loglevel error \
  -protocol_whitelist file,udp,rtp -i "$SDP_FILE" \
  -frames:v 1 -f null - >"$RECEIVER_LOG" 2>&1 &
RECEIVER_PID=$!

sleep 1
echo "Starting actual fpv-streamer server with sample-image fallback"
./build/fpv-streamer --config "$CONFIG_FILE" >"$SERVER_LOG" 2>&1 &
SERVER_PID=$!

decoded=0
receiver_status=0
for attempt in $(seq 1 250); do
  if ! kill -0 "$RECEIVER_PID" 2>/dev/null; then
    set +e
    wait "$RECEIVER_PID"
    receiver_status=$?
    set -e
    RECEIVER_PID=""
    if [[ "$receiver_status" -eq 0 ]]; then
      decoded=1
    fi
    break
  fi
  if ! kill -0 "$SERVER_PID" 2>/dev/null; then
    set +e
    wait "$SERVER_PID"
    server_status=$?
    set -e
    SERVER_PID=""
    echo "fpv-streamer exited before receiver decoded a frame (status $server_status)" >&2
    cat "$SERVER_LOG" "$RECEIVER_LOG" >&2
    [[ ! -f "$VALIDATOR_LOG" ]] || cat "$VALIDATOR_LOG" >&2
    exit 1
  fi
  sleep 0.1
done

if [[ "$decoded" -ne 1 ]]; then
  echo "FFmpeg did not decode an $RTP_CODEC frame before timeout (status $receiver_status)" >&2
  cat "$SERVER_LOG" "$RECEIVER_LOG" >&2
  [[ ! -f "$VALIDATOR_LOG" ]] || cat "$VALIDATOR_LOG" >&2
  exit 1
fi

if [[ -n "$VALIDATOR_PID" ]]; then
  kill -TERM "$VALIDATOR_PID" 2>/dev/null || true
  set +e
  wait "$VALIDATOR_PID"
  validator_status=$?
  set -e
  VALIDATOR_PID=""
  if [[ "$validator_status" -ne 0 ]]; then
    echo "RTP packet validation failed (status $validator_status)" >&2
    cat "$VALIDATOR_LOG" >&2
    exit 1
  fi
  echo "PASS: FFmpeg decoded H.264 and validator accepted RTP headers, sequence/timestamps, marker bits and FU-A fragmentation."
else
  echo "PASS: FFmpeg decoded H.265 from fpv-streamer over loopback RTP/UDP."
fi

kill -TERM "$SERVER_PID" 2>/dev/null || true
set +e
wait "$SERVER_PID"
server_status=$?
set -e
SERVER_PID=""
if [[ "$server_status" -ne 0 ]]; then
  echo "fpv-streamer did not shut down cleanly (status $server_status)" >&2
  cat "$SERVER_LOG" >&2
  exit 1
fi

echo "PASS: fpv-streamer shut down cleanly."
