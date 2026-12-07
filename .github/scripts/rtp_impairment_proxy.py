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
    """Observe forwarded RTP order and identify gaps, duplicates and damaged AUs."""
    def __init__(self):
        self.expected = None
        self.seen = set()
        self.pending_missing = {}
        self.last_timestamp = None
        self.last_marker = True
        self.damaged_timestamps = set()
        self.metrics = {
            "forwarded_datagrams": 0,
            "sequence_gaps": 0,
            "out_of_order_datagrams": 0,
            "duplicate_datagrams_observed": 0,
            "timestamp_transitions": 0,
            "access_units": 0,
            "suspected_incomplete_access_units": 0,
        }

    def observe(self, header):
        seq, timestamp = header["sequence"], header["timestamp"]
        self.metrics["forwarded_datagrams"] += 1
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
                if recovered_timestamp is not None and recovered_timestamp not in self.pending_missing.values():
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
    }

    def schedule(data, header, duplicate=False):
        nonlocal counter
        decision = impairment_for(header["sequence"], time.monotonic() - started,
                                   args.warmup_seconds)
        delay = decision["delay_ms"] / 1000.0
        if delay:
            metrics["jittered_datagrams"] += 1
        counter += 1
        heapq.heappush(queue, (time.monotonic() + delay, counter, data))
        if duplicate:
            counter += 1
            heapq.heappush(queue, (time.monotonic() + delay, counter, data))
            metrics["injected_duplicates"] += 1

    def flush_due(force=False):
        while queue and (force or queue[0][0] <= time.monotonic()):
            _, _, data = heapq.heappop(queue)
            sender.sendto(data, destination)
            header = parse_rtp_header(data)
            if header:
                monitor.observe(header)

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
                    schedule(packet, header, decision["duplicate"])
                    schedule(held[0], held[1])
                    held = None
                    metrics["injected_reorder_pairs"] += 1
                else:
                    schedule(packet, header, decision["duplicate"])
            if held is not None and now - held[2] >= 0.020:
                schedule(held[0], held[1])
                held = None
            flush_due()
    finally:
        if held is not None:
            schedule(held[0], held[1])
        flush_due(force=True)
        receiver.close()
        sender.close()
        metrics.update(monitor.metrics)
        metrics["elapsed_seconds"] = round(time.monotonic() - started, 3)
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
