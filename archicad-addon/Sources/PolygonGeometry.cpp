#include "PolygonGeometry.hpp"

#include <algorithm>

double SquaredDistance (const API_Coord& a, const API_Coord& b)
{
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

bool IsPointOnSegment (const API_Coord& p, const API_Coord& a, const API_Coord& b)
{
    const double abx = b.x - a.x;
    const double aby = b.y - a.y;
    const double lengthSquared = abx * abx + aby * aby;
    double t = 0.0;
    if (lengthSquared > 0.0) {
        t = ((p.x - a.x) * abx + (p.y - a.y) * aby) / lengthSquared;
        t = std::max (0.0, std::min (1.0, t));
    }
    const API_Coord closest = { a.x + t * abx, a.y + t * aby };
    return SquaredDistance (p, closest) <= ZoneBoundaryTolerance * ZoneBoundaryTolerance;
}

RingPosition GetRingPosition (const std::vector<API_Coord>& ring, const API_Coord& p)
{
    const size_t n = ring.size ();
    if (n < 3) {
        return RingPosition::Outside;
    }
    bool inside = false;
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        const API_Coord& a = ring[j];
        const API_Coord& b = ring[i];
        if (IsPointOnSegment (p, a, b)) {
            return RingPosition::OnBoundary;
        }
        // Even-odd rule: count the edges crossed by the ray from p towards +x.
        if ((a.y > p.y) != (b.y > p.y)) {
            const double xAtP = a.x + (p.y - a.y) * (b.x - a.x) / (b.y - a.y);
            if (xAtP > p.x) {
                inside = !inside;
            }
        }
    }
    return inside ? RingPosition::Inside : RingPosition::Outside;
}
