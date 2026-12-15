#!/usr/bin/env python3
"""Deterministic RTP/UDP impairment proxy used by CI integration tests.

The proxy forwards real RTP datagrams while injecting bounded loss, duplication,
one-packet reordering and deterministic delay. It writes packet-level counters
when terminated with SIGTERM/SIGINT. It is a test tool, not a production relay.
"""
import argparse
import heapq
import json
import os
import select
import signal
import socket
import time
from pathlib import Path

_STOP = False


def stop_handler(_signum, _frame):
    global _STOP
    _STOP = True


def parse_rtp_header(packet):
    if len(packet) < 12 or packet[0] >> 6 != 2:
        return None
    csrc_count = packet[0] & 0x0F
    header_size = 12 + csrc_count * 4
    if len(packet) < header_size:
        return None
    if packet[0] & 0x10:
        if len(packet) < header_size + 4:
            return None
        extension_words = int.from_bytes(packet[header_size + 2:header_size + 4], "big")
        header_size += 4 + extension_words * 4
        if len(packet) < header_size:
            return None
    if packet[0] & 0x20:
        padding = packet[-1]
        if padding == 0 or padding > len(packet) - header_size:
            return None
    return {
        "sequence": int.from_bytes(packet[2:4], "big"),
        "timestamp": int.from_bytes(packet[4:8], "big"),
        "marker": bool(packet[1] & 0x80),
        "header_size": header_size,
    }


def sequence_delta(sequence, expected):
    """Unsigned 16-bit forward distance, including the RTP sequence wrap."""
    return (sequence - expected) & 0xFFFF


class PacketSequenceMonitor:
    """Observe forwarded RTP order, RFC 3550 jitter, gaps and damaged AUs."""
    def __init__(self):
        self.expected = None
        self.seen = set()
        self.pending_missing = {}
        self.last_timestamp = None
        self.last_transit = None
        self.interarrival_jitter_90k = 0.0
        self.last_marker = True
        self.damaged_timestamps = set()
        self.metrics = {
            "forwarded_datagrams": 0,
            "sequence_gaps": 0,
            "out_of_order_datagrams": 0,
            "recovered_late_datagrams": 0,
            "duplicate_datagrams_observed": 0,
            "timestamp_transitions": 0,
            "access_units": 0,
            "suspected_incomplete_access_units": 0,
            "interarrival_jitter_ms": 0.0,
        }

    def observe(self, header, arrival_time=None):
        seq, timestamp = header["sequence"], header["timestamp"]
        self.metrics["forwarded_datagrams"] += 1
        if arrival_time is not None:
            # RFC 3550 transit time uses arrival time and RTP timestamp in 90 kHz units.
            transit = int(arrival_time * 90000) - timestamp
            if self.last_transit is not None:
                # Keep the transit delta continuous across the 32-bit RTP timestamp wrap.
                delta = abs(transit - self.last_transit) % (1 << 32)
                if delta > (1 << 31):
                    delta = (1 << 32) - delta
                self.interarrival_jitter_90k += (delta - self.interarrival_jitter_90k) / 16.0
            self.last_transit = transit
            self.metrics["interarrival_jitter_ms"] = round(
                self.interarrival_jitter_90k / 90.0, 3
            )
        if seq in self.seen:
            self.metrics["duplicate_datagrams_observed"] += 1
            return
        self.seen.add(seq)
        if self.expected is not None:
            delta = sequence_delta(seq, self.expected)
            if delta and delta < 0x8000:
                if timestamp == self.last_timestamp:
                    damaged = timestamp
                elif not self.last_marker:
                    damaged = self.last_timestamp
                else:
                    damaged = timestamp
                for offset in range(delta):
                    missing_sequence = (self.expected + offset) & 0xFFFF
                    self.pending_missing[missing_sequence] = damaged
                if damaged is not None:
                    self.damaged_timestamps.add(damaged)
                self.expected = (seq + 1) & 0xFFFF
            elif delta >= 0x8000:
                self.metrics["out_of_order_datagrams"] += 1
                recovered_timestamp = self.pending_missing.pop(seq, None)
                if recovered_timestamp is not None:
                    self.metrics["recovered_late_datagrams"] += 1
                    if recovered_timestamp not in self.pending_missing.values():
                        self.damaged_timestamps.discard(recovered_timestamp)
        else:
            self.expected = (seq + 1) & 0xFFFF
        self.metrics["sequence_gaps"] = len(self.pending_missing)

        if self.last_timestamp is not None and timestamp != self.last_timestamp:
            self.metrics["timestamp_transitions"] += 1
            if not self.last_marker:
                self.damaged_timestamps.add(self.last_timestamp)
        self.last_timestamp = timestamp
        if header["marker"]:
            self.metrics["access_units"] += 1
            if timestamp in self.damaged_timestamps:
                self.metrics["suspected_incomplete_access_units"] += 1
                self.damaged_timestamps.discard(timestamp)
        self.last_marker = header["marker"]


def impairment_for(sequence, elapsed, warmup_seconds):
    """Return a reproducible impairment decision for a packet sequence number."""
    if elapsed < warmup_seconds:
        return {"drop": False, "duplicate": False, "reorder": False, "delay_ms": 0}
    return {
        "drop": sequence % 31 == 13,
        "duplicate": sequence % 17 == 5,
        "reorder": sequence % 7 == 3,
        "delay_ms": (sequence % 4) * 1.5,
    }


def run_proxy(args):
    global _STOP
    signal.signal(signal.SIGTERM, stop_handler)
    signal.signal(signal.SIGINT, stop_handler)
    receiver = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    receiver.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    receiver.bind(("127.0.0.1", args.listen_port))
    sender = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    destination = ("127.0.0.1", args.forward_port)
    started = time.monotonic()
    queue = []
    counter = 0
    held = None
    monitor = PacketSequenceMonitor()
    latency_samples_ms = []
    metrics = {
        "profile": "mild-deterministic",
        "listen_port": args.listen_port,
        "forward_port": args.forward_port,
        "warmup_seconds": args.warmup_seconds,
        "received_datagrams": 0,
        "invalid_rtp_datagrams": 0,
        "injected_drops": 0,
        "injected_duplicates": 0,
        "injected_reorder_pairs": 0,
        "jittered_datagrams": 0,
        "forwarded_bytes": 0,
        "forwarded_datagrams_per_second": 0.0,
        "forwarded_mbps": 0.0,
        "incomplete_access_unit_rate_percent": 0.0,
        "proxy_latency_samples": 0,
        "mean_proxy_residence_ms": 0.0,
        "p95_proxy_residence_ms": 0.0,
        "max_proxy_residence_ms": 0.0,
    }

    def schedule(data, header, duplicate=False, received_at=None):
        nonlocal counter
        decision = impairment_for(header["sequence"], time.monotonic() - started,
                                   args.warmup_seconds)
        if received_at is None:
            received_at = time.monotonic()
        delay = decision["delay_ms"] / 1000.0
        if delay:
            metrics["jittered_datagrams"] += 1
        counter += 1
        heapq.heappush(queue, (time.monotonic() + delay, counter, data, received_at))
        if duplicate:
            counter += 1
            heapq.heappush(queue, (time.monotonic() + delay, counter, data, received_at))
            metrics["injected_duplicates"] += 1

    def flush_due(force=False):
        while queue and (force or queue[0][0] <= time.monotonic()):
            _, _, data, received_at = heapq.heappop(queue)
            sender.sendto(data, destination)
            metrics["forwarded_bytes"] += len(data)
            forwarded_at = time.monotonic()
            latency_samples_ms.append(max(0.0, (forwarded_at - received_at) * 1000.0))
            header = parse_rtp_header(data)
            if header:
                monitor.observe(header, forwarded_at)

    try:
        while not _STOP:
            readable, _, _ = select.select([receiver], [], [], 0.002)
            now = time.monotonic()
            if readable:
                packet, _peer = receiver.recvfrom(65535)
                metrics["received_datagrams"] += 1
                header = parse_rtp_header(packet)
                if header is None:
                    metrics["invalid_rtp_datagrams"] += 1
                    continue
                decision = impairment_for(header["sequence"], now - started,
                                           args.warmup_seconds)
                if decision["drop"]:
                    metrics["injected_drops"] += 1
                    continue
                if decision["reorder"] and held is None:
                    held = (packet, header, now)
                    continue
                if held is not None:
                    # Send the current datagram before the held one.
                    schedule(packet, header, decision["duplicate"], received_at=now)
                    schedule(held[0], held[1], received_at=held[2])
                    held = None
                    metrics["injected_reorder_pairs"] += 1
                else:
                    schedule(packet, header, decision["duplicate"], received_at=now)
            if held is not None and now - held[2] >= 0.020:
                schedule(held[0], held[1], received_at=held[2])
                held = None
            flush_due()
    finally:
        if held is not None:
            schedule(held[0], held[1], received_at=held[2])
        flush_due(force=True)
        receiver.close()
        sender.close()
        metrics.update(monitor.metrics)
        if latency_samples_ms:
            ordered_latency = sorted(latency_samples_ms)
            metrics["proxy_latency_samples"] = len(ordered_latency)
            metrics["mean_proxy_residence_ms"] = round(
                sum(ordered_latency) / len(ordered_latency), 3
            )
            p95_index = int(round((len(ordered_latency) - 1) * 0.95))
            metrics["p95_proxy_residence_ms"] = round(ordered_latency[p95_index], 3)
            metrics["max_proxy_residence_ms"] = round(ordered_latency[-1], 3)
        elapsed = max(time.monotonic() - started, 0.001)
        metrics["elapsed_seconds"] = round(elapsed, 3)
        metrics["forwarded_datagrams_per_second"] = round(
            metrics.get("forwarded_datagrams", 0) / elapsed, 2
        )
        metrics["forwarded_mbps"] = round(
            metrics["forwarded_bytes"] * 8 / (elapsed * 1_000_000), 3
        )
        access_units = metrics.get("access_units", 0)
        if access_units:
            metrics["incomplete_access_unit_rate_percent"] = round(
                metrics.get("suspected_incomplete_access_units", 0) * 100.0 / access_units, 2
            )
        output = Path(args.stats_file)
        output.parent.mkdir(parents=True, exist_ok=True)
        temporary = output.with_suffix(output.suffix + ".tmp")
        temporary.write_text(json.dumps(metrics, indent=2) + "\n", encoding="utf-8")
        os.replace(temporary, output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--listen-port", type=int, required=True)
    parser.add_argument("--forward-port", type=int, required=True)
    parser.add_argument("--stats-file", required=True)
    parser.add_argument("--warmup-seconds", type=float, default=2.0)
    args = parser.parse_args()
    if not (1 <= args.listen_port <= 65535 and 1 <= args.forward_port <= 65535):
        parser.error("UDP ports must be between 1 and 65535")
    if args.listen_port == args.forward_port or args.warmup_seconds < 0:
        parser.error("ports must differ and warmup must be non-negative")
    run_proxy(args)


if __name__ == "__main__":
    main()
