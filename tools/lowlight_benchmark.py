#!/usr/bin/env python3
"""CPU-only benchmark runner for externally supplied low-light model adapters.

The core runner intentionally uses only the Python standard library. Image
loading, inference and image-quality/temporal metrics live in an external
adapter so no model framework, checkpoint or dataset is bundled here.
"""

from __future__ import annotations

import argparse
import csv
import importlib.util
import json
import math
import os
import platform
import resource
import statistics
import sys
import time
from pathlib import Path
from typing import Any


def _load_adapter(adapter_path: Path):
    spec = importlib.util.spec_from_file_location("lowlight_benchmark_adapter", adapter_path)
    if spec is None or spec.loader is None:
        raise ValueError(f"Cannot load adapter: {adapter_path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    for name in ("load_model", "load_cases", "enhance"):
        if not callable(getattr(module, name, None)):
            raise ValueError(f"Adapter must define callable {name}()")
    return module


def _model_size_bytes(model_path: Path) -> int:
    if model_path.is_file():
        return model_path.stat().st_size
    return sum(path.stat().st_size for path in model_path.rglob("*") if path.is_file())


def _cpu_seconds() -> float:
    usage = resource.getrusage(resource.RUSAGE_SELF)
    return usage.ru_utime + usage.ru_stime


def _peak_rss_bytes() -> int:
    # Linux reports KiB; macOS reports bytes. CI and supported deployment hosts
    # are Linux, but keep the conversion explicit for local development.
    value = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
    return int(value if sys.platform == "darwin" else value * 1024)


def _percentile(values: list[float], percentile: float) -> float:
    if not values:
        return 0.0
    ordered = sorted(values)
    index = int(round((len(ordered) - 1) * percentile))
    return ordered[index]


def _numeric_metrics(value: Any, source: str) -> dict[str, float]:
    if value is None:
        return {}
    if not isinstance(value, dict):
        raise ValueError(f"{source} must return a dictionary of numeric metrics")
    result = {}
    for key, metric in value.items():
        if isinstance(metric, bool) or not isinstance(metric, (int, float)):
            raise ValueError(f"{source} metric {key!r} is not numeric")
        number = float(metric)
        if not math.isfinite(number):
            raise ValueError(f"{source} metric {key!r} must be finite")
        result[str(key)] = number
    return result


def _aggregate_metrics(rows: list[dict[str, float]]) -> dict[str, dict[str, float]]:
    keys = sorted({key for row in rows for key in row})
    aggregated = {}
    for key in keys:
        values = [row[key] for row in rows if key in row]
        aggregated[key] = {
            "count": len(values),
            "mean": round(statistics.fmean(values), 6),
            "min": round(min(values), 6),
            "max": round(max(values), 6),
        }
    return aggregated


def run_benchmark(
    adapter_path: Path,
    model_path: Path,
    input_dir: Path,
    output_dir: Path,
    reference_dir: Path | None = None,
    warmup: int = 3,
    limit: int | None = None,
) -> dict[str, Any]:
    """Run an adapter on CPU and write JSON/CSV results."""
    adapter_path = adapter_path.resolve()
    model_path = model_path.resolve()
    input_dir = input_dir.resolve()
    output_dir = output_dir.resolve()
    if not adapter_path.is_file():
        raise ValueError(f"Adapter file does not exist: {adapter_path}")
    if not model_path.exists():
        raise ValueError(f"Model path does not exist: {model_path}")
    if not input_dir.is_dir():
        raise ValueError(f"Input directory does not exist: {input_dir}")
    if warmup < 0:
        raise ValueError("warmup must be non-negative")
    if limit is not None and limit <= 0:
        raise ValueError("limit must be positive when supplied")

    adapter = _load_adapter(adapter_path)
    load_start = time.perf_counter()
    model = adapter.load_model(model_path, device="cpu")
    model_load_seconds = time.perf_counter() - load_start

    cases = list(adapter.load_cases(input_dir, reference_dir))
    if limit is not None:
        cases = cases[:limit]
    if not cases:
        raise ValueError("Adapter returned no benchmark cases")

    for index, case in enumerate(cases):
        if not isinstance(case, dict) or "input" not in case:
            raise ValueError(f"Case {index} must be a dictionary containing 'input'")
        case.setdefault("id", str(index))
    for _ in range(warmup):
        adapter.enhance(model, cases[0]["input"])

    cpu_start = _cpu_seconds()
    run_start = time.perf_counter()
    latency_samples_ms = []
    records = []
    quality_rows = []

    for case in cases:
        start = time.perf_counter()
        output = adapter.enhance(model, case["input"])
        latency_ms = (time.perf_counter() - start) * 1000.0
        latency_samples_ms.append(latency_ms)

        evaluate = getattr(adapter, "evaluate", None)
        case_metrics = _numeric_metrics(evaluate(case, output), "evaluate") if callable(evaluate) else {}
        quality_rows.append(case_metrics)
        records.append({
            "case": case,
            "output": output,
            "latency_ms": latency_ms,
            "metrics": case_metrics,
        })

    run_seconds = time.perf_counter() - run_start
    cpu_seconds = _cpu_seconds() - cpu_start
    temporal_fn = getattr(adapter, "temporal_metrics", None)
    temporal_metrics = (
        _numeric_metrics(temporal_fn(records), "temporal_metrics")
        if callable(temporal_fn) else {}
    )

    total_inference_seconds = sum(latency_samples_ms) / 1000.0
    result = {
        "schema_version": 1,
        "environment": {
            "python": sys.version.split()[0],
            "platform": platform.platform(),
            "machine": platform.machine(),
            "logical_cpu_count": os.cpu_count(),
            "device": "cpu",
        },
        "model": {
            "path": str(model_path),
            "size_bytes": _model_size_bytes(model_path),
            "load_seconds": round(model_load_seconds, 6),
        },
        "run": {
            "input_count": len(cases),
            "warmup_count": warmup,
            "elapsed_seconds": round(run_seconds, 6),
            "cpu_seconds": round(cpu_seconds, 6),
            "peak_rss_bytes": _peak_rss_bytes(),
            "throughput_fps": round(len(cases) / total_inference_seconds, 6)
            if total_inference_seconds > 0 else 0.0,
        },
        "latency_ms": {
            "mean": round(statistics.fmean(latency_samples_ms), 6),
            "p50": round(_percentile(latency_samples_ms, 0.50), 6),
            "p95": round(_percentile(latency_samples_ms, 0.95), 6),
            "p99": round(_percentile(latency_samples_ms, 0.99), 6),
            "max": round(max(latency_samples_ms), 6),
        },
        "quality_metrics": _aggregate_metrics(quality_rows),
        "temporal_metrics": temporal_metrics,
        "cases": [
            {
                "id": str(record["case"]["id"]),
                "sequence": record["case"].get("sequence"),
                "timestamp_ns": record["case"].get("timestamp_ns"),
                "group": record["case"].get("group"),
                "latency_ms": round(record["latency_ms"], 6),
                "metrics": record["metrics"],
            }
            for record in records
        ],
    }

    output_dir.mkdir(parents=True, exist_ok=True)
    (output_dir / "results.json").write_text(
        json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )
    metric_keys = sorted({key for row in quality_rows for key in row})
    with (output_dir / "results.csv").open("w", newline="", encoding="utf-8") as handle:
        fieldnames = ["id", "sequence", "timestamp_ns", "group", "latency_ms", *metric_keys]
        writer = csv.DictWriter(handle, fieldnames=fieldnames)
        writer.writeheader()
        for record in records:
            case = record["case"]
            row = {
                "id": str(case["id"]),
                "sequence": case.get("sequence"),
                "timestamp_ns": case.get("timestamp_ns"),
                "group": case.get("group"),
                "latency_ms": round(record["latency_ms"], 6),
            }
            row.update(record["metrics"])
            writer.writerow(row)
    return result


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--adapter", type=Path, required=True, help="external Python adapter file")
    parser.add_argument("--model", type=Path, required=True, help="user-supplied model/checkpoint path")
    parser.add_argument("--inputs", type=Path, required=True, help="input image or clip directory")
    parser.add_argument("--references", type=Path, help="optional reference directory")
    parser.add_argument("--output", type=Path, required=True, help="directory for results.json/results.csv")
    parser.add_argument("--device", choices=["cpu"], default="cpu", help="CPU-only; other devices are intentionally unsupported")
    parser.add_argument("--warmup", type=int, default=3)
    parser.add_argument("--limit", type=int, help="optional maximum number of cases")
    args = parser.parse_args(argv)
    try:
        result = run_benchmark(
            adapter_path=args.adapter,
            model_path=args.model,
            input_dir=args.inputs,
            output_dir=args.output,
            reference_dir=args.references,
            warmup=args.warmup,
            limit=args.limit,
        )
    except (OSError, ValueError, RuntimeError) as exc:
        print(f"benchmark error: {exc}", file=sys.stderr)
        return 2
    print(json.dumps({
        "input_count": result["run"]["input_count"],
        "throughput_fps": result["run"]["throughput_fps"],
        "latency_ms": result["latency_ms"],
        "peak_rss_bytes": result["run"]["peak_rss_bytes"],
        "results": str(args.output / "results.json"),
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
