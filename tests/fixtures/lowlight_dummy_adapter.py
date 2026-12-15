"""Deterministic adapter used only to test the low-light benchmark protocol."""

from pathlib import Path


def load_model(model_path: Path, device: str):
    if device != "cpu":
        raise ValueError("fixture supports CPU only")
    return {"model_size": model_path.stat().st_size}


def load_cases(input_dir: Path, reference_dir: Path | None):
    for sequence, input_path in enumerate(sorted(path for path in input_dir.iterdir() if path.is_file())):
        reference_path = reference_dir / input_path.name if reference_dir else None
        reference = reference_path.read_bytes() if reference_path and reference_path.is_file() else None
        yield {
            "id": input_path.name,
            "input": input_path.read_bytes(),
            "reference": reference,
            "sequence": sequence,
            "timestamp_ns": sequence * 33_333_333,
            "group": "synthetic-clip",
        }


def enhance(model, input_data: bytes) -> bytes:
    return bytes(input_data)


def evaluate(case, output: bytes):
    reference = case.get("reference")
    return {
        "exact_match": 1.0 if reference is not None and output == reference else 0.0,
        "output_bytes": float(len(output)),
    }


def temporal_metrics(records):
    ordered = sorted(records, key=lambda record: record["case"].get("sequence", 0))
    sequences = [record["case"].get("sequence") for record in ordered]
    continuous = all(right == left + 1 for left, right in zip(sequences, sequences[1:]))
    changes = sum(
        previous["output"] != current["output"]
        for previous, current in zip(ordered, ordered[1:])
    )
    pairs = max(len(ordered) - 1, 1)
    return {
        "sequence_continuity": 1.0 if continuous else 0.0,
        "output_change_ratio": float(changes) / pairs,
    }
