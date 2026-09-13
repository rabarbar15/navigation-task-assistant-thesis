#include "task/ReferenceSolutionSelection.h"

#include <cassert>
#include <cstdlib>
#include <iostream>

namespace {

task::SolutionPosition MakePosition(
    const std::string& id,
    double lat,
    double lon
)
{
    task::SolutionPosition position;

    position.id = id;
    position.point =
        task::GeoPoint(
            lat,
            lon
        );

    position.isValid = true;

    return position;
}

task::SolutionLeg MakeLeg(
    const std::string& id,
    const std::string& fromId,
    const std::string& toId
)
{
    task::SolutionLeg leg;

    leg.id = id;
    leg.fromPositionId = fromId;
    leg.toPositionId = toId;
    leg.isValid = true;

    return leg;
}

void TestOnlyGeometryUsedByStudentStepsIsSelected()
{
    task::TaskDefinition definition;

    definition.solution.positions = {
        MakePosition("pos-001", 55.1, 10.1),
        MakePosition("pos-002", 55.2, 10.2),
        MakePosition("pos-003", 55.3, 10.3),
        MakePosition("pos-004", 55.4, 10.4),
        MakePosition("pos-005", 55.5, 10.5)
    };

    definition.solution.legs = {
        MakeLeg(
            "leg-001",
            "pos-001",
            "pos-002"
        ),
        MakeLeg(
            "leg-002",
            "pos-002",
            "pos-003"
        ),
        MakeLeg(
            "leg-003",
            "pos-003",
            "pos-004"
        )
    };

    task::TaskStep startStep;

    startStep.id = "step-001";
    startStep.type =
        task::TaskStepType::PositionMarker;

    startStep.expectedPositionId =
        "pos-001";

    startStep.hasExpectedPositionId =
        true;

    startStep.isValid = true;

    task::TaskStep calculationStep;

    calculationStep.id = "step-002";
    calculationStep.type =
        task::TaskStepType::CalculationForm;

    calculationStep.isValid = true;

    task::TaskStep legStep;

    legStep.id = "step-003";
    legStep.type =
        task::TaskStepType::DeadReckoningLeg;

    legStep.expectedLegId =
        "leg-001";

    legStep.hasExpectedLegId =
        true;

    legStep.expectedPositionId =
        "pos-002";

    legStep.hasExpectedPositionId =
        true;

    legStep.lockedStartPositionId =
        "pos-001";

    legStep.hasLockedStartPositionId =
        true;

    legStep.isValid = true;

    definition.steps = {
        startStep,
        calculationStep,
        legStep
    };

    const task::ReferenceSolutionSelection selection =
        task::BuildReferenceSolutionSelection(
            definition
        );

    assert(selection.legIds.size() == 1);
    assert(selection.legIds.count("leg-001") == 1);

    assert(selection.legIds.count("leg-002") == 0);
    assert(selection.legIds.count("leg-003") == 0);

    assert(selection.positionIds.size() == 2);

    assert(
        selection.positionIds.count(
            "pos-001"
        ) == 1
    );

    assert(
        selection.positionIds.count(
            "pos-002"
        ) == 1
    );

    assert(
        selection.positionIds.count(
            "pos-003"
        ) == 0
    );

    assert(
        selection.positionIds.count(
            "pos-004"
        ) == 0
    );

    assert(
        selection.positionIds.count(
            "pos-005"
        ) == 0
    );
}

void TestReferencedLegAddsItsEndpoints()
{
    task::TaskDefinition definition;

    definition.solution.positions = {
        MakePosition("pos-a", 55.0, 10.0),
        MakePosition("pos-b", 55.1, 10.1)
    };

    definition.solution.legs = {
        MakeLeg(
            "leg-a",
            "pos-a",
            "pos-b"
        )
    };

    task::TaskStep step;

    step.id = "step-leg";
    step.type =
        task::TaskStepType::DeadReckoningLeg;

    step.expectedLegId =
        "leg-a";

    step.hasExpectedLegId =
        true;

    step.isValid = true;

    definition.steps.push_back(
        step
    );

    const task::ReferenceSolutionSelection selection =
        task::BuildReferenceSolutionSelection(
            definition
        );

    assert(selection.legIds.size() == 1);
    assert(selection.legIds.count("leg-a") == 1);

    assert(selection.positionIds.size() == 2);
    assert(selection.positionIds.count("pos-a") == 1);
    assert(selection.positionIds.count("pos-b") == 1);
}

void TestCalculationOnlyTaskHasNoReferenceGeometry()
{
    task::TaskDefinition definition;

    definition.solution.positions = {
        MakePosition(
            "unused-position",
            55.0,
            10.0
        )
    };

    task::TaskStep step;

    step.id = "calculation";
    step.type =
        task::TaskStepType::CalculationForm;

    step.isValid = true;

    definition.steps.push_back(
        step
    );

    const task::ReferenceSolutionSelection selection =
        task::BuildReferenceSolutionSelection(
            definition
        );

    assert(selection.Empty());
}

}

int main()
{
    TestOnlyGeometryUsedByStudentStepsIsSelected();
    TestReferencedLegAddsItsEndpoints();
    TestCalculationOnlyTaskHasNoReferenceGeometry();

    std::cout
        << "ReferenceSolutionSelectionTest: PASS\n";

    return EXIT_SUCCESS;
}
