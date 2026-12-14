#!/usr/bin/env python3
"""End-to-end recording test through the normal fpv-streamer Server lifecycle."""
import os
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path


def main():
    if len(sys.argv) != 2:
        print("usage: test_server_recording.py /path/to/fpv-streamer", file=sys.stderr)
        return 2

    streamer = Path(sys.argv[1]).resolve()
    ffprobe = os.environ.get("FFPROBE", "ffprobe")
    with tempfile.TemporaryDirectory(prefix="wb-server-recording-") as temp:
        root = Path(temp)
        recordings = root / "recordings"
        config = root / "test.conf"
        config.write_text(
            "\n".join(
                [
                    "video.device_path=/dev/wbstreamer-test-no-camera",
                    "video.width=320",
                    "video.height=240",
                    "video.fps=15",
                    "video.bitrate=500000",
                    "video.output_encoder=h264",
                    "video.use_hardware_encoder=false",
                    "detection.motion=false",
                    "detection.object=false",
                    "web.port=0",
                    "recording.enable=true",
                    f"recording.output_directory={recordings}",
                    "recording.format=mpegts",
                    "recording.max_file_size_mb=0",
                    "recording.max_file_duration_sec=0",
                    "recording.queue_max_frames=128",
                    "recording.queue_max_bytes=33554432",
                ]
            )
            + "\n",
            encoding="utf-8",
        )

        log_path = root / "server.log"
        with log_path.open("w", encoding="utf-8") as log:
            process = subprocess.Popen(
                [str(streamer), "--config", str(config)],
                cwd=Path.cwd(),
                stdout=log,
                stderr=subprocess.STDOUT,
            )
            try:
                deadline = time.monotonic() + 15
                while time.monotonic() < deadline:
                    if process.poll() is not None:
                        raise RuntimeError(f"server exited early with status {process.returncode}")
                    if any(recordings.glob("*.ts.partial")):
                        time.sleep(2)
                        break
                    time.sleep(0.1)
                else:
                    raise RuntimeError("recorder did not create an active MPEG-TS segment")

                process.send_signal(signal.SIGTERM)
                process.wait(timeout=20)
            except Exception:
                process.kill()
                process.wait(timeout=10)
                log.flush()
                print(log_path.read_text(encoding="utf-8", errors="replace"), file=sys.stderr)
                raise

        finalized = list(recordings.glob("*.ts"))
        partial = list(recordings.glob("*.ts.partial"))
        if process.returncode != 0:
            print(log_path.read_text(encoding="utf-8", errors="replace"), file=sys.stderr)
            raise RuntimeError(f"server exited with status {process.returncode}")
        if len(finalized) != 1 or partial:
            print(log_path.read_text(encoding="utf-8", errors="replace"), file=sys.stderr)
            raise RuntimeError(
                f"expected one finalized TS file and no partials; found {len(finalized)} final, {len(partial)} partial"
            )
        if finalized[0].stat().st_size == 0:
            raise RuntimeError("finalized recording is empty")

        probe = subprocess.run(
            [
                ffprobe,
                "-v",
                "error",
                "-select_streams",
                "v:0",
                "-count_frames",
                "-show_entries",
                "stream=codec_name,width,height,nb_read_frames",
                "-of",
                "default=noprint_wrappers=1",
                str(finalized[0]),
            ],
            check=False,
            capture_output=True,
            text=True,
            timeout=15,
        )
        if probe.returncode != 0:
            print(probe.stderr, file=sys.stderr)
            raise RuntimeError("ffprobe could not inspect the server recording")
        metadata = probe.stdout
        if "codec_name=h264" not in metadata or "width=320" not in metadata or "height=240" not in metadata:
            raise RuntimeError(f"unexpected recording stream metadata: {metadata!r}")
        frame_count = 0
        for line in metadata.splitlines():
            if line.startswith("nb_read_frames="):
                frame_count = int(line.split("=", 1)[1])
                break
        if frame_count < 1:
            raise RuntimeError(f"FFprobe found no decoded video frames: {metadata!r}")

        # Independently decode the finalized server-produced file, not just
        # its stream headers. This catches truncated or malformed packet data.
        decode = subprocess.run(
            [
                "ffmpeg",
                "-v",
                "error",
                "-i",
                str(finalized[0]),
                "-map",
                "0:v:0",
                "-f",
                "null",
                "-",
            ],
            check=False,
            capture_output=True,
            text=True,
            timeout=20,
        )
        if decode.returncode != 0:
            print(decode.stderr, file=sys.stderr)
            raise RuntimeError("FFmpeg could not independently decode the server recording")
        print(
            f"PASS server recording lifecycle: {finalized[0].stat().st_size} bytes; "
            f"{frame_count} frames; independent FFmpeg decode passed; {metadata.strip()}"
        )
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as error:
        print(f"FAIL server recording lifecycle: {error}", file=sys.stderr)
        raise SystemExit(1)
