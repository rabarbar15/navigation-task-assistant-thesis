#pragma once

#include "GeoPoint.h"

namespace task {

class NavigationEngine {
public:
    static GeoPoint ProjectPosition(const GeoPoint& start,
                                    double courseDeg,
                                    double distanceNm);

    static GeoPoint ProjectRhumbPosition(const GeoPoint& start,
                                         double courseDeg,
                                         double distanceNm);

    static double DistanceNm(const GeoPoint& a,
                             const GeoPoint& b);

    static double BearingDeg(const GeoPoint& from,
                             const GeoPoint& to);

    static double RhumbDistanceNm(
        const GeoPoint& from,
        const GeoPoint& to
    );

    static double RhumbBearingDeg(
        const GeoPoint& from,
        const GeoPoint& to
    );
};

} // namespace task