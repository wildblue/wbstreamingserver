#!/usr/bin/env bash
set -Eeuo pipefail

PORT="${1:-15600}"
LOG_DIR="${FPV_TEST_LOG_DIR:-${RUNNER_TEMP:-/tmp}/fpv-udp-e2e}"
mkdir -p "$LOG_DIR"
CONFIG_FILE="$LOG_DIR/stream-test.conf"
SERVER_LOG="$LOG_DIR/server.log"
RECEIVER_LOG="$LOG_DIR/receiver.log"
VALIDATOR_LOG="$LOG_DIR/rtp-validator.log"
SDP_FILE="$LOG_DIR/receiver.sdp"
RTP_FORWARD_PORT=$((PORT + 2))
SERVER_PID=""
RECEIVER_PID=""
PROXY_PID=""

cleanup() {
  if [[ -n "$SERVER_PID" ]] && kill -0 "$SERVER_PID" 2>/dev/null; then
    kill -TERM "$SERVER_PID" 2>/dev/null || true
    wait "$SERVER_PID" 2>/dev/null || true
  fi
  if [[ -n "$RECEIVER_PID" ]] && kill -0 "$RECEIVER_PID" 2>/dev/null; then
    kill "$RECEIVER_PID" 2>/dev/null || true
    wait "$RECEIVER_PID" 2>/dev/null || true
  fi
  if [[ -n "$PROXY_PID" ]] && kill -0 "$PROXY_PID" 2>/dev/null; then
    kill -TERM "$PROXY_PID" 2>/dev/null || true
    wait "$PROXY_PID" 2>/dev/null || true
  fi
}
trap cleanup EXIT

cat > "$CONFIG_FILE" <<EOF
video.device_path=/dev/wb-fpv-ci-no-camera
video.width=640
video.height=480
video.fps=15
video.bitrate=1200000
video.output_encoder=h264
video.use_hardware_encoder=false
video.enable_region_compression=false
stream.protocol=rtp
stream.target_address=127.0.0.1
stream.port=$PORT
web.port=0
EOF

if ! command -v ffmpeg >/dev/null 2>&1 || ! command -v python3 >/dev/null 2>&1; then
  echo "ffmpeg and python3 are required for the RTP validation/decode test" >&2
  exit 2
fi

cat > "$SDP_FILE" <<EOF
v=0
o=- 0 0 IN IP4 127.0.0.1
s=FPV Stream
c=IN IP4 127.0.0.1
t=0 0
m=video $RTP_FORWARD_PORT RTP/AVP 96
a=rtpmap:96 H264/90000
a=fmtp:96 packetization-mode=1
EOF

echo "Starting RTP packet validator proxy on 127.0.0.1:$PORT -> $RTP_FORWARD_PORT"
python3 .github/scripts/validate_rtp.py "$PORT" "$RTP_FORWARD_PORT" >"$VALIDATOR_LOG" 2>&1 &
PROXY_PID=$!
sleep 0.5

echo "Starting FFmpeg RTP/H.264 receiver on 127.0.0.1:$RTP_FORWARD_PORT"
timeout 25s ffmpeg -nostdin -hide_banner -loglevel error \
  -protocol_whitelist file,udp,rtp -i "$SDP_FILE" \
  -frames:v 1 -f null - >"$RECEIVER_LOG" 2>&1 &
RECEIVER_PID=$!

# Give FFmpeg time to bind before the server starts sending.
sleep 1

echo "Starting the actual fpv-streamer server with its sample-image fallback"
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
    echo "fpv-streamer exited before the receiver decoded a frame (status $server_status)" >&2
    cat "$SERVER_LOG" >&2
    cat "$RECEIVER_LOG" >&2
    exit 1
  fi

  sleep 0.1
done

if [[ "$decoded" -ne 1 ]]; then
  echo "Receiver did not decode an H.264 frame before timeout (ffmpeg status $receiver_status)" >&2
  cat "$SERVER_LOG" >&2
  cat "$RECEIVER_LOG" >&2
  cat "$VALIDATOR_LOG" >&2
  exit 1
fi

if kill -0 "$PROXY_PID" 2>/dev/null; then
  kill -TERM "$PROXY_PID" 2>/dev/null || true
fi
set +e
wait "$PROXY_PID"
proxy_status=$?
set -e
PROXY_PID=""
if [[ "$proxy_status" -ne 0 ]]; then
  echo "RTP packet validation failed (status $proxy_status)" >&2
  cat "$VALIDATOR_LOG" >&2
  exit 1
fi

echo "PASS: FFmpeg decoded H.264 and the RTP validator accepted packet headers, sequence/timestamps, marker bits and FU-A fragmentation."

# Stop cleanly and retain logs for the Actions artifact.
kill -TERM "$SERVER_PID"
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
