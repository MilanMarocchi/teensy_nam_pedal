#!/usr/bin/env python3
"""Validate an A2 container and extract its firmware-compatible A2-Lite weights."""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import re
import struct
import sys
from pathlib import Path
from typing import Any

WEIGHT_COUNT = 1871
EXPECTED_KERNELS = [6] * 14 + [15, 15] + [6] * 7
EXPECTED_DILATIONS = [1, 3, 7, 17, 41, 101, 239, 1, 3, 7, 17, 41, 101, 239, 1, 13,
                      1, 3, 7, 17, 41, 101, 239]


class ModelError(ValueError):
    pass


def find_lite_model(document: dict[str, Any]) -> tuple[dict[str, Any], float | None]:
    if document.get("architecture") == "WaveNet":
        return document, None
    if document.get("architecture") != "SlimmableContainer":
        raise ModelError(f"unsupported outer architecture: {document.get('architecture', 'missing')}")
    submodels = document.get("config", {}).get("submodels", [])
    candidates = [(item.get("model", {}), item.get("max_value")) for item in submodels
                  if len(item.get("model", {}).get("weights", [])) == WEIGHT_COUNT]
    if len(candidates) != 1:
        raise ModelError(f"expected one {WEIGHT_COUNT}-weight A2-Lite submodel, found {len(candidates)}")
    return candidates[0]


def validate_topology(model: dict[str, Any]) -> list[float]:
    if model.get("architecture") != "WaveNet":
        raise ModelError("A2-Lite submodel is not a WaveNet")
    weights = model.get("weights")
    if not isinstance(weights, list) or len(weights) != WEIGHT_COUNT:
        raise ModelError(f"expected {WEIGHT_COUNT} weights")
    if any(not isinstance(value, (int, float)) or not math.isfinite(value) for value in weights):
        raise ModelError("weights contain non-finite or non-numeric values")

    config = model.get("config", {})
    layers = config.get("layers", [])
    if len(layers) != 1:
        raise ModelError("expected exactly one A2-Lite layer array")
    layer = layers[0]
    required = {
        "input_size": 1,
        "condition_size": 1,
        "channels": 3,
        "bottleneck": 3,
        "kernel_sizes": EXPECTED_KERNELS,
        "dilations": EXPECTED_DILATIONS,
    }
    for key, expected in required.items():
        if layer.get(key) != expected:
            raise ModelError(f"incompatible A2-Lite topology field: {key}")
    head = layer.get("head", {})
    if head != {"out_channels": 1, "kernel_size": 16, "bias": True}:
        raise ModelError("incompatible convolution head")
    activations = layer.get("activation", [])
    if len(activations) != 23 or any(item.get("type") != "LeakyReLU" or
                                     item.get("negative_slope") != 0.01 for item in activations):
        raise ModelError("incompatible activation layout")
    if any(str(mode).lower() != "none" for mode in layer.get("gating_mode", [])):
        raise ModelError("gated A2 models are not supported by this firmware engine")
    return [float(value) for value in weights]


def safe_stem(path: Path) -> str:
    value = re.sub(r"[^a-z0-9]+", "_", path.stem.lower()).strip("_")
    return value[:48] or "model"


def extract(source: Path, output: Path) -> dict[str, Any]:
    raw = source.read_bytes()
    try:
        document = json.loads(raw)
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise ModelError(f"invalid NAM JSON: {error}") from error
    model, tier = find_lite_model(document)
    weights = validate_topology(model)
    output.parent.mkdir(parents=True, exist_ok=True)
    payload = struct.pack(f"<{len(weights)}f", *weights)
    output.write_bytes(payload)
    metadata = model.get("metadata", {})
    return {
        "source": source.name,
        "source_sha256": hashlib.sha256(raw).hexdigest(),
        "output": output.name,
        "output_sha256": hashlib.sha256(payload).hexdigest(),
        "bytes": len(payload),
        "weights": len(weights),
        "tier_max_value": tier,
        "model_version": model.get("version"),
        "metadata": metadata,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("model", type=Path, help="A2 .nam file downloaded from its authorized source")
    parser.add_argument("-o", "--output", type=Path, help="output .a2n path")
    parser.add_argument("--manifest", type=Path, help="write provenance and checksums as JSON")
    parser.add_argument("--check", action="store_true", help="validate without writing weights")
    args = parser.parse_args()

    output = args.output or Path("models") / f"{safe_stem(args.model)}.a2n"
    try:
        if args.check:
            document = json.loads(args.model.read_text(encoding="utf-8"))
            model, tier = find_lite_model(document)
            weights = validate_topology(model)
            print(f"compatible: weights={len(weights)} tier_max_value={tier}")
            return 0
        manifest = extract(args.model, output)
    except (OSError, ModelError, json.JSONDecodeError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1

    if args.manifest:
        args.manifest.parent.mkdir(parents=True, exist_ok=True)
        args.manifest.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"wrote {output} ({manifest['bytes']} bytes, sha256={manifest['output_sha256']})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
