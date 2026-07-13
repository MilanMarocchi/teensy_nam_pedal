#!/usr/bin/env python3

import importlib.util
import math
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("a2lite_extract", ROOT / "tools" / "a2lite_extract.py")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


def compatible_model():
    layer = {
        "input_size": 1,
        "condition_size": 1,
        "channels": 3,
        "bottleneck": 3,
        "kernel_sizes": MODULE.EXPECTED_KERNELS,
        "dilations": MODULE.EXPECTED_DILATIONS,
        "head": {"out_channels": 1, "kernel_size": 16, "bias": True},
        "activation": [{"type": "LeakyReLU", "negative_slope": 0.01}] * 23,
        "gating_mode": ["none"] * 23,
    }
    return {"architecture": "WaveNet", "version": "0.7.0", "config": {"layers": [layer]},
            "weights": [0.0] * MODULE.WEIGHT_COUNT}


class ExtractTest(unittest.TestCase):
    def test_accepts_exact_lite_topology(self):
        self.assertEqual(len(MODULE.validate_topology(compatible_model())), MODULE.WEIGHT_COUNT)

    def test_selects_lite_submodel(self):
        document = {"architecture": "SlimmableContainer", "config": {"submodels": [
            {"max_value": 0.5, "model": compatible_model()},
            {"max_value": 1.0, "model": {"weights": [0.0] * 12146}},
        ]}}
        model, tier = MODULE.find_lite_model(document)
        self.assertEqual(tier, 0.5)
        self.assertEqual(len(model["weights"]), MODULE.WEIGHT_COUNT)

    def test_rejects_invalid_weights_and_topology(self):
        model = compatible_model()
        model["weights"][10] = math.nan
        with self.assertRaises(MODULE.ModelError):
            MODULE.validate_topology(model)
        model = compatible_model()
        model["config"]["layers"][0]["channels"] = 4
        with self.assertRaises(MODULE.ModelError):
            MODULE.validate_topology(model)


if __name__ == "__main__":
    unittest.main()
