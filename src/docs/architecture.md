# Plugin Architecture

This document describes the architecture of the OpenCPN navigation task assistant plugin.

The goal of the plugin is to guide a student through a terrestrial navigation task step by step. Each task is loaded from JSON, solved interactively on the chart, validated, and stored as a sequence of accepted step results.

---

## Main components

### TaskAssistantPlugin

`TaskAssistantPlugin` in `src/task_assistant_pi.cpp` is the OpenCPN plugin entry point.
The display name is **Navigation Task Assistant** and the CMake target is
`task_assistant_pi`. It produces `task_assistant_pi.dll` on Windows and
`libtask_assistant_pi.dylib` on macOS.

The plugin and the Windows installer read the version from `CMakeLists.txt`.
On macOS, `./deploy.sh` builds the plugin and replaces the previous
`libdemo_pi.dylib` installation.

Responsibilities:

- OpenCPN lifecycle callbacks,
- toolbar button,
- floating task panel,
- mouse and keyboard event routing,
- OpenGL overlay rendering,
- loading JSON tasks,
- connecting UI actions with `TaskSession`,
- rendering tools and accepted route.

---

### TaskDefinition

`TaskDefinition` represents a loaded navigation task.

It contains:

- task metadata,
- chart bounds,
- reference solution,
- workflow steps.

A task can come from:

- built-in demo task,
- external JSON file.

---

### TaskStep

`TaskStep` describes one step of the task workflow.

A step contains:

- step id,
- type,
- title,
- instruction,
- tool hint,
- expected position id,
- expected leg id,
- validation tolerances,
- resolved expected values.

Example step types:

- `PositionMarker`,
- `DeadReckoningLeg`.

---

### TaskSolution

`TaskSolution` stores the hidden reference solution.

It contains:

- reference positions,
- reference legs.

The student does not directly see the hidden reference solution in student mode.

---

### UserSolution

`UserSolution` stores the current attempt made by the user.

Examples:

- currently marked position,
- currently drawn course line.

This state is temporary and can be cleared or replaced while the student is working on the current step.

---

### AcceptedStepResult

`AcceptedStepResult` stores the validated output of a completed step.

It contains:

- step id,
- accepted position id,
- accepted position,
- accepted leg id,
- accepted leg,
- validation result,
- local error,
- global error,
- acceptance timestamp.

This is used by:

- step history,
- undo,
- accepted route rendering,
- future report export.

---

### TaskSession

`TaskSession` is the central workflow controller.

Responsibilities:

- stores the current task,
- stores current step index,
- stores current user solution,
- stores accepted positions,
- stores accepted legs,
- stores accepted step history,
- validates current step,
- accepts completed steps,
- moves to the next step,
- handles undo.

Important internal state:

```cpp
TaskDefinition m_taskDefinition;
TaskSolution m_taskSolution;
UserSolution m_userSolution;

std::map<std::string, Position> m_acceptedPositions;
std::map<std::string, Leg> m_acceptedLegs;
std::vector<AcceptedStepResult> m_acceptedStepResults;
```

---

## Expected, user and accepted data

The plugin separates three kinds of data.

### Expected solution

The hidden reference solution loaded from JSON.

Example:

```text
expected pos-001 = exact PZ 0848
expected leg-001 = KR 066°, 15.5 NM
```

### User solution

The current attempt made by the student.

Example:

```text
user marked position
user course line
```

### Accepted solution

The validated result of a completed step.

Example:

```text
accepted pos-001 = student's marked PZ 0848, if within tolerance
accepted pos-002 = student's course line end, if step 2 is correct
```

The next step uses the accepted result, not the hidden expected result.

---

## Locked start workflow

For dead reckoning steps, the course line starts from the accepted output of the previous step.

Example:

```text
Step 1:
student marks PZ 0848
accepted pos-001 is stored

Step 2:
CourseLineTool uses accepted pos-001 as locked start
student only enters course and distance
accepted pos-002 is stored

Step 3:
CourseLineTool uses accepted pos-002 as locked start
```

This makes the workflow didactic and step-based.

---

## Validation

Validation is performed by `SolutionValidator`.

The validator checks:

- position error,
- course error,
- distance error,
- local end error,
- global end error.

Local and global errors are separated.

### Local error

Checks whether the current operation was performed correctly from the accepted start.

### Global error

Checks absolute distance from the hidden reference solution.

This prevents penalizing a student multiple times for an error that was already accepted in an earlier step.

---

## Rendering

The plugin renders several layers:

1. Task area bounds.
2. Accepted route.
3. Current tool result.
4. Labels and markers.

### AcceptedRouteRenderer

Renders accepted legs stored in `TaskSession`.

This keeps previous course lines visible after moving to the next step.

### CourseLineTool

Renders only the current course-line attempt.

### PositionMarkerTool

Renders the currently marked position.

---

## Undo

Undo removes the last accepted step result.

It also removes:

- the accepted position produced by that step,
- the accepted leg produced by that step,
- the accepted route segment from the map.

Then the session returns to the undone step.

Example:

```text
Undo step-003:
remove accepted leg-002
remove accepted pos-003
return to step-003
keep accepted pos-002 and leg-001
```

---

## Step History

`StepHistoryFrame` displays accepted step results in a separate read-only window.

It shows:

- step id,
- step type,
- accepted position,
- accepted leg,
- course,
- distance,
- local error,
- global error,
- acceptance time.

This is useful for debugging, teaching, and future report generation.

---

## Current limitations

- Only selected step types are implemented.
- The JSON format is still minimal.
- No full graphical task editor is available yet.
- Bearing fix and more advanced terrestrial navigation tools are planned as future work.
- Export to PDF is not implemented yet.

---

## Future work

Possible extensions:

- teacher/student mode,
- JSON validator,
- task generator,
- bearing line tool,
- bearing fix step,
- leeway/current/drift calculations,
- PDF report export,
- graphical task editor.
