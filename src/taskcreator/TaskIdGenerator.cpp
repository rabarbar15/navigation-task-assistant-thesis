#include "taskcreator/TaskIdGenerator.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace taskcreator {

namespace {

bool TryParseIdNumber(
    const std::string& id,
    const std::string& prefix,
    unsigned long long* result
)
{
    if (!result) {
        return false;
    }

    if (id.size() <= prefix.size()) {
        return false;
    }

    if (id.compare(
            0,
            prefix.size(),
            prefix
        ) != 0) {

        return false;
    }

    const std::string numberPart =
        id.substr(prefix.size());

    if (numberPart.empty()) {
        return false;
    }

    for (const unsigned char character : numberPart) {
        if (!std::isdigit(character)) {
            return false;
        }
    }

    try {
        std::size_t parsedCharacterCount = 0;

        const unsigned long long parsedValue =
            std::stoull(
                numberPart,
                &parsedCharacterCount,
                10
            );

        if (parsedCharacterCount !=
            numberPart.size()) {

            return false;
        }

        *result = parsedValue;
        return true;
    } catch (...) {
        return false;
    }
}

std::string FormatId(
    const std::string& prefix,
    unsigned long long number
)
{
    std::ostringstream stream;

    stream
        << prefix
        << std::setfill('0')
        << std::setw(3)
        << number;

    return stream.str();
}

std::string NextId(
    const std::vector<std::string>& existingIds,
    const std::string& prefix
)
{
    unsigned long long maximumNumber = 0;

    for (const std::string& id : existingIds) {
        unsigned long long parsedNumber = 0;

        if (!TryParseIdNumber(
                id,
                prefix,
                &parsedNumber
            )) {

            continue;
        }

        maximumNumber =
            std::max(
                maximumNumber,
                parsedNumber
            );
    }

    if (maximumNumber ==
        std::numeric_limits<
            unsigned long long
        >::max()) {

        return std::string();
    }

    return FormatId(
        prefix,
        maximumNumber + 1
    );
}

}

std::string TaskIdGenerator::NextPoiId(
    const task::TaskDefinition& definition
)
{
    std::vector<std::string> ids;

    ids.reserve(
        definition.pois.size()
    );

    for (const task::TaskPoi& poi :
         definition.pois) {

        ids.push_back(poi.id);
    }

    return NextId(
        ids,
        "poi-"
    );
}

std::string TaskIdGenerator::NextPositionId(
    const task::TaskDefinition& definition
)
{
    std::vector<std::string> ids;

    ids.reserve(
        definition.solution.positions.size()
    );

    for (const task::SolutionPosition& position :
         definition.solution.positions) {

        ids.push_back(position.id);
    }

    return NextId(
        ids,
        "pos-"
    );
}

std::string TaskIdGenerator::NextLegId(
    const task::TaskDefinition& definition
)
{
    std::vector<std::string> ids;

    ids.reserve(
        definition.solution.legs.size()
    );

    for (const task::SolutionLeg& leg :
         definition.solution.legs) {

        ids.push_back(leg.id);
    }

    return NextId(
        ids,
        "leg-"
    );
}

std::string TaskIdGenerator::NextStepId(
    const task::TaskDefinition& definition
)
{
    std::vector<std::string> ids;

    ids.reserve(
        definition.steps.size()
    );

    for (const task::TaskStep& step :
         definition.steps) {

        ids.push_back(step.id);
    }

    return NextId(
        ids,
        "step-"
    );
}

}
