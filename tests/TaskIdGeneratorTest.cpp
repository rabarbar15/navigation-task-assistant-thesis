#include "taskcreator/TaskIdGenerator.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void Require(
    bool condition,
    const std::string& message
)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void TestEmptyDefinition()
{
    const task::TaskDefinition definition;

    Require(
        taskcreator::TaskIdGenerator
            ::NextPoiId(definition) ==
            "poi-001",
        "First POI ID should be poi-001"
    );

    Require(
        taskcreator::TaskIdGenerator
            ::NextPositionId(definition) ==
            "pos-001",
        "First position ID should be pos-001"
    );

    Require(
        taskcreator::TaskIdGenerator
            ::NextLegId(definition) ==
            "leg-001",
        "First leg ID should be leg-001"
    );

    Require(
        taskcreator::TaskIdGenerator
            ::NextStepId(definition) ==
            "step-001",
        "First step ID should be step-001"
    );
}

void TestUsesMaximumExistingNumber()
{
    task::TaskDefinition definition;

    task::SolutionPosition first;
    first.id = "pos-001";

    task::SolutionPosition second;
    second.id = "pos-008";

    task::SolutionPosition third;
    third.id = "pos-004";

    definition.solution.positions = {
        first,
        second,
        third
    };

    Require(
        taskcreator::TaskIdGenerator
            ::NextPositionId(definition) ==
            "pos-009",
        "Position generator should use maximum ID number"
    );
}

void TestDoesNotReuseDeletedId()
{
    task::TaskDefinition definition;

    task::SolutionLeg first;
    first.id = "leg-001";

    task::SolutionLeg third;
    third.id = "leg-003";

    definition.solution.legs = {
        first,
        third
    };

    Require(
        taskcreator::TaskIdGenerator
            ::NextLegId(definition) ==
            "leg-004",
        "Generator should not reuse deleted leg-002"
    );
}

void TestIgnoresMalformedIds()
{
    task::TaskDefinition definition;

    task::TaskStep malformedPrefix;
    malformedPrefix.id = "position-100";

    task::TaskStep malformedNumber;
    malformedNumber.id = "step-abc";

    task::TaskStep emptyNumber;
    emptyNumber.id = "step-";

    task::TaskStep valid;
    valid.id = "step-007";

    definition.steps = {
        malformedPrefix,
        malformedNumber,
        emptyNumber,
        valid
    };

    Require(
        taskcreator::TaskIdGenerator
            ::NextStepId(definition) ==
            "step-008",
        "Malformed IDs should be ignored"
    );
}

void TestIdsAbove999()
{
    task::TaskDefinition definition;

    task::TaskPoi poi;
    poi.id = "poi-999";

    definition.pois.push_back(poi);

    Require(
        taskcreator::TaskIdGenerator
            ::NextPoiId(definition) ==
            "poi-1000",
        "Generator should support IDs above 999"
    );
}

void TestDifferentEntityPrefixesAreIndependent()
{
    task::TaskDefinition definition;

    task::TaskPoi poi;
    poi.id = "poi-050";
    definition.pois.push_back(poi);

    task::SolutionPosition position;
    position.id = "pos-020";
    definition.solution.positions.push_back(position);

    Require(
        taskcreator::TaskIdGenerator
            ::NextPoiId(definition) ==
            "poi-051",
        "Unexpected next POI ID"
    );

    Require(
        taskcreator::TaskIdGenerator
            ::NextPositionId(definition) ==
            "pos-021",
        "Unexpected next position ID"
    );

    Require(
        taskcreator::TaskIdGenerator
            ::NextLegId(definition) ==
            "leg-001",
        "Leg IDs should be independent"
    );
}

}

int main()
{
    try {
        TestEmptyDefinition();
        TestUsesMaximumExistingNumber();
        TestDoesNotReuseDeletedId();
        TestIgnoresMalformedIds();
        TestIdsAbove999();
        TestDifferentEntityPrefixesAreIndependent();

        std::cout
            << "TaskIdGeneratorTest: PASS\n";

        return EXIT_SUCCESS;
    } catch (const std::exception& exception) {
        std::cerr
            << "TaskIdGeneratorTest: FAIL\n"
            << exception.what()
            << '\n';

        return EXIT_FAILURE;
    }
}
