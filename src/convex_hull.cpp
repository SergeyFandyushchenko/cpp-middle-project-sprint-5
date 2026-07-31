#include "convex_hull.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <ranges>
#include <string>

namespace geometry::convex_hull {

inline constexpr double kEpsilon = 1e-10;

[[nodiscard]] double SquaredDistance(const Point2D &first, const Point2D &second) noexcept {
    const Point2D difference = first - second;
    return difference.Dot(difference);
}

[[nodiscard]] double CrossProduct(Point2D p1, Point2D middle, Point2D p2) noexcept {
    return (middle - p1).Cross(p2 - p1);
}

std::expected<std::vector<Point2D>, std::string> GrahamScan(std::span<Point2D> points) noexcept {
    try {
        if (points.size() < 3) {
            return std::unexpected("At least three points are required for convex hull.");
        }

        const auto pivot_iterator = std::ranges::min_element(points, [](const Point2D &left, const Point2D &right) {
            return left.y < right.y || (left.y == right.y && left.x < right.x);
        });
        std::ranges::iter_swap(points.begin(), pivot_iterator);
        const Point2D pivot = points.front();

        std::ranges::sort(points.subspan(1), [&pivot](const Point2D &left, const Point2D &right) {
            const double turn = CrossProduct(pivot, left, right);
            if (std::abs(turn) <= kEpsilon) {
                return SquaredDistance(pivot, left) < SquaredDistance(pivot, right);
            }
            return turn > 0.0;
        });

        std::vector<Point2D> ordered_points;
        ordered_points.reserve(points.size());
        for (const Point2D &point : points) {
            if (ordered_points.empty() || point != ordered_points.back()) {
                ordered_points.push_back(point);
            }
        }

        if (ordered_points.size() == 1) {
            return ordered_points;
        }
        if (ordered_points.size() == 2) {
            return ordered_points;
        }

        StackForGrahamScan hull;
        hull.Push(ordered_points[0]);
        hull.Push(ordered_points[1]);

        for (const Point2D &point : ordered_points | std::views::drop(2)) {
            while (hull.Size() >= 2 && CrossProduct(hull.NextToTop(), hull.Top(), point) <= kEpsilon) {
                hull.Pop();
            }
            hull.Push(point);
        }

        return hull.Extract();
    } catch (const std::exception &error) {
        return std::unexpected(std::string{"Failed to build convex hull: "} + error.what());
    } catch (...) {
        return std::unexpected("Failed to build convex hull: unknown error.");
    }
}

}  // namespace geometry::convex_hull
