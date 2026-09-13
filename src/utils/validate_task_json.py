#!/usr/bin/env python3

import json
import sys
from pathlib import Path
from typing import Any


VALID_STEP_TYPES = {
    "position_marker",
    "dead_reckoning_leg",
}

VALID_TOOL_HINTS = {
    "PositionMarkerTool",
    "CourseLineTool",
}

EXPECTED_TOOL_BY_STEP_TYPE = {
    "position_marker": "PositionMarkerTool",
    "dead_reckoning_leg": "CourseLineTool",
}


class ValidationError(Exception):
    pass


def require_key(obj: dict[str, Any], key: str, path: str) -> Any:
    if key not in obj:
        raise ValidationError(f"{path}.{key} is required")
    return obj[key]


def require_dict(value: Any, path: str) -> dict[str, Any]:
    if not isinstance(value, dict):
        raise ValidationError(f"{path} must be an object")
    return value


def require_list(value: Any, path: str) -> list[Any]:
    if not isinstance(value, list):
        raise ValidationError(f"{path} must be an array")
    return value


def require_string(value: Any, path: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise ValidationError(f"{path} must be a non-empty string")
    return value


def require_number(value: Any, path: str) -> float:
    if not isinstance(value, (int, float)):
        raise ValidationError(f"{path} must be a number")
    return float(value)


def optional_number(value: Any, path: str) -> float | None:
    if value is None:
        return None

    if not isinstance(value, (int, float)):
        raise ValidationError(f"{path} must be a number or null")

    return float(value)


def validate_chart_bounds(task: dict[str, Any]) -> None:
    chart = require_dict(require_key(task, "chart", "task"), "task.chart")
    bounds = require_dict(require_key(chart, "bounds", "task.chart"), "task.chart.bounds")

    north = require_number(
        require_key(bounds, "north_lat_deg", "task.chart.bounds"),
        "task.chart.bounds.north_lat_deg",
    )
    south = require_number(
        require_key(bounds, "south_lat_deg", "task.chart.bounds"),
        "task.chart.bounds.south_lat_deg",
    )
    west = require_number(
        require_key(bounds, "west_lon_deg", "task.chart.bounds"),
        "task.chart.bounds.west_lon_deg",
    )
    east = require_number(
        require_key(bounds, "east_lon_deg", "task.chart.bounds"),
        "task.chart.bounds.east_lon_deg",
    )

    if north <= south:
        raise ValidationError(
            "task.chart.bounds.north_lat_deg must be greater than south_lat_deg"
        )

    if east <= west:
        raise ValidationError(
            "task.chart.bounds.east_lon_deg must be greater than west_lon_deg"
        )

    if not (-90.0 <= south <= 90.0 and -90.0 <= north <= 90.0):
        raise ValidationError("task.chart.bounds latitude values must be in [-90, 90]")

    if not (-180.0 <= west <= 180.0 and -180.0 <= east <= 180.0):
        raise ValidationError("task.chart.bounds longitude values must be in [-180, 180]")


def validate_positions(solution: dict[str, Any]) -> set[str]:
    positions = require_list(
        require_key(solution, "positions", "solution"),
        "solution.positions",
    )

    if not positions:
        raise ValidationError("solution.positions must not be empty")

    position_ids: set[str] = set()

    for index, item in enumerate(positions):
        path = f"solution.positions[{index}]"
        position_obj = require_dict(item, path)

        position_id = require_string(
            require_key(position_obj, "id", path),
            f"{path}.id",
        )

        if position_id in position_ids:
            raise ValidationError(f"{path}.id duplicates existing id '{position_id}'")

        position_ids.add(position_id)

        require_string(
            require_key(position_obj, "label", path),
            f"{path}.label",
        )

        geo = require_dict(
            require_key(position_obj, "position", path),
            f"{path}.position",
        )

        lat = require_number(
            require_key(geo, "lat", f"{path}.position"),
            f"{path}.position.lat",
        )

        lon = require_number(
            require_key(geo, "lon", f"{path}.position"),
            f"{path}.position.lon",
        )

        if not (-90.0 <= lat <= 90.0):
            raise ValidationError(f"{path}.position.lat must be in [-90, 90]")

        if not (-180.0 <= lon <= 180.0):
            raise ValidationError(f"{path}.position.lon must be in [-180, 180]")

    return position_ids


def validate_legs(solution: dict[str, Any], position_ids: set[str]) -> set[str]:
    legs = require_list(
        require_key(solution, "legs", "solution"),
        "solution.legs",
    )

    leg_ids: set[str] = set()

    for index, item in enumerate(legs):
        path = f"solution.legs[{index}]"
        leg = require_dict(item, path)

        leg_id = require_string(
            require_key(leg, "id", path),
            f"{path}.id",
        )

        if leg_id in leg_ids:
            raise ValidationError(f"{path}.id duplicates existing id '{leg_id}'")

        leg_ids.add(leg_id)

        from_id = require_string(
            require_key(leg, "from_position_id", path),
            f"{path}.from_position_id",
        )

        to_id = require_string(
            require_key(leg, "to_position_id", path),
            f"{path}.to_position_id",
        )

        if from_id not in position_ids:
            raise ValidationError(
                f"{path}.from_position_id references missing position '{from_id}'"
            )

        if to_id not in position_ids:
            raise ValidationError(
                f"{path}.to_position_id references missing position '{to_id}'"
            )

        distance_nm = require_number(
            require_key(leg, "distance_nm", path),
            f"{path}.distance_nm",
        )

        course_deg = require_number(
            require_key(leg, "course_over_ground_deg", path),
            f"{path}.course_over_ground_deg",
        )

        if distance_nm <= 0.0:
            raise ValidationError(f"{path}.distance_nm must be greater than zero")

        if not (0.0 <= course_deg < 360.0):
            raise ValidationError(f"{path}.course_over_ground_deg must be in [0, 360)")

    return leg_ids


def validate_steps(
    solution: dict[str, Any],
    position_ids: set[str],
    leg_ids: set[str],
) -> int:
    steps = require_list(
        require_key(solution, "steps", "solution"),
        "solution.steps",
    )

    if not steps:
        raise ValidationError("solution.steps must not be empty")

    step_ids: set[str] = set()

    for index, item in enumerate(steps):
        path = f"solution.steps[{index}]"
        step = require_dict(item, path)

        step_id = require_string(
            require_key(step, "id", path),
            f"{path}.id",
        )

        if step_id in step_ids:
            raise ValidationError(f"{path}.id duplicates existing id '{step_id}'")

        step_ids.add(step_id)

        step_type = require_string(
            require_key(step, "type", path),
            f"{path}.type",
        )

        if step_type not in VALID_STEP_TYPES:
            raise ValidationError(
                f"{path}.type has unsupported value '{step_type}'"
            )

        tool_hint = require_string(
            require_key(step, "tool_hint", path),
            f"{path}.tool_hint",
        )

        if tool_hint not in VALID_TOOL_HINTS:
            raise ValidationError(
                f"{path}.tool_hint has unsupported value '{tool_hint}'"
            )

        expected_tool = EXPECTED_TOOL_BY_STEP_TYPE.get(step_type)

        if expected_tool and tool_hint != expected_tool:
            raise ValidationError(
                f"{path}.tool_hint should be '{expected_tool}' for type '{step_type}'"
            )

        expected_position_id = step.get("expected_position_id")

        if expected_position_id is not None:
            require_string(expected_position_id, f"{path}.expected_position_id")

            if expected_position_id not in position_ids:
                raise ValidationError(
                    f"{path}.expected_position_id references missing position "
                    f"'{expected_position_id}'"
                )

        expected_leg_id = step.get("expected_leg_id")

        if expected_leg_id is not None:
            require_string(expected_leg_id, f"{path}.expected_leg_id")

            if expected_leg_id not in leg_ids:
                raise ValidationError(
                    f"{path}.expected_leg_id references missing leg '{expected_leg_id}'"
                )

        tolerance_m = step.get("tolerance_m")
        tolerance_deg = step.get("tolerance_deg")
        tolerance_numeric = step.get("tolerance_numeric")

        if tolerance_m is not None and optional_number(tolerance_m, f"{path}.tolerance_m") < 0:
            raise ValidationError(f"{path}.tolerance_m must be greater than or equal to zero")

        if tolerance_deg is not None and optional_number(tolerance_deg, f"{path}.tolerance_deg") < 0:
            raise ValidationError(f"{path}.tolerance_deg must be greater than or equal to zero")

        if tolerance_numeric is not None and optional_number(tolerance_numeric, f"{path}.tolerance_numeric") < 0:
            raise ValidationError(f"{path}.tolerance_numeric must be greater than or equal to zero")

        if step_type == "position_marker":
            if expected_position_id is None:
                raise ValidationError(
                    f"{path}.expected_position_id is required for position_marker"
                )

        if step_type == "dead_reckoning_leg":
            if expected_position_id is None:
                raise ValidationError(
                    f"{path}.expected_position_id is required for dead_reckoning_leg"
                )

            if expected_leg_id is None:
                raise ValidationError(
                    f"{path}.expected_leg_id is required for dead_reckoning_leg"
                )

    return len(steps)


def validate_task_json(data: dict[str, Any]) -> tuple[int, int, int]:
    require_string(
        require_key(data, "schema_version", "root"),
        "schema_version",
    )

    task = require_dict(
        require_key(data, "task", "root"),
        "task",
    )

    solution = require_dict(
        require_key(data, "solution", "root"),
        "solution",
    )

    validate_chart_bounds(task)

    position_ids = validate_positions(solution)
    leg_ids = validate_legs(solution, position_ids)
    step_count = validate_steps(solution, position_ids, leg_ids)

    return len(position_ids), len(leg_ids), step_count


def main() -> int:
    if len(sys.argv) != 2:
        print("Usage: python utils/validate_task_json.py <task.json>")
        return 2

    path = Path(sys.argv[1])

    if not path.exists():
        print(f"ERROR: file does not exist: {path}")
        return 2

    try:
        with path.open("r", encoding="utf-8") as file:
            data = json.load(file)

        if not isinstance(data, dict):
            raise ValidationError("root must be an object")

        position_count, leg_count, step_count = validate_task_json(data)

    except json.JSONDecodeError as error:
        print(f"ERROR: invalid JSON: {error}")
        return 1
    except ValidationError as error:
        print(f"ERROR: {error}")
        return 1

    print(f"OK: {path} is valid.")
    print(f"Positions: {position_count}")
    print(f"Legs: {leg_count}")
    print(f"Steps: {step_count}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())