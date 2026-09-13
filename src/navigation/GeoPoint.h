#pragma once

namespace task {

struct GeoPoint {
    double lat = 0.0;
    double lon = 0.0;

    GeoPoint() = default;

    GeoPoint(double latitude, double longitude)
        : lat(latitude),
          lon(longitude)
    {
    }
};

} // namespace task