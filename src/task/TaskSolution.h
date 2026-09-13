#pragma once

#include "navigation/GeoPoint.h"

#include <string>
#include <vector>
#include <wx/string.h>
#include "navigation/NavigationEngine.h"

namespace task {

struct SolutionPosition {
    std::string id;
    wxString label;
    GeoPoint point;
    bool isValid = false;
    double logNm = 0.0;
    bool hasLogNm = false;
};

struct SolutionLeg {
    std::string id;

    std::string fromPositionId;
    std::string toPositionId;

    double courseOverGroundDeg = 0.0;
    double distanceNm = 0.0;

    bool hasCourseOverGroundDeg = false;
    bool hasDistanceNm = false;

    bool isValid = false;
};

struct TaskSolution {
    wxString comment;
    bool hasComment = false;
    
    std::vector<SolutionPosition> positions;
    std::vector<SolutionLeg> legs;

    const SolutionPosition* FindPositionById(const std::string& id) const
    {
        for (const auto& position : positions) {
            if (position.id == id && position.isValid) {
                return &position;
            }
        }

        return nullptr;
    }

    const SolutionLeg* FindLegById(const std::string& id) const
    {
        for (const auto& leg : legs) {
            if (leg.id == id && leg.isValid) {
                return &leg;
            }
        }

        return nullptr;
    }

    static TaskSolution DemoFirstLegSolution()
    {
        TaskSolution solution;

        SolutionPosition start;
        start.id = "pos-001";
        start.label = wxString::FromUTF8("PZ 0848");

        // From the real paper task:
        // 55°40.1'N 010°06.4'E
        start.point = GeoPoint(
            55.0 + 40.1 / 60.0,
            10.0 + 6.4 / 60.0
        );

        start.isValid = true;
        solution.positions.push_back(start);

        SolutionPosition end;
        end.id = "pos-002";
        end.label = wxString::FromUTF8("PZ after 15.5 Mm");

        // Temporary expected result for KR 066° / 15.5 Mm
        // calculated as rhumb-line projection from pos-001.
        end.point = NavigationEngine::ProjectRhumbPosition(
            start.point,
            66.0,
            15.5
        );
        end.isValid = true;
        solution.positions.push_back(end);

        SolutionLeg leg;
        leg.id = "leg-001";
        leg.fromPositionId = "pos-001";
        leg.toPositionId = "pos-002";

        leg.courseOverGroundDeg = 66.0;
        leg.distanceNm = 15.5;

        leg.hasCourseOverGroundDeg = true;
        leg.hasDistanceNm = true;

        leg.isValid = true;
        solution.legs.push_back(leg);

        SolutionPosition secondEnd;
        secondEnd.id = "pos-003";
        secondEnd.label = wxString::FromUTF8("PZ after second leg");
        secondEnd.point = NavigationEngine::ProjectRhumbPosition(
            end.point,
            90.0,
            5.0
        );
        secondEnd.isValid = true;
        solution.positions.push_back(secondEnd);

        SolutionLeg secondLeg;
        secondLeg.id = "leg-002";
        secondLeg.fromPositionId = "pos-002";
        secondLeg.toPositionId = "pos-003";
        secondLeg.courseOverGroundDeg = 90.0;
        secondLeg.distanceNm = 5.0;
        secondLeg.hasCourseOverGroundDeg = true;
        secondLeg.hasDistanceNm = true;
        secondLeg.isValid = true;
        solution.legs.push_back(secondLeg);

        return solution;
    }
};

} // namespace task