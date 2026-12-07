#!/usr/bin/env bash
set -Eeuo pipefail

PORT="${1:-15600}"
CODEC="${2:-h264}"
case "$CODEC" in
  h264) STREAM_PROTOCOL="rtp"; RTP_CODEC="H264" ;;
  h265) STREAM_PROTOCOL="rtp-h265"; RTP_CODEC="H265" ;;
  *) echo "Unsupported test codec: $CODEC" >&2; exit 2 ;;
esac
LOG_DIR="${FPV_TEST_LOG_DIR:-${RUNNER_TEMP:-/tmp}/fpv-udp-e2e}"
mkdir -p "$LOG_DIR"
CONFIG_FILE="$LOG_DIR/stream-test.conf"
SERVER_LOG="$LOG_DIR/server.log"
RECEIVER_LOG="$LOG_DIR/receiver.log"
SDP_FILE="$LOG_DIR/receiver.sdp"
SERVER_PID=""
RECEIVER_PID=""

cleanup() {
  if [[ -n "$SERVER_PID" ]] && kill -0 "$SERVER_PID" 2>/dev/null; then
    kill -TERM "$SERVER_PID" 2>/dev/null || true
    wait "$SERVER_PID" 2>/dev/null || true
  fi
  if [[ -n "$RECEIVER_PID" ]] && kill -0 "$RECEIVER_PID" 2>/dev/null; then
    kill "$RECEIVER_PID" 2>/dev/null || true
    wait "$RECEIVER_PID" 2>/dev/null || true
  fi
}
trap cleanup EXIT

cat > "$CONFIG_FILE" <<EOF
video.device_path=/dev/wb-fpv-ci-no-camera
video.width=320
video.height=240
video.fps=15
video.bitrate=400000
video.output_encoder=$CODEC
video.use_hardware_encoder=false
video.enable_region_compression=false
stream.protocol=$STREAM_PROTOCOL
stream.target_address=127.0.0.1
stream.port=$PORT
web.port=0
EOF

if ! command -v ffmpeg >/dev/null 2>&1; then
  echo "ffmpeg CLI is required for the UDP decode test" >&2
  exit 2
fi

cat > "$SDP_FILE" <<EOF
v=0
o=- 0 0 IN IP4 127.0.0.1
s=FPV Stream
c=IN IP4 127.0.0.1
t=0 0
m=video $PORT RTP/AVP 96
a=rtpmap:96 $RTP_CODEC/90000
EOF

echo "Starting FFmpeg RTP/$RTP_CODEC receiver on 127.0.0.1:$PORT"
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
  exit 1
fi

echo "PASS: FFmpeg decoded at least one $RTP_CODEC frame from fpv-streamer over loopback RTP/UDP."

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
