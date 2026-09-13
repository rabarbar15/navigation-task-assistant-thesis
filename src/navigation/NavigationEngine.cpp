#include "navigation/NavigationEngine.h"

#include <cmath>

namespace task {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kEarthRadiusNm = 3440.065;

double DegToRad(double deg)
{
    return deg * kPi / 180.0;
}

double RadToDeg(double rad)
{
    return rad * 180.0 / kPi;
}

double NormalizeLon(double lonDeg)
{
    double lon = std::fmod(lonDeg + 540.0, 360.0);

    if (lon < 0.0) {
        lon += 360.0;
    }

    return lon - 180.0;
}

double NormalizeBearing(double bearingDeg)
{
    double bearing = std::fmod(bearingDeg, 360.0);

    if (bearing < 0.0) {
        bearing += 360.0;
    }

    return bearing;
}

}

GeoPoint NavigationEngine::ProjectPosition(const GeoPoint& start,
                                           double courseDeg,
                                           double distanceNm)
{
    const double lat1 = DegToRad(start.lat);
    const double lon1 = DegToRad(start.lon);
    const double bearing = DegToRad(courseDeg);

    const double angularDistance = distanceNm / kEarthRadiusNm;

    const double sinLat1 = std::sin(lat1);
    const double cosLat1 = std::cos(lat1);
    const double sinAngular = std::sin(angularDistance);
    const double cosAngular = std::cos(angularDistance);

    const double lat2 = std::asin(
        sinLat1 * cosAngular +
        cosLat1 * sinAngular * std::cos(bearing)
    );

    const double lon2 = lon1 + std::atan2(
        std::sin(bearing) * sinAngular * cosLat1,
        cosAngular - sinLat1 * std::sin(lat2)
    );

    GeoPoint result;
    result.lat = RadToDeg(lat2);
    result.lon = NormalizeLon(RadToDeg(lon2));

    return result;
}

double NavigationEngine::DistanceNm(const GeoPoint& a,
                                    const GeoPoint& b)
{
    const double lat1 = DegToRad(a.lat);
    const double lon1 = DegToRad(a.lon);
    const double lat2 = DegToRad(b.lat);
    const double lon2 = DegToRad(b.lon);

    const double dLat = lat2 - lat1;
    const double dLon = lon2 - lon1;

    const double sinHalfLat = std::sin(dLat / 2.0);
    const double sinHalfLon = std::sin(dLon / 2.0);

    const double h =
        sinHalfLat * sinHalfLat +
        std::cos(lat1) * std::cos(lat2) *
        sinHalfLon * sinHalfLon;

    const double angularDistance =
        2.0 * std::atan2(std::sqrt(h), std::sqrt(1.0 - h));

    return kEarthRadiusNm * angularDistance;
}

double NavigationEngine::BearingDeg(const GeoPoint& from,
                                    const GeoPoint& to)
{
    const double lat1 = DegToRad(from.lat);
    const double lat2 = DegToRad(to.lat);
    const double dLon = DegToRad(to.lon - from.lon);

    const double y = std::sin(dLon) * std::cos(lat2);

    const double x =
        std::cos(lat1) * std::sin(lat2) -
        std::sin(lat1) * std::cos(lat2) * std::cos(dLon);

    const double bearingRad = std::atan2(y, x);
    const double bearingDeg = RadToDeg(bearingRad);

    return NormalizeBearing(bearingDeg);
}

double NavigationEngine::RhumbDistanceNm(
    const GeoPoint& from,
    const GeoPoint& to
)
{
    const double lat1 = DegToRad(from.lat);
    const double lat2 = DegToRad(to.lat);

    const double dLat =
        lat2 - lat1;

    double dLon =
        DegToRad(to.lon - from.lon);

    if (std::fabs(dLon) > kPi) {
        dLon =
            dLon > 0.0
                ? -(2.0 * kPi - dLon)
                : 2.0 * kPi + dLon;
    }

    const double dPsi =
        std::log(
            std::tan(
                lat2 / 2.0 + kPi / 4.0
            ) /
            std::tan(
                lat1 / 2.0 + kPi / 4.0
            )
        );

    const double q =
        std::fabs(dPsi) > 1e-12
            ? dLat / dPsi
            : std::cos(lat1);

    const double angularDistance =
        std::sqrt(
            dLat * dLat +
            q * q * dLon * dLon
        );

    return kEarthRadiusNm *
        angularDistance;
}

double NavigationEngine::RhumbBearingDeg(
    const GeoPoint& from,
    const GeoPoint& to
)
{
    const double lat1 = DegToRad(from.lat);
    const double lat2 = DegToRad(to.lat);

    double dLon =
        DegToRad(to.lon - from.lon);

    if (std::fabs(dLon) > kPi) {
        dLon =
            dLon > 0.0
                ? -(2.0 * kPi - dLon)
                : 2.0 * kPi + dLon;
    }

    const double dPsi =
        std::log(
            std::tan(
                lat2 / 2.0 + kPi / 4.0
            ) /
            std::tan(
                lat1 / 2.0 + kPi / 4.0
            )
        );

    const double bearingRad =
        std::atan2(
            dLon,
            dPsi
        );

    return NormalizeBearing(
        RadToDeg(bearingRad)
    );
}

GeoPoint NavigationEngine::ProjectRhumbPosition(const GeoPoint& start,
                                                double courseDeg,
                                                double distanceNm)
{
    const double lat1 = DegToRad(start.lat);
    const double lon1 = DegToRad(start.lon);
    const double bearing = DegToRad(courseDeg);

    const double angularDistance = distanceNm / kEarthRadiusNm;

    const double dLat = angularDistance * std::cos(bearing);
    double lat2 = lat1 + dLat;

    if (lat2 > kPi / 2.0) {
        lat2 = kPi - lat2;
    } else if (lat2 < -kPi / 2.0) {
        lat2 = -kPi - lat2;
    }

    const double tanLat2 = std::tan(lat2 / 2.0 + kPi / 4.0);
    const double tanLat1 = std::tan(lat1 / 2.0 + kPi / 4.0);

    const double dPsi = std::log(tanLat2 / tanLat1);

    double q = 0.0;

    if (std::fabs(dPsi) > 1e-12) {
        q = dLat / dPsi;
    } else {
        q = std::cos(lat1);
    }

    const double dLon = angularDistance * std::sin(bearing) / q;

    GeoPoint result;
    result.lat = RadToDeg(lat2);
    result.lon = NormalizeLon(RadToDeg(lon1 + dLon));

    return result;
}

}
