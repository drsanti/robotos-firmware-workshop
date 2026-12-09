#!/usr/bin/env python3
"""Cross-platform preview firmware flasher for ROBOTOS Firmware Workshop.

Validates preview-firmware/<version>/<board>/manifest.json and SHA-256 digests
before invoking esptool. Preserves NVS by default (only flashes bootloader,
partition table, and application partitions).
"""

from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import subprocess
import sys
from typing import Any

REPO_ROOT = pathlib.Path(__file__).resolve().parent.parent
DEFAULT_VERSION = "v0.4.1-rc1"


def list_serial_ports() -> list[tuple[str, str]]:
    try:
        from serial.tools import list_ports  # type: ignore

        return [(p.device, p.description or "") for p in sorted(list_ports.comports(), key=lambda x: x.device)]
    except Exception:
        return []


def sha256_file(path: pathlib.Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def verify_manifest(board_dir: pathlib.Path) -> dict[str, Any]:
    manifest_path = board_dir / "manifest.json"
    if not manifest_path.is_file():
        raise FileNotFoundError(f"Missing manifest: {manifest_path}")
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if manifest.get("target") != "esp32s3":
        raise ValueError(f"Unexpected target in manifest: {manifest.get('target')}")
    files: dict[str, dict[str, Any]] = manifest.get("files", {})
    for rel, meta in files.items():
        fpath = board_dir / rel
        if not fpath.is_file():
            raise FileNotFoundError(f"Missing artifact: {fpath}")
        actual_sha = sha256_file(fpath)
        if actual_sha != meta["sha256"]:
            raise ValueError(f"SHA-256 mismatch for {rel}: expected {meta['sha256']}, got {actual_sha}")
    return manifest


def find_esptool_cmd() -> list[str]:
    for mod in ("esptool",):
        try:
            __import__(mod)
            return [sys.executable, "-m", mod]
        except ImportError:
            pass
    return ["esptool.py"]


def choose_interactive(prompt: str, options: list[str]) -> str:
    print(prompt)
    for idx, opt in enumerate(options, 1):
        print(f"  {idx}. {opt}")
    while True:
        raw = input("Select number: ").strip()
        if raw.isdigit() and 1 <= int(raw) <= len(options):
            return options[int(raw) - 1]
        print("Invalid selection, try again.")


def main() -> int:
    parser = argparse.ArgumentParser(description="Flash ROBOTOS preview firmware (preserves NVS by default).")
    parser.add_argument("--version", default=DEFAULT_VERSION, help=f"Preview version folder (default: {DEFAULT_VERSION})")
    parser.add_argument("--board", choices=["ws28p", "es3c28p"], help="Target board SKU")
    parser.add_argument("--port", help="Serial port (e.g., COM17, /dev/ttyACM0)")
    parser.add_argument("--baud", type=int, default=460800, help="Flash baud rate (default: 460800)")
    parser.add_argument("--verify-only", action="store_true", help="Verify manifest and hashes without flashing")
    parser.add_argument("--yes", action="store_true", help="Skip interactive confirmation prompt")
    args = parser.parse_args()

    preview_root = REPO_ROOT / "preview-firmware" / args.version
    if not preview_root.is_dir():
        print(f"ERROR: Preview version directory not found: {preview_root}", file=sys.stderr)
        return 1

    board = args.board or choose_interactive("Select board:", ["ws28p", "es3c28p"])
    board_dir = preview_root / board

    print(f"Verifying preview package {args.version} for {board}...")
    try:
        manifest = verify_manifest(board_dir)
    except Exception as exc:
        print(f"ERROR: Manifest/SHA-256 verification failed: {exc}", file=sys.stderr)
        return 1

    print(
        f"Verified: version={manifest['version']} board={manifest['board']} "
        f"target={manifest['target']} idf={manifest['idf_version']} (NVS preserved)"
    )
    if args.verify_only:
        return 0

    port = args.port
    if not port:
        ports = list_serial_ports()
        if not ports:
            port = input("Enter serial port (e.g. COM17 or /dev/ttyACM0): ").strip()
        else:
            labels = [f"{dev} ({desc})" if desc else dev for dev, desc in ports]
            chosen = choose_interactive("Detected serial ports:", labels)
            port = chosen.split(" ", 1)[0]

    if not port:
        print("ERROR: Serial port is required.", file=sys.stderr)
        return 1

    flash_args_path = board_dir / "flasher_args.json"
    flash_args = json.loads(flash_args_path.read_text(encoding="utf-8"))
    write_args = flash_args.get("write_flash_args", ["--flash-mode", "dio", "--flash-size", "16MB", "--flash-freq", "80m"])
    flash_files: dict[str, str] = flash_args.get("flash_files", manifest["flash_offsets"])

    if not args.yes:
        ans = input(f"Flash {board} ({manifest['version']}) to {port} (NVS preserved)? [y/N]: ").strip().lower()
        if ans not in ("y", "yes"):
            print("Cancelled.")
            return 0

    cmd = [
        *find_esptool_cmd(),
        "--chip", "esp32s3",
        "--port", port,
        "--baud", str(args.baud),
        "--before", "default-reset",
        "--after", "hard-reset",
        "write-flash",
        *write_args,
    ]
    for offset, rel in flash_files.items():
        cmd.extend([offset, str(board_dir / rel)])

    print("Running:", " ".join(cmd))
    return subprocess.call(cmd)


if __name__ == "__main__":
    raise SystemExit(main())
