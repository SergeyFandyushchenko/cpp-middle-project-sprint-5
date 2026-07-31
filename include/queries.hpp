#pragma once

#include "geometry.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <ranges>
#include <span>
#include <variant>
#include <vector>

namespace geometry::queries {

namespace detail {

inline constexpr double kEpsilon = 1e-10;

[[nodiscard]] inline double DistanceToSegment(const Point2D &point, const Line &line) noexcept {
    const Point2D direction = line.end - line.start;
    const double length_squared = direction.Dot(direction);
    if (length_squared <= kEpsilon) {
        return point.DistanceTo(line.start);
    }

    const double parameter = std::clamp((point - line.start).Dot(direction) / length_squared, 0.0, 1.0);
    return point.DistanceTo(line.start + direction * parameter);
}

[[nodiscard]] inline double DistanceToClosedPolyline(const Point2D &point, std::span<const Point2D> vertices) noexcept {
    if (vertices.empty()) {
        return std::numeric_limits<double>::infinity();
    }
    if (vertices.size() == 1) {
        return point.DistanceTo(vertices.front());
    }

    double min_distance = std::numeric_limits<double>::infinity();
    for (const auto index : std::views::iota(std::size_t{0}, vertices.size())) {
        const Line edge{vertices[index], vertices[(index + 1) % vertices.size()]};
        min_distance = std::min(min_distance, DistanceToSegment(point, edge));
    }
    return min_distance;
}

[[nodiscard]] inline double Orientation(const Point2D &first, const Point2D &second, const Point2D &third) noexcept {
    return (second - first).Cross(third - first);
}

[[nodiscard]] inline bool PointOnSegment(const Point2D &point, const Line &line) noexcept {
    if (std::abs(Orientation(line.start, line.end, point)) > kEpsilon) {
        return false;
    }
    return point.x >= std::min(line.start.x, line.end.x) - kEpsilon &&
           point.x <= std::max(line.start.x, line.end.x) + kEpsilon &&
           point.y >= std::min(line.start.y, line.end.y) - kEpsilon &&
           point.y <= std::max(line.start.y, line.end.y) + kEpsilon;
}

[[nodiscard]] inline bool SegmentsIntersect(const Line &first, const Line &second) noexcept {
    const double o1 = Orientation(first.start, first.end, second.start);
    const double o2 = Orientation(first.start, first.end, second.end);
    const double o3 = Orientation(second.start, second.end, first.start);
    const double o4 = Orientation(second.start, second.end, first.end);

    const bool proper_intersection = ((o1 > kEpsilon && o2 < -kEpsilon) || (o1 < -kEpsilon && o2 > kEpsilon)) &&
                                     ((o3 > kEpsilon && o4 < -kEpsilon) || (o3 < -kEpsilon && o4 > kEpsilon));
    if (proper_intersection) {
        return true;
    }

    return (std::abs(o1) <= kEpsilon && PointOnSegment(second.start, first)) ||
           (std::abs(o2) <= kEpsilon && PointOnSegment(second.end, first)) ||
           (std::abs(o3) <= kEpsilon && PointOnSegment(first.start, second)) ||
           (std::abs(o4) <= kEpsilon && PointOnSegment(first.end, second));
}

[[nodiscard]] inline bool PointInPolygon(const Point2D &point, std::span<const Point2D> vertices) noexcept {
    if (vertices.size() < 3) {
        return false;
    }

    bool inside = false;
    std::size_t previous = vertices.size() - 1;
    for (std::size_t current = 0; current < vertices.size(); previous = current++) {
        const Point2D &a = vertices[previous];
        const Point2D &b = vertices[current];
        if (PointOnSegment(point, Line{a, b})) {
            return true;
        }

        const bool crosses_horizontal_ray = (a.y > point.y) != (b.y > point.y);
        if (crosses_horizontal_ray) {
            const double intersection_x = (b.x - a.x) * (point.y - a.y) / (b.y - a.y) + a.x;
            if (point.x < intersection_x) {
                inside = !inside;
            }
        }
    }
    return inside;
}

}  // namespace detail

template <class... Ts>
struct Multilambda : Ts... {
    using Ts::operator()...;
};

template <class... Ts>
Multilambda(Ts...) -> Multilambda<Ts...>;

struct PointToShapeDistanceVisitor {
    Point2D point;

    explicit constexpr PointToShapeDistanceVisitor(const Point2D &p) noexcept : point(p) {}

    [[nodiscard]] double operator()(const Line &line) const noexcept { return detail::DistanceToSegment(point, line); }

    [[nodiscard]] double operator()(const Triangle &triangle) const noexcept {
        const auto vertices = triangle.Vertices();
        return detail::DistanceToClosedPolyline(point, vertices);
    }

    [[nodiscard]] double operator()(const Rectangle &rect) const noexcept {
        const auto vertices = rect.Vertices();
        return detail::DistanceToClosedPolyline(point, vertices);
    }

    [[nodiscard]] double operator()(const RegularPolygon &polygon) const {
        const auto vertices = polygon.Vertices();
        return detail::DistanceToClosedPolyline(point, vertices);
    }

    [[nodiscard]] double operator()(const Circle &circle) const noexcept {
        return std::max(0.0, point.DistanceTo(circle.center_p) - circle.radius);
    }

    [[nodiscard]] double operator()(const Polygon &polygon) const noexcept {
        return detail::DistanceToClosedPolyline(point, polygon.Vertices());
    }
};

// Оставлен как совместимое имя для кода, который использовал посетитель из шаблона.
using DistanceVisitor = PointToShapeDistanceVisitor;

struct PointInShapeVisitor {
    Point2D point;

    explicit constexpr PointInShapeVisitor(const Point2D &p) noexcept : point(p) {}

    [[nodiscard]] bool operator()(const Line &line) const noexcept { return detail::PointOnSegment(point, line); }

    [[nodiscard]] bool operator()(const Triangle &triangle) const noexcept {
        const double first = detail::Orientation(triangle.a, triangle.b, point);
        const double second = detail::Orientation(triangle.b, triangle.c, point);
        const double third = detail::Orientation(triangle.c, triangle.a, point);

        const bool has_negative = first < -detail::kEpsilon || second < -detail::kEpsilon || third < -detail::kEpsilon;
        const bool has_positive = first > detail::kEpsilon || second > detail::kEpsilon || third > detail::kEpsilon;
        return !(has_negative && has_positive);
    }

    [[nodiscard]] bool operator()(const Rectangle &rect) const noexcept {
        const BoundingBox box = rect.BoundBox();
        return point.x >= box.min_x - detail::kEpsilon && point.x <= box.max_x + detail::kEpsilon &&
               point.y >= box.min_y - detail::kEpsilon && point.y <= box.max_y + detail::kEpsilon;
    }

    [[nodiscard]] bool operator()(const RegularPolygon &polygon) const {
        const auto vertices = polygon.Vertices();
        return detail::PointInPolygon(point, vertices);
    }

    [[nodiscard]] bool operator()(const Circle &circle) const noexcept {
        return point.DistanceTo(circle.center_p) <= circle.radius + detail::kEpsilon;
    }

    [[nodiscard]] bool operator()(const Polygon &polygon) const noexcept {
        return detail::PointInPolygon(point, polygon.Vertices());
    }
};

struct ShapeToShapeDistanceVisitor {
    [[nodiscard]] std::optional<double> operator()(const Circle &c1, const Circle &c2) const noexcept {
        return std::max(0.0, c1.center_p.DistanceTo(c2.center_p) - c1.radius - c2.radius);
    }

    [[nodiscard]] std::optional<double> operator()(const Line &l1, const Line &l2) const noexcept {
        if (detail::SegmentsIntersect(l1, l2)) {
            return 0.0;
        }

        const std::array distances = {detail::DistanceToSegment(l1.start, l2), detail::DistanceToSegment(l1.end, l2),
                                      detail::DistanceToSegment(l2.start, l1), detail::DistanceToSegment(l2.end, l1)};
        return *std::ranges::min_element(distances);
    }

    template <typename T, typename U>
    [[nodiscard]] std::optional<double> operator()(const T &, const U &) const noexcept {
        return std::nullopt;
    }
};

/*
 * Функции-помощники
 */
[[nodiscard]] inline double DistanceToPoint(const Shape &shape, const Point2D &point) {
    return std::visit(PointToShapeDistanceVisitor{point}, shape);
}

[[nodiscard]] inline BoundingBox GetBoundBox(const Shape &shape) {
    return std::visit([](const auto &value) { return value.BoundBox(); }, shape);
}

[[nodiscard]] inline double GetHeight(const Shape &shape) {
    return std::visit([](const auto &value) { return value.Height(); }, shape);
}

[[nodiscard]] inline bool BoundingBoxesOverlap(const Shape &shape1, const Shape &shape2) {
    return GetBoundBox(shape1).Overlaps(GetBoundBox(shape2));
}

[[nodiscard]] inline std::optional<double> DistanceBetweenShapes(const Shape &shape1, const Shape &shape2) {
    return std::visit(ShapeToShapeDistanceVisitor{}, shape1, shape2);
}

}  // namespace geometry::queries
