#!/usr/bin/env python3
"""Unit tests for the pluggable CPU low-light benchmark harness."""

import importlib.util
import json
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
HARNESS_PATH = ROOT / "tools" / "lowlight_benchmark.py"
ADAPTER_PATH = ROOT / "tests" / "fixtures" / "lowlight_dummy_adapter.py"

spec = importlib.util.spec_from_file_location("lowlight_benchmark", HARNESS_PATH)
BENCHMARK = importlib.util.module_from_spec(spec)
spec.loader.exec_module(BENCHMARK)


class LowLightBenchmarkTests(unittest.TestCase):
    def test_cpu_benchmark_writes_latency_quality_and_temporal_metrics(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            inputs = root / "inputs"
            references = root / "references"
            output = root / "results"
            inputs.mkdir()
            references.mkdir()
            model = root / "dummy-model.bin"
            model.write_bytes(b"fixture-model-weights")

            for name, payload in (
                ("frame-0001.bin", b"frame-one"),
                ("frame-0002.bin", b"frame-two"),
                ("frame-0003.bin", b"frame-three"),
            ):
                (inputs / name).write_bytes(payload)
                (references / name).write_bytes(payload)

            result = BENCHMARK.run_benchmark(
                adapter_path=ADAPTER_PATH,
                model_path=model,
                input_dir=inputs,
                output_dir=output,
                reference_dir=references,
                warmup=1,
            )

            self.assertEqual(result["environment"]["device"], "cpu")
            self.assertEqual(result["run"]["input_count"], 3)
            self.assertEqual(result["model"]["size_bytes"], len(b"fixture-model-weights"))
            self.assertGreater(result["run"]["throughput_fps"], 0)
            self.assertGreater(result["run"]["peak_rss_bytes"], 0)
            self.assertGreaterEqual(result["latency_ms"]["p99"], result["latency_ms"]["p50"])
            self.assertEqual(result["quality_metrics"]["exact_match"]["mean"], 1.0)
            self.assertEqual(result["temporal_metrics"]["sequence_continuity"], 1.0)
            self.assertTrue((output / "results.json").is_file())
            self.assertTrue((output / "results.csv").is_file())
            saved = json.loads((output / "results.json").read_text(encoding="utf-8"))
            self.assertEqual(saved["run"]["input_count"], 3)

    def test_empty_adapter_case_list_is_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            inputs = root / "inputs"
            inputs.mkdir()
            model = root / "model.bin"
            model.write_bytes(b"x")
            with self.assertRaisesRegex(ValueError, "no benchmark cases"):
                BENCHMARK.run_benchmark(
                    adapter_path=ADAPTER_PATH,
                    model_path=model,
                    input_dir=inputs,
                    output_dir=root / "results",
                    warmup=0,
                )


if __name__ == "__main__":
    unittest.main()
