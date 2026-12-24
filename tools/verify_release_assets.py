#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Blohan-Project
"""Verify local copies of archived VolgaVK release assets without downloading or executing them."""
import argparse
import hashlib
import json
import sys
import zipfile
from pathlib import Path

def sha256(path: Path) -> str:
    with path.open("rb") as f:
        h = hashlib.sha256()
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
        return h.hexdigest()

def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("directory", type=Path, help="directory containing original release files")
    ap.add_argument("--manifest", type=Path, default=Path(__file__).resolve().parents[1] / "manifests" / "release-provenance.json")
    ap.add_argument("--all", action="store_true", help="require all listed release assets")
    ap.add_argument("--crc", action="store_true", help="also check outer ZIP/APK CRC (no extraction)")
    args = ap.parse_args()
    manifest = json.loads(args.manifest.read_text(encoding="utf-8"))
    verified = missing = errors = 0
    for asset in manifest["assets"]:
        name = asset["name"]
        # Manifest entry must be one literal filename, not an arbitrary path.
        if Path(name).name != name or name in {".", ".."} or "/" in name or chr(92) in name:
            print(f"ERROR invalid asset name: {name!r}")
            errors += 1
            continue
        path = args.directory / name
        if not path.exists():
            missing += 1
            if args.all:
                print(f"MISSING {name}")
            continue
        try:
            if not path.is_file() or path.stat().st_size != asset["size"]:
                raise ValueError("size mismatch")
            if "sha256:" + sha256(path) != asset["digest"]:
                raise ValueError("SHA-256 mismatch")
            with zipfile.ZipFile(path) as archive:
                if args.crc and archive.testzip() is not None:
                    raise ValueError("ZIP CRC mismatch")
            verified += 1
            print(f"OK {asset['tag']} {name}")
        except (OSError, ValueError, zipfile.BadZipFile, RuntimeError) as e:
            print(f"ERROR {name}: {type(e).__name__}: {e}")
            errors += 1
    print(f"Verified {verified}; missing {missing}; errors {errors}")
    print("Hash/CRC checks are not proof of device compatibility or redistribution permission.")
    return int(bool(errors or (args.all and missing) or not verified))

if __name__ == "__main__":
    sys.exit(main())
