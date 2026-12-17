#include "geo.h"
#include <cmath>

double haversine_m(double lat1, double lon1, double lat2, double lon2) {
    constexpr double R = 6371000.0, D = M_PI / 180.0;
    double dlat = (lat2 - lat1) * D, dlon = (lon2 - lon1) * D;
    double a = std::sin(dlat / 2) * std::sin(dlat / 2) +
               std::cos(lat1 * D) * std::cos(lat2 * D) * std::sin(dlon / 2) * std::sin(dlon / 2);
    return 2 * R * std::asin(std::sqrt(a));
}
