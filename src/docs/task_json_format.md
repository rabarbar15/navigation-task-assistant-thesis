# Task JSON Format

This document describes the JSON format used by the OpenCPN navigation task assistant plugin.

The JSON file defines:
- task metadata,
- chart bounds,
- reference solution,
- workflow steps,
- validation tolerances.

The plugin loads this file into `TaskDefinition`, resolves step references, and then runs the task step by step using `TaskSession`.

---

## Root structure

```json
{
  "schema_version": "2.0.0",
  "task": {},
  "solution": {},
  "poi": []
}
```

Required root fields:

| Field | Description |
|---|---|
| `schema_version` | Version of the task JSON format |
| `task` | Metadata and chart information |
| `solution` | Reference solution and workflow steps |
| `poi` | Points of interest, currently optional/unused |

---

## Task metadata

```json
"task": {
  "meta": {
    "title": "Tunø three-step dead reckoning exercise",
    "desc": "Three-step demo task loaded from JSON.",
    "author": "UJ 2026",
    "content_md": "Task description..."
  }
}
```

| Field | Description |
|---|---|
| `title` | Task title shown to the user |
| `desc` | Short task description |
| `author` | Author or institution |
| `content_md` | Longer task description |

---

## Chart bounds

```json
"chart": {
  "file_name": "demo",
  "bounds": {
    "north_lat_deg": 56.0,
    "south_lat_deg": 55.433333,
    "west_lon_deg": 9.8,
    "east_lon_deg": 11.25
  },
  "margins": {
    "top": 2.0,
    "bottom": 2.0,
    "left": 2.0,
    "right": 2.0
  }
}
```

Chart bounds define the working area for the task. The plugin renders this area on the chart and warns when the user clicks outside it.

---

## Position format

Reference positions are stored in `solution.positions`.

```json
{
  "id": "pos-001",
  "label": "PZ 0848",
  "type": "start",
  "time": null,
  "position": {
    "lat": 55.668333,
    "lon": 10.106667,
    "position_txt": "55°40.100'N 010°06.400'E"
  },
  "source": "Initial position from task statement"
}
```

| Field | Description |
|---|---|
| `id` | Unique position identifier |
| `label` | Human-readable label |
| `type` | Position type, for example `start` or `dead_reckoning` |
| `position.lat` | Latitude in decimal degrees |
| `position.lon` | Longitude in decimal degrees |
| `position.position_txt` | Optional human-readable DMM notation |
| `source` | Optional explanation of where the position came from |

---

## Leg format

Reference legs are stored in `solution.legs`.

```json
{
  "id": "leg-001",
  "from_position_id": "pos-001",
  "to_position_id": "pos-002",
  "navigation_type": "dead_reckoning",
  "distance_nm": 15.5,
  "course_over_ground_deg": 66.0
}
```

| Field | Description |
|---|---|
| `id` | Unique leg identifier |
| `from_position_id` | Start position reference |
| `to_position_id` | End position reference |
| `navigation_type` | Navigation method |
| `distance_nm` | Distance in nautical miles |
| `course_over_ground_deg` | True course / course over ground in degrees |

---

## Step format

Workflow steps are stored in `solution.steps`.

### Position marker step

```json
{
  "id": "step-001",
  "type": "position_marker",
  "title": "Mark start position",
  "instruction": "Mark position PZ 0848 on the chart.",
  "tool_hint": "PositionMarkerTool",
  "expected_position_id": "pos-001",
  "expected_leg_id": null,
  "expected_observation_id": null,
  "expected_poi_id": null,
  "tolerance_m": 500,
  "tolerance_deg": null,
  "tolerance_numeric": null
}
```

### Dead reckoning leg step

```json
{
  "id": "step-002",
  "type": "dead_reckoning_leg",
  "title": "First dead reckoning position",
  "instruction": "Course: KR 066°\nDistance: 15.5 Mm",
  "tool_hint": "CourseLineTool",
  "expected_position_id": "pos-002",
  "expected_leg_id": "leg-001",
  "expected_observation_id": null,
  "expected_poi_id": null,
  "tolerance_m": 500,
  "tolerance_deg": 1.0,
  "tolerance_numeric": 0.1
}
```

| Field | Description |
|---|---|
| `id` | Unique step identifier |
| `type` | Step type, for example `position_marker` or `dead_reckoning_leg` |
| `title` | Step title shown in the panel |
| `instruction` | Instruction shown to the student |
| `tool_hint` | Tool expected for this step |
| `expected_position_id` | Reference position produced by this step |
| `expected_leg_id` | Reference leg used by this step |
| `tolerance_m` | Position tolerance in meters |
| `tolerance_deg` | Course tolerance in degrees |
| `tolerance_numeric` | Numeric tolerance, used for distance |

---

## Step-to-step flow

The plugin does not use hidden reference positions as the start of the next step.

Instead:

1. The student solves the current step.
2. The validator checks the result against the reference solution.
3. If the result is within tolerance, it becomes an accepted result.
4. The next step uses the accepted result as its input.

Example:

```text
step-001:
student marks PZ 0848
accepted pos-001 = marked position

step-002:
locked start = accepted pos-001
student enters course and distance
accepted pos-002 = course line end

step-003:
locked start = accepted pos-002
student enters course and distance
accepted pos-003 = course line end
```

This allows the system to preserve the student's solution path instead of silently replacing it with the hidden reference solution.

---

## Local and global validation

The validator separates two error types:

| Error type | Meaning |
|---|---|
| Local error | Error of the current operation relative to the accepted start |
| Global error | Absolute error relative to the reference solution |

For example, if the student marks the initial position slightly off but still within tolerance, the next course-line step can still be locally correct when the course and distance are applied correctly from that accepted position.

This avoids penalizing the same initial error multiple times.
