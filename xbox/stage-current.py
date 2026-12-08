#!/usr/bin/env python3
"""Assemble a playable folder from the current fork and its pinned data submodule."""
import argparse
import runpy
import subprocess
from pathlib import Path

kit = Path(__file__).resolve().parent
repo = kit.parent
builder = runpy.run_path(str(kit / "build-xbox.py"))
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("destination", type=Path)
parser.add_argument("--xbe", type=Path, default=repo / "build-xbox/xbox/default.xbe")
args = parser.parse_args()
with args.xbe.open("rb") as xbe:
    if xbe.read(4) != b"XBEH":
        parser.error("Expected an Xbox executable")
revision = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD:data"], text=True).strip()
assets = builder["collect_data"](repo / "data", revision, parser)
builder["stage_game"](args.destination.resolve(), args.xbe, assets)
print(f"Staged {len(assets)} game files and default.xbe in {args.destination.resolve()}")
