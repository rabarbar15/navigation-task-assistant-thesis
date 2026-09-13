#pragma once

#include <vector>
#include <wx/string.h>

namespace task {

struct TaskTimezone {
    wxString name;
    wxString offset;
    bool isValid = false;
};

struct MagneticVariationEntry {
    double baseDeg = 0.0;
    int baseYear = 0;
    double annualChangeDeg = 0.0;

    double lat = 0.0;
    double lon = 0.0;
    double rangeNm = 0.0;

    bool isValid = false;
};

struct CompassDeviationEntry {
    double headingDeg = 0.0;
    double deviationDeg = 0.0;
};

struct LeewayRange {
    double minDeg = 0.0;
    double maxDeg = 0.0;
    double valueDeg = 0.0;
    bool isValid = false;
};

struct LeewayData {
    LeewayRange closeHauled;
    LeewayRange beamReach;
    LeewayRange broadReach;
    LeewayRange running;

    bool HasData() const
    {
        return closeHauled.isValid ||
               beamReach.isValid ||
               broadReach.isValid ||
               running.isValid;
    }
};

struct TaskNavigationData {
    TaskTimezone timezone;

    std::vector<MagneticVariationEntry>
        magneticVariationList;

    std::vector<CompassDeviationEntry>
        compassDeviationTable;

    LeewayData leeway;

    bool HasMagneticVariationList() const
    {
        return !magneticVariationList.empty();
    }

    bool HasCompassDeviationTable() const
    {
        return !compassDeviationTable.empty();
    }

    bool HasAnyData() const
    {
        return timezone.isValid ||
               HasMagneticVariationList() ||
               HasCompassDeviationTable() ||
               leeway.HasData();
    }
};

}