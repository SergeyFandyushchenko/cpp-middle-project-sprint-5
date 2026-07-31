#pragma once

#include "geometry.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <expected>
#include <format>
#include <map>
#include <ranges>
#include <span>
#include <string>
#include <tuple>
#include <vector>

namespace geometry::triangulation {

inline constexpr double kGeometryEpsilon = 1e-10;

struct DelaunayTriangle {
    Point2D a, b, c;

    constexpr DelaunayTriangle(Point2D a, Point2D b, Point2D c) noexcept : a(a), b(b), c(c) {}

    [[nodiscard]] bool ContainsPoint(const Point2D &p) const noexcept {
        const double first = (b - a).Cross(p - a);
        const double second = (c - b).Cross(p - b);
        const double third = (a - c).Cross(p - c);

        const bool has_negative = first < -kGeometryEpsilon || second < -kGeometryEpsilon || third < -kGeometryEpsilon;
        const bool has_positive = first > kGeometryEpsilon || second > kGeometryEpsilon || third > kGeometryEpsilon;
        return !(has_negative && has_positive);
    }

    [[nodiscard]] Point2D Circumcenter() const noexcept {
        const double denominator = 2.0 * (a.x * (b.y - c.y) + b.x * (c.y - a.y) + c.x * (a.y - b.y));
        if (std::abs(denominator) <= kGeometryEpsilon) {
            return {(a.x + b.x + c.x) / 3.0, (a.y + b.y + c.y) / 3.0};
        }

        const double a_squared = a.x * a.x + a.y * a.y;
        const double b_squared = b.x * b.x + b.y * b.y;
        const double c_squared = c.x * c.x + c.y * c.y;

        const double x = (a_squared * (b.y - c.y) + b_squared * (c.y - a.y) + c_squared * (a.y - b.y)) / denominator;
        const double y = (a_squared * (c.x - b.x) + b_squared * (a.x - c.x) + c_squared * (b.x - a.x)) / denominator;
        return {x, y};
    }

    [[nodiscard]] double Circumradius() const noexcept { return Circumcenter().DistanceTo(a); }

    [[nodiscard]] bool CircumcircleContains(const Point2D &point) const noexcept {
        if (std::abs((b - a).Cross(c - a)) <= kGeometryEpsilon) {
            return false;
        }

        const Point2D center = Circumcenter();
        const Point2D point_offset = point - center;
        const Point2D vertex_offset = a - center;
        return point_offset.Dot(point_offset) <= vertex_offset.Dot(vertex_offset) + kGeometryEpsilon;
    }

    [[nodiscard]] bool SharesEdge(const DelaunayTriangle &other) const noexcept {
        const std::array this_points = {a, b, c};
        const std::array other_points = {other.a, other.b, other.c};

        std::size_t shared_count = 0;
        for (const Point2D &first : this_points) {
            if (std::ranges::any_of(other_points, [&first](const Point2D &second) {
                    return std::abs(first.x - second.x) <= kGeometryEpsilon &&
                           std::abs(first.y - second.y) <= kGeometryEpsilon;
                })) {
                ++shared_count;
            }
        }
        return shared_count == 2;
    }

    [[nodiscard]] std::vector<Point2D> vertices() const { return {a, b, c}; }
    [[nodiscard]] constexpr std::array<Point2D, 3> Vertices() const noexcept { return {a, b, c}; }
    [[nodiscard]] constexpr bool operator==(const DelaunayTriangle &other) const noexcept = default;
};

struct Edge {
    Point2D p1, p2;

    constexpr Edge(Point2D first, Point2D second) noexcept : p1(first), p2(second) {
        if (p2 < p1) {
            std::swap(p1, p2);
        }
    }

    [[nodiscard]] constexpr bool operator<(const Edge &other) const noexcept {
        return std::tie(p1.x, p1.y, p2.x, p2.y) < std::tie(other.p1.x, other.p1.y, other.p2.x, other.p2.y);
    }
    [[nodiscard]] constexpr bool operator==(const Edge &other) const noexcept = default;
};

namespace detail {

[[nodiscard]] inline bool IsDegenerate(const DelaunayTriangle &triangle) noexcept {
    return std::abs((triangle.b - triangle.a).Cross(triangle.c - triangle.a)) <= kGeometryEpsilon;
}

[[nodiscard]] inline bool HasVertex(const DelaunayTriangle &triangle, const Point2D &point) noexcept {
    return triangle.a == point || triangle.b == point || triangle.c == point;
}

[[nodiscard]] inline bool AreAllCollinear(std::span<const Point2D> points) noexcept {
    const Point2D first = points[0];
    const Point2D second = points[1];
    return std::ranges::all_of(points.subspan(2), [&](const Point2D &point) {
        return std::abs((second - first).Cross(point - first)) <= kGeometryEpsilon;
    });
}

}  // namespace detail

[[nodiscard]] inline std::expected<std::vector<DelaunayTriangle>, std::string>
DelaunayTriangulation(std::span<const Point2D> points) noexcept {
    try {
        if (points.size() < 3) {
            return std::unexpected("At least three points are required for triangulation.");
        }

        std::vector<Point2D> unique_points(points.begin(), points.end());
        std::ranges::sort(unique_points, [](const Point2D &left, const Point2D &right) { return left < right; });
        const auto unique_end = std::ranges::unique(unique_points).begin();
        unique_points.erase(unique_end, unique_points.end());

        if (unique_points.size() < 3) {
            return std::unexpected("At least three distinct points are required for triangulation.");
        }
        if (detail::AreAllCollinear(unique_points)) {
            return std::unexpected("At least three non-collinear points are required for triangulation.");
        }

        const auto [min_x, max_x] = std::ranges::minmax_element(unique_points, {}, &Point2D::x);
        const auto [min_y, max_y] = std::ranges::minmax_element(unique_points, {}, &Point2D::y);

        const double width = max_x->x - min_x->x;
        const double height = max_y->y - min_y->y;
        const double max_dimension = std::max(width, height);
        const Point2D center{(min_x->x + max_x->x) / 2.0, (min_y->y + max_y->y) / 2.0};

        const Point2D super_first{center.x - 20.0 * max_dimension, center.y - max_dimension};
        const Point2D super_second{center.x, center.y + 20.0 * max_dimension};
        const Point2D super_third{center.x + 20.0 * max_dimension, center.y - max_dimension};

        std::vector<DelaunayTriangle> triangles;
        triangles.emplace_back(super_first, super_second, super_third);

        for (const Point2D &point : unique_points) {
            std::vector<DelaunayTriangle> bad_triangles;
            for (const DelaunayTriangle &triangle : triangles) {
                if (triangle.CircumcircleContains(point)) {
                    bad_triangles.push_back(triangle);
                }
            }

            std::map<Edge, std::size_t> edge_occurrences;
            for (const DelaunayTriangle &triangle : bad_triangles) {
                ++edge_occurrences[Edge{triangle.a, triangle.b}];
                ++edge_occurrences[Edge{triangle.b, triangle.c}];
                ++edge_occurrences[Edge{triangle.c, triangle.a}];
            }

            std::erase_if(triangles, [&bad_triangles](const DelaunayTriangle &triangle) {
                return std::ranges::find(bad_triangles, triangle) != bad_triangles.end();
            });

            for (const auto &[edge, count] : edge_occurrences) {
                if (count != 1) {
                    continue;
                }
                const DelaunayTriangle new_triangle{edge.p1, edge.p2, point};
                if (!detail::IsDegenerate(new_triangle)) {
                    triangles.push_back(new_triangle);
                }
            }
        }

        std::erase_if(triangles, [&](const DelaunayTriangle &triangle) {
            return detail::HasVertex(triangle, super_first) || detail::HasVertex(triangle, super_second) ||
                   detail::HasVertex(triangle, super_third) || detail::IsDegenerate(triangle);
        });

        // Стабильный порядок нужен для воспроизводимых номеров на контрольном графике:
        // сначала нижние треугольники, затем верхние.
        std::ranges::sort(triangles, [](const DelaunayTriangle &left, const DelaunayTriangle &right) {
            const Point2D left_center = (left.a + left.b + left.c) / 3.0;
            const Point2D right_center = (right.a + right.b + right.c) / 3.0;
            return left_center.y < right_center.y ||
                   (left_center.y == right_center.y && left_center.x < right_center.x);
        });

        return triangles;
    } catch (const std::exception &error) {
        return std::unexpected(std::string{"Triangulation failed: "} + error.what());
    } catch (...) {
        return std::unexpected("Triangulation failed: unknown error.");
    }
}

}  // namespace geometry::triangulation

template <>
struct std::formatter<geometry::triangulation::DelaunayTriangle> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

    template <typename FormatContext>
    auto format(const geometry::triangulation::DelaunayTriangle &t, FormatContext &ctx) const {
        return std::format_to(ctx.out(), "DelaunayTriangle({}, {}, {})", t.a, t.b, t.c);
    }
};
