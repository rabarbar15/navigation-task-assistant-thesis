#!/usr/bin/env python3

import json
import sys
from pathlib import Path

from jsonschema import Draft202012Validator


def format_path(error) -> str:
    if not error.absolute_path:
        return "<root>"

    result = ""

    for item in error.absolute_path:
        if isinstance(item, int):
            result += f"[{item}]"
        else:
            if result:
                result += "."
            result += str(item)

    return result


def main() -> int:
    if len(sys.argv) != 3:
        print(
            "Usage: validate_task_schema.py "
            "<schema.json> <task.json>",
            file=sys.stderr,
        )
        return 2

    schema_path = Path(sys.argv[1])
    task_path = Path(sys.argv[2])

    with schema_path.open("r", encoding="utf-8") as file:
        schema = json.load(file)

    with task_path.open("r", encoding="utf-8") as file:
        task = json.load(file)

    validator = Draft202012Validator(schema)

    errors = sorted(
        validator.iter_errors(task),
        key=lambda error: list(error.absolute_path),
    )

    if not errors:
        print(f"Schema validation PASS: {task_path}")
        return 0

    print(
        f"Schema validation FAIL: {task_path}",
        file=sys.stderr,
    )

    for error in errors:
        print(
            f"- {format_path(error)}: {error.message}",
            file=sys.stderr,
        )

    return 1


if __name__ == "__main__":
    raise SystemExit(main())