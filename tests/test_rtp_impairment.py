#!/usr/bin/env python3
"""Unit tests for deterministic RTP impairment and packet-sequence accounting."""
import importlib.util
import pathlib
import unittest

SCRIPT = pathlib.Path(__file__).resolve().parents[1] / ".github" / "scripts" / "rtp_impairment_proxy.py"
SPEC = importlib.util.spec_from_file_location("rtp_impairment_proxy", SCRIPT)
PROXY = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(PROXY)


def packet(sequence, timestamp=9000, marker=False):
    data = bytearray(13)
    data[0] = 0x80
    data[1] = 96 | (0x80 if marker else 0)
    data[2:4] = sequence.to_bytes(2, "big")
    data[4:8] = timestamp.to_bytes(4, "big")
    data[12] = 0x65
    return bytes(data)


class RtpImpairmentTests(unittest.TestCase):
    def test_rtp_header_parser_and_rejects_truncation(self):
        parsed = PROXY.parse_rtp_header(packet(65535, marker=True))
        self.assertEqual(parsed["sequence"], 65535)
        self.assertEqual(parsed["timestamp"], 9000)
        self.assertTrue(parsed["marker"])
        self.assertIsNone(PROXY.parse_rtp_header(b"\x80\x60"))
        self.assertIsNone(PROXY.parse_rtp_header(b"\x40" + bytes(20)))

    def test_sequence_wrap_is_contiguous(self):
        self.assertEqual(PROXY.sequence_delta(0, 65535), 1)
        self.assertEqual(PROXY.sequence_delta(1, 0), 1)
        monitor = PROXY.PacketSequenceMonitor()
        monitor.observe({"sequence": 65535, "timestamp": 1, "marker": False})
        monitor.observe({"sequence": 0, "timestamp": 1, "marker": True})
        self.assertEqual(monitor.metrics["sequence_gaps"], 0)
        self.assertEqual(monitor.metrics["access_units"], 1)

    def test_loss_duplicate_and_reordering_are_counted(self):
        monitor = PROXY.PacketSequenceMonitor()
        for seq in (10, 12, 12, 11, 14):
            monitor.observe({"sequence": seq, "timestamp": 100, "marker": seq == 14})
        self.assertEqual(monitor.metrics["sequence_gaps"], 1)
        self.assertEqual(monitor.metrics["duplicate_datagrams_observed"], 1)
        self.assertEqual(monitor.metrics["out_of_order_datagrams"], 1)
        self.assertEqual(monitor.metrics["recovered_late_datagrams"], 1)
        self.assertEqual(monitor.metrics["suspected_incomplete_access_units"], 1)

    def test_rfc3550_interarrival_jitter_and_timestamp_wrap(self):
        monitor = PROXY.PacketSequenceMonitor()
        monitor.observe({"sequence": 1, "timestamp": 0, "marker": False}, arrival_time=0.0)
        monitor.observe({"sequence": 2, "timestamp": 9000, "marker": False}, arrival_time=0.11)
        monitor.observe({"sequence": 3, "timestamp": 18000, "marker": True}, arrival_time=0.23)
        self.assertAlmostEqual(monitor.metrics["interarrival_jitter_ms"], 1.836, places=2)

        wrapped = PROXY.PacketSequenceMonitor()
        wrapped.observe(
            {"sequence": 65535, "timestamp": 0xFFFFFFF0, "marker": False},
            arrival_time=1.0,
        )
        wrapped.observe(
            {"sequence": 0, "timestamp": 0x00000010, "marker": True},
            arrival_time=1.0004,
        )
        self.assertAlmostEqual(wrapped.metrics["interarrival_jitter_ms"], 0.003, places=3)

    def test_deterministic_profile_warmup_and_impairments(self):
        warmup = PROXY.impairment_for(13, 1.0, 2.0)
        self.assertFalse(any((warmup["drop"], warmup["duplicate"], warmup["reorder"])))
        decisions = [PROXY.impairment_for(seq, 3.0, 2.0) for seq in range(1, 100)]
        self.assertTrue(any(x["drop"] for x in decisions))
        self.assertTrue(any(x["duplicate"] for x in decisions))
        self.assertTrue(any(x["reorder"] for x in decisions))
        self.assertTrue(any(x["delay_ms"] > 0 for x in decisions))

    def test_timestamp_progression_and_incomplete_access_unit(self):
        monitor = PROXY.PacketSequenceMonitor()
        monitor.observe({"sequence": 20, "timestamp": 9000, "marker": False})
        monitor.observe({"sequence": 22, "timestamp": 9000, "marker": True})
        monitor.observe({"sequence": 23, "timestamp": 12000, "marker": True})
        self.assertEqual(monitor.metrics["timestamp_transitions"], 1)
        self.assertEqual(monitor.metrics["suspected_incomplete_access_units"], 1)
        self.assertEqual(monitor.metrics["access_units"], 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
