#!/usr/bin/env python3

import json
import math
import sys
from pathlib import Path
from typing import Any


EARTH_RADIUS_NM = 3440.065


def deg_to_rad(value: float) -> float:
    return value * math.pi / 180.0


def rad_to_deg(value: float) -> float:
    return value * 180.0 / math.pi


def normalize_lon(lon: float) -> float:
    while lon < -180.0:
        lon += 360.0

    while lon > 180.0:
        lon -= 360.0

    return lon


def project_rhumb_position(
    start_lat: float,
    start_lon: float,
    course_deg: float,
    distance_nm: float,
) -> tuple[float, float]:
    lat1 = deg_to_rad(start_lat)
    lon1 = deg_to_rad(start_lon)
    bearing = deg_to_rad(course_deg)

    angular_distance = distance_nm / EARTH_RADIUS_NM

    d_lat = angular_distance * math.cos(bearing)
    lat2 = lat1 + d_lat

    if lat2 > math.pi / 2.0:
        lat2 = math.pi - lat2
    elif lat2 < -math.pi / 2.0:
        lat2 = -math.pi - lat2

    tan_lat2 = math.tan(lat2 / 2.0 + math.pi / 4.0)
    tan_lat1 = math.tan(lat1 / 2.0 + math.pi / 4.0)

    d_psi = math.log(tan_lat2 / tan_lat1)

    if abs(d_psi) > 1e-12:
        q = d_lat / d_psi
    else:
        q = math.cos(lat1)

    d_lon = angular_distance * math.sin(bearing) / q

    result_lat = rad_to_deg(lat2)
    result_lon = normalize_lon(rad_to_deg(lon1 + d_lon))

    return result_lat, result_lon


def format_dmm(value: float, is_latitude: bool) -> str:
    abs_value = abs(value)
    degrees = int(math.floor(abs_value))
    minutes = (abs_value - degrees) * 60.0

    if is_latitude:
        hemi = "N" if value >= 0.0 else "S"
        return f"{degrees:02d}°{minutes:06.3f}'{hemi}"

    hemi = "E" if value >= 0.0 else "W"
    return f"{degrees:03d}°{minutes:06.3f}'{hemi}"


def format_position_dmm(lat: float, lon: float) -> str:
    return f"{format_dmm(lat, True)} {format_dmm(lon, False)}"


def require_key(obj: dict[str, Any], key: str, path: str) -> Any:
    if key not in obj:
        raise ValueError(f"{path}.{key} is required")

    return obj[key]


def make_position(
    position_id: str,
    label: str,
    position_type: str,
    lat: float,
    lon: float,
    source: str,
) -> dict[str, Any]:
    return {
        "id": position_id,
        "label": label,
        "type": position_type,
        "time": None,
        "position": {
            "lat": round(lat, 6),
            "lon": round(lon, 6),
            "position_txt": format_position_dmm(lat, lon),
        },
        "source": source,
    }


def make_leg(
    leg_id: str,
    from_position_id: str,
    to_position_id: str,
    course_deg: float,
    distance_nm: float,
) -> dict[str, Any]:
    return {
        "id": leg_id,
        "from_position_id": from_position_id,
        "to_position_id": to_position_id,
        "navigation_type": "dead_reckoning",
        "distance_nm": distance_nm,
        "course_over_ground_deg": course_deg,
    }


def make_position_marker_step(
    step_id: str,
    expected_position_id: str,
    start_label: str,
    start_position_txt: str,
    tolerance_m: float,
) -> dict[str, Any]:
    return {
        "id": step_id,
        "type": "position_marker",
        "title": "Mark start position",
        "instruction": (
            f"Mark start position {start_label} on the chart.\n"
            f"Coordinates: {start_position_txt}\n"
            "Use the Position Marker tool."
        ),
        "tool_hint": "PositionMarkerTool",
        "expected_position_id": expected_position_id,
        "expected_leg_id": None,
        "expected_observation_id": None,
        "expected_poi_id": None,
        "tolerance_m": tolerance_m,
        "tolerance_deg": None,
        "tolerance_numeric": None,
    }


def make_dead_reckoning_step(
    step_number: int,
    title: str,
    expected_position_id: str,
    expected_leg_id: str,
    course_deg: float,
    distance_nm: float,
    tolerance_m: float,
    tolerance_deg: float,
    tolerance_distance_nm: float,
) -> dict[str, Any]:
    return {
        "id": f"step-{step_number:03d}",
        "type": "dead_reckoning_leg",
        "title": f"Step {step_number}: {title}",
        "instruction": (
            "From: previous accepted position\n"
            f"Course: KR {course_deg:03.0f}°\n"
            f"Distance: {distance_nm:.1f} Mm\n"
            "Goal: mark dead reckoning position."
        ),
        "tool_hint": "CourseLineTool",
        "expected_position_id": expected_position_id,
        "expected_leg_id": expected_leg_id,
        "expected_observation_id": None,
        "expected_poi_id": None,
        "tolerance_m": tolerance_m,
        "tolerance_deg": tolerance_deg,
        "tolerance_numeric": tolerance_distance_nm,
    }


def generate_task(input_data: dict[str, Any]) -> dict[str, Any]:
    title = str(require_key(input_data, "title", "root"))
    description = str(input_data.get("description", "Generated dead reckoning task."))
    author = str(input_data.get("author", ""))

    chart = require_key(input_data, "chart", "root")
    start = require_key(input_data, "start", "root")
    legs_input = require_key(input_data, "legs", "root")

    if not isinstance(legs_input, list) or not legs_input:
        raise ValueError("root.legs must be a non-empty array")

    tolerances = input_data.get("tolerances", {})

    tolerance_m = float(tolerances.get("position_m", 500.0))
    tolerance_deg = float(tolerances.get("course_deg", 1.0))
    tolerance_distance_nm = float(tolerances.get("distance_nm", 0.1))

    start_id = str(start.get("id", "pos-001"))
    start_label = str(start.get("label", "Start position"))
    start_lat = float(require_key(start, "lat", "root.start"))
    start_lon = float(require_key(start, "lon", "root.start"))

    start_position_txt = str(
        start.get(
            "position_txt",
            format_position_dmm(start_lat, start_lon),
        )
    )

    positions: list[dict[str, Any]] = []
    legs: list[dict[str, Any]] = []
    steps: list[dict[str, Any]] = []

    positions.append(
        make_position(
            start_id,
            start_label,
            "start",
            start_lat,
            start_lon,
            "Initial position from task input",
        )
    )

    steps.append(
        make_position_marker_step(
            "step-001",
            start_id,
            start_label,
            start_position_txt,
            tolerance_m,
        )
    )

    current_position_id = start_id
    current_lat = start_lat
    current_lon = start_lon

    content_parts = [
        f"Start from {start_label} = {start_position_txt}.",
    ]

    for index, leg_input in enumerate(legs_input, start=1):
        course_deg = float(require_key(leg_input, "course_deg", f"root.legs[{index - 1}]"))
        distance_nm = float(require_key(leg_input, "distance_nm", f"root.legs[{index - 1}]"))

        if not (0.0 <= course_deg < 360.0):
            raise ValueError(f"root.legs[{index - 1}].course_deg must be in [0, 360)")

        if distance_nm <= 0.0:
            raise ValueError(f"root.legs[{index - 1}].distance_nm must be greater than zero")

        next_lat, next_lon = project_rhumb_position(
            current_lat,
            current_lon,
            course_deg,
            distance_nm,
        )

        next_position_id = f"pos-{index + 1:03d}"
        leg_id = f"leg-{index:03d}"

        leg_title = str(
            leg_input.get(
                "title",
                f"Dead reckoning position {index}",
            )
        )

        positions.append(
            make_position(
                next_position_id,
                f"PZ after leg {index}",
                "dead_reckoning",
                next_lat,
                next_lon,
                f"Calculated from {leg_id}",
            )
        )

        legs.append(
            make_leg(
                leg_id,
                current_position_id,
                next_position_id,
                course_deg,
                distance_nm,
            )
        )

        steps.append(
            make_dead_reckoning_step(
                step_number=index + 1,
                title=leg_title,
                expected_position_id=next_position_id,
                expected_leg_id=leg_id,
                course_deg=course_deg,
                distance_nm=distance_nm,
                tolerance_m=tolerance_m,
                tolerance_deg=tolerance_deg,
                tolerance_distance_nm=tolerance_distance_nm,
            )
        )

        content_parts.append(
            f"Draw KR {course_deg:03.0f}° for {distance_nm:.1f} nautical miles."
        )

        current_position_id = next_position_id
        current_lat = next_lat
        current_lon = next_lon

    return {
        "schema_version": "2.0.0",
        "task": {
            "meta": {
                "title": title,
                "desc": description,
                "author": author,
                "content_md": " ".join(content_parts),
            },
            "navigation": input_data.get("navigation", {
                "timezone": {
                    "name": "Europe/Warsaw",
                    "offset": "+01:00"
                },
                "magnetic_variation_list": [],
                "compass_deviation_table": [],
                "leeway": {
                    "close_hauled": {
                        "range": {
                            "min_deg": 30.0000,
                            "max_deg": 60.0000
                        },
                        "value_deg": 5.0000
                    },
                    "beam_reach": {
                        "range": {
                            "min_deg": 60.0000,
                            "max_deg": 120.0000
                        },
                        "value_deg": 3.0000
                    },
                    "broad_reach": {
                        "range": {
                            "min_deg": 120.0000,
                            "max_deg": 160.0000
                        },
                        "value_deg": 2.0000
                    },
                    "running": {
                        "range": {
                            "min_deg": 160.0000,
                            "max_deg": 180.0000
                        },
                        "value_deg": 1.0000
                    }
                }
            }),
            "chart": chart,
        },
        "solution": {
            "positions": positions,
            "legs": legs,
            "steps": steps,
            "observations": [],
            "comment": None,
        },
        "poi": [],
    }


def main() -> int:
    if len(sys.argv) != 3:
        print(
            "Usage: python utils/generate_dead_reckoning_task.py "
            "<input.json> <output.json>"
        )
        return 2

    input_path = Path(sys.argv[1])
    output_path = Path(sys.argv[2])

    try:
        with input_path.open("r", encoding="utf-8") as file:
            input_data = json.load(file)

        if not isinstance(input_data, dict):
            raise ValueError("root must be an object")

        task = generate_task(input_data)

        output_path.parent.mkdir(parents=True, exist_ok=True)

        with output_path.open("w", encoding="utf-8") as file:
            json.dump(task, file, ensure_ascii=False, indent=2)

    except Exception as error:
        print(f"ERROR: {error}")
        return 1

    print(f"OK: generated {output_path}")
    print(f"Positions: {len(task['solution']['positions'])}")
    print(f"Legs: {len(task['solution']['legs'])}")
    print(f"Steps: {len(task['solution']['steps'])}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())