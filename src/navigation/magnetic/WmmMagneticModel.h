#pragma once

namespace task {
namespace magnetic {

struct WmmMagneticModelResult {
    bool valid = false;

    double declinationDeg = 0.0;

    double annualChangeDegPerYear = 0.0;
};

class WmmMagneticModel {
public:
    /*
     * Calculates WMM magnetic declination at sea level.
     *
     * latitudeDeg:
     *   geodetic latitude in degrees
     *
     * longitudeDeg:
     *   longitude in degrees; values outside [-180, 180]
     *   are normalized
     *
     * decimalYear:
     *   e.g. 2025.0 or 2027.5
     */
    static WmmMagneticModelResult Calculate(
        double latitudeDeg,
        double longitudeDeg,
        double decimalYear
    );
};

} // namespace magnetic
} // namespace task
