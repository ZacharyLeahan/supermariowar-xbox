"""Stage the tracked game data and executable for the Xbox filesystem."""

import re
import shutil
import subprocess
import tempfile
from pathlib import Path


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args])


def revision(repo, ref="HEAD"):
    return git(repo, "rev-parse", "--verify", ref).decode().strip()


def collect_data(data, expected_data, parser):
    if not (data / ".git").exists() or revision(data) != expected_data:
        parser.error("The data submodule must be initialized at the locked commit " + expected_data)
    if git(data, "status", "--porcelain"):
        parser.error("The data checkout must be clean; the script does not change it.")
    assets, seen = [], set()
    for name in git(data, "ls-files", "-z").decode().split("\0"):
        if not name:
            continue
        rel = Path(name)
        if any(part.startswith(".") for part in rel.parts):
            continue
        if rel.parts[0] == "worlds" and (rel.parts[1:2] == ("Contest",) or rel.name.startswith("Contest_")):
            continue
        source = data / rel
        if rel.is_absolute() or source.is_symlink() or not source.is_file() or not source.resolve().is_relative_to(data.resolve()):
            parser.error("Missing or unsupported asset: " + name)
        if (any(not p.isascii() or len(p) > 42 or re.search(r'[\\/:*?"<>|\x00-\x1f]', p) for p in rel.parts)
                or len("E:/Games/SuperMarioWar/data/" + name) >= 260 or name.lower() in seen):
            parser.error("FATX-incompatible asset path: " + name)
        seen.add(name.lower())
        assets.append((source, rel))
    if not assets:
        parser.error("No tracked runtime data found.")
    return assets


def stage_game(destination, xbe, assets):
    if destination.exists():
        raise RuntimeError("Output already exists; move or remove it first: " + str(destination))
    destination.parent.mkdir(parents=True, exist_ok=True)
    pending = Path(tempfile.mkdtemp(prefix=destination.name + ".staging-", dir=destination.parent))
    try:
        for source, rel in assets:
            target = pending / "data" / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, target)
        shutil.copyfile(xbe, pending / "default.xbe")
        pending.rename(destination)
    except Exception:
        shutil.rmtree(pending, ignore_errors=True)
        raise
