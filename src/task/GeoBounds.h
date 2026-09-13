#pragma once

#include "navigation/GeoPoint.h"

namespace task {

struct GeoBounds {
    double northLatDeg = 0.0;
    double southLatDeg = 0.0;
    double westLonDeg = 0.0;
    double eastLonDeg = 0.0;

    double marginTopNm = 0.0;
    double marginBottomNm = 0.0;
    double marginLeftNm = 0.0;
    double marginRightNm = 0.0;

    bool isValid = false;

    GeoPoint Center() const
    {
        return GeoPoint(
            (northLatDeg + southLatDeg) / 2.0,
            (westLonDeg + eastLonDeg) / 2.0
        );
    }

    bool Contains(const GeoPoint& point) const
    {
        if (!isValid) {
            return true;
        }

        return point.lat <= northLatDeg &&
               point.lat >= southLatDeg &&
               point.lon >= westLonDeg &&
               point.lon <= eastLonDeg;
    }
};

} // namespace task