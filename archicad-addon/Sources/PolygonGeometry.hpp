#pragma once

#include "CommandBase.hpp"

#include <vector>

// 1 mm, the same as IsSame2DCoordinate: closer than this to an edge is "on" it.
constexpr double ZoneBoundaryTolerance = 0.001;

enum class RingPosition {
    Outside,
    OnBoundary,
    Inside
};

double SquaredDistance (const API_Coord& a, const API_Coord& b);

// Whether p is within ZoneBoundaryTolerance of the segment from a to b.
bool IsPointOnSegment (const API_Coord& p, const API_Coord& a, const API_Coord& b);

// Where p lies against a closed ring of points (the last point joins the first; a ring that repeats
// its first point at the end gives the same answer): on its boundary within ZoneBoundaryTolerance,
// else inside or outside by the even-odd rule.
RingPosition GetRingPosition (const std::vector<API_Coord>& ring, const API_Coord& p);
