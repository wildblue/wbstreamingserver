#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
LOG_DIR="${FPV_TEST_LOG_DIR:-${RUNNER_TEMP:-/tmp}/fpv-rtp-impairment}"
mkdir -p "$LOG_DIR"
CONFIG_FILE="$LOG_DIR/stream-test.conf"
SDP_FILE="$LOG_DIR/receiver.sdp"
SERVER_LOG="$LOG_DIR/server.log"
RECEIVER_LOG="$LOG_DIR/receiver.log"
PROXY_LOG="$LOG_DIR/proxy.log"
STATS_FILE="$LOG_DIR/proxy-stats.json"
RECEIVER_PORT="${1:-15603}"
PROXY_PORT="${2:-15602}"
SERVER_PID=""
PROXY_PID=""
RECEIVER_PID=""

cleanup() {
  if [[ -n "$SERVER_PID" ]] && kill -0 "$SERVER_PID" 2>/dev/null; then
    kill -TERM "$SERVER_PID" 2>/dev/null || true
    wait "$SERVER_PID" 2>/dev/null || true
  fi
  if [[ -n "$PROXY_PID" ]] && kill -0 "$PROXY_PID" 2>/dev/null; then
    kill -TERM "$PROXY_PID" 2>/dev/null || true
    wait "$PROXY_PID" 2>/dev/null || true
  fi
  if [[ -n "$RECEIVER_PID" ]] && kill -0 "$RECEIVER_PID" 2>/dev/null; then
    kill -TERM "$RECEIVER_PID" 2>/dev/null || true
    wait "$RECEIVER_PID" 2>/dev/null || true
  fi
}
trap cleanup EXIT

cat > "$CONFIG_FILE" <<EOF
video.device_path=/dev/wb-fpv-ci-no-camera
video.width=640
video.height=480
video.fps=15
video.bitrate=700000
video.output_encoder=h264
video.use_hardware_encoder=false
video.enable_region_compression=false
stream.protocol=rtp
stream.target_address=127.0.0.1
stream.port=$PROXY_PORT
web.port=0
EOF

cat > "$SDP_FILE" <<EOF
v=0
o=- 0 0 IN IP4 127.0.0.1
s=FPV RTP impairment test
c=IN IP4 127.0.0.1
t=0 0
m=video $RECEIVER_PORT RTP/AVP 96
a=rtpmap:96 H264/90000
a=fmtp:96 packetization-mode=1
EOF

echo "Starting deterministic RTP impairment proxy $PROXY_PORT -> $RECEIVER_PORT"
python3 "$ROOT_DIR/.github/scripts/rtp_impairment_proxy.py" \
  --listen-port "$PROXY_PORT" --forward-port "$RECEIVER_PORT" \
  --warmup-seconds 2 --stats-file "$STATS_FILE" >"$PROXY_LOG" 2>&1 &
PROXY_PID=$!
sleep 0.2

echo "Starting FFmpeg receiver for an 8-second impaired RTP stream"
timeout 15s ffmpeg -nostdin -hide_banner -loglevel warning \
  -protocol_whitelist file,udp,rtp -i "$SDP_FILE" -t 8 -f null - \
  >"$RECEIVER_LOG" 2>&1 &
RECEIVER_PID=$!
sleep 0.5

echo "Starting fpv-streamer against the impairment proxy"
"$ROOT_DIR/build/fpv-streamer" --config "$CONFIG_FILE" >"$SERVER_LOG" 2>&1 &
SERVER_PID=$!

set +e
wait "$RECEIVER_PID"
receiver_status=$?
set -e
RECEIVER_PID=""
if [[ "$receiver_status" -ne 0 ]]; then
  echo "FFmpeg failed to receive/decode the impaired RTP stream (status $receiver_status)" >&2
  cat "$SERVER_LOG" >&2
  cat "$PROXY_LOG" >&2
  cat "$RECEIVER_LOG" >&2
  exit 1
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

kill -TERM "$PROXY_PID" 2>/dev/null || true
wait "$PROXY_PID"
PROXY_PID=""

python3 - "$STATS_FILE" <<'PY'
import json
import sys
from pathlib import Path

stats = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
required = (
    "injected_drops",
    "injected_duplicates",
    "injected_reorder_pairs",
    "recovered_late_datagrams",
    "jittered_datagrams",
    "sequence_gaps",
    "proxy_latency_samples",
    "forwarded_bytes",
)
print("RTP impairment metrics:")
for key in ("received_datagrams", "forwarded_datagrams", *required,
            "out_of_order_datagrams", "recovered_late_datagrams", "duplicate_datagrams_observed",
            "access_units", "suspected_incomplete_access_units",
            "interarrival_jitter_ms", "mean_proxy_residence_ms",
            "p95_proxy_residence_ms", "max_proxy_residence_ms",
            "forwarded_datagrams_per_second", "forwarded_mbps",
            "incomplete_access_unit_rate_percent"):
    print(f"  {key}: {stats.get(key, 0)}")
missing = [key for key in required if stats.get(key, 0) <= 0]
if stats.get("forwarded_datagrams", 0) < 20:
    missing.append("forwarded_datagrams (<20)")
if stats.get("proxy_latency_samples", 0) != stats.get("forwarded_datagrams", 0):
    missing.append("proxy_latency_samples does not match forwarded_datagrams")
if stats.get("forwarded_datagrams_per_second", 0) <= 0:
    missing.append("forwarded_datagrams_per_second (<=0)")
if missing:
    raise SystemExit("Impairment profile was not exercised: " + ", ".join(missing))
PY

echo "PASS: FFmpeg completed an 8-second H.264 RTP session through deterministic loss, duplication, reordering and jitter."
echo "PASS: server and impairment proxy shut down cleanly."
