#!/usr/bin/env python3
"""Enable the locally deployed plugin without rewriting other OpenCPN settings."""

import argparse
from pathlib import Path
import re
import shutil


SECTION = "[PlugIns/libtask_assistant_pi.dylib]"


def enable_plugin(text: str) -> str:
    newline = "\r\n" if "\r\n" in text else "\n"
    lines = text.splitlines(keepends=True)
    start = next((i for i, line in enumerate(lines) if line.strip() == SECTION), None)
    if start is None:
        separator = "" if not text or text.endswith("\n") else newline
        return text + separator + SECTION + newline + "bEnabled=1" + newline

    end = next(
        (i for i in range(start + 1, len(lines)) if lines[i].lstrip().startswith("[")),
        len(lines),
    )
    found = False
    for i in range(start + 1, end):
        if re.match(r"\s*bEnabled\s*=", lines[i]):
            lines[i] = "bEnabled=1" + newline
            found = True
    if not found:
        if not lines[start].endswith("\n"):
            lines[start] += newline
        lines.insert(start + 1, "bEnabled=1" + newline)
    return "".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("config", type=Path)
    args = parser.parse_args()
    if not args.config.is_file():
        parser.error(f"OpenCPN configuration does not exist: {args.config}")

    original = args.config.read_bytes()
    updated = enable_plugin(original.decode("utf-8")).encode("utf-8")
    if updated == original:
        print("Navigation Task Assistant is already enabled.")
        return

    backup = args.config.with_name(args.config.name + ".before-task-assistant")
    if not backup.exists():
        shutil.copy2(args.config, backup)
    args.config.write_bytes(updated)
    print(f"Enabled Navigation Task Assistant. Configuration backup: {backup}")


if __name__ == "__main__":
    main()
