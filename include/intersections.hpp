#pragma once

#include "geometry.hpp"

#include <cmath>
#include <optional>

namespace geometry::intersections {

/*
 * Класс для поиска пересечений между двумя фигурами
 *
 * Требуется организовать возможность нахождения пересечений только для следующих комбинаций фигур:
 *    - Line   & Line
 *    - Line   & Circle
 *    - Circle & Circle
 *
 * Для всех остальных требуется выбросить исключение std::logic_error
 */
class IntersectionVisitor {
public:
    // Line & Line
    [[nodiscard]] std::optional<Point2D> operator()(const Line &l1, const Line &l2) const noexcept {
        return GetLineLineIntersection(l1, l2);
    }
    // Line & Circle
    [[nodiscard]] std::optional<Point2D> operator()(const Line &line, const Circle &circle) const noexcept {
        return GetLineCircleIntersection(line, circle);
    }
    // Circle & Line
    [[nodiscard]] std::optional<Point2D> operator()(const Circle &circle, const Line &line) const noexcept {
        return GetLineCircleIntersection(line, circle);
    }
    // Circle & Circle
    [[nodiscard]] std::optional<Point2D> operator()(const Circle &c1, const Circle &c2) const noexcept {
        return GetCircleCircleIntersection(c1, c2);
    }

    // Все остальные комбинации
    template <typename T, typename U>
    [[nodiscard]] std::optional<Point2D> operator()(const T &, const U &) const {
        throw std::logic_error("Intersection not supported for these shape types");
    }

private:
    static constexpr double kEpsilon = 1e-10;

    [[nodiscard]] static bool IsPointOnSegment(const Point2D &point, const Line &line) noexcept {
        const Point2D direction = line.end - line.start;
        const Point2D offset = point - line.start;
        if (std::abs(direction.Cross(offset)) > kEpsilon) {
            return false;
        }

        const double projection = offset.Dot(direction);
        return projection >= -kEpsilon && projection <= direction.Dot(direction) + kEpsilon;
    }

    [[nodiscard]] static std::optional<Point2D> GetLineLineIntersection(const Line &l1, const Line &l2) noexcept {
        const Point2D first_direction = l1.end - l1.start;
        const Point2D second_direction = l2.end - l2.start;
        const double first_length_squared = first_direction.Dot(first_direction);
        const double second_length_squared = second_direction.Dot(second_direction);

        if (first_length_squared <= kEpsilon && second_length_squared <= kEpsilon) {
            return l1.start.DistanceTo(l2.start) <= kEpsilon ? std::optional<Point2D>{l1.start} : std::nullopt;
        }
        if (first_length_squared <= kEpsilon) {
            return IsPointOnSegment(l1.start, l2) ? std::optional<Point2D>{l1.start} : std::nullopt;
        }
        if (second_length_squared <= kEpsilon) {
            return IsPointOnSegment(l2.start, l1) ? std::optional<Point2D>{l2.start} : std::nullopt;
        }

        const Point2D starts_difference = l2.start - l1.start;
        const double directions_cross = first_direction.Cross(second_direction);

        if (std::abs(directions_cross) <= kEpsilon) {
            if (std::abs(starts_difference.Cross(first_direction)) > kEpsilon) {
                return std::nullopt;
            }

            // Коллинеарные отрезки могут иметь бесконечно много общих точек. В этом случае
            // возвращаем первую общую конечную точку, если она есть, иначе начало области перекрытия.
            for (const Point2D endpoint : {l1.start, l1.end, l2.start, l2.end}) {
                if (IsPointOnSegment(endpoint, l1) && IsPointOnSegment(endpoint, l2)) {
                    return endpoint;
                }
            }
            return std::nullopt;
        }

        const double first_parameter = starts_difference.Cross(second_direction) / directions_cross;
        const double second_parameter = starts_difference.Cross(first_direction) / directions_cross;

        if (first_parameter < -kEpsilon || first_parameter > 1.0 + kEpsilon || second_parameter < -kEpsilon ||
            second_parameter > 1.0 + kEpsilon) {
            return std::nullopt;
        }

        return l1.start + first_direction * std::clamp(first_parameter, 0.0, 1.0);
    }

    [[nodiscard]] static std::optional<Point2D> GetLineCircleIntersection(const Line &line,
                                                                          const Circle &circle) noexcept {
        const Point2D direction = line.end - line.start;
        const Point2D from_center = line.start - circle.center_p;
        const double a = direction.Dot(direction);
        const double radius_squared = circle.radius * circle.radius;

        if (a <= kEpsilon) {
            return std::abs(from_center.Dot(from_center) - radius_squared) <= kEpsilon
                       ? std::optional<Point2D>{line.start}
                       : std::nullopt;
        }

        const double b = 2.0 * from_center.Dot(direction);
        const double c = from_center.Dot(from_center) - radius_squared;
        double discriminant = b * b - 4.0 * a * c;
        if (discriminant < -kEpsilon) {
            return std::nullopt;
        }
        discriminant = std::max(0.0, discriminant);

        const double square_root = std::sqrt(discriminant);
        const double denominator = 2.0 * a;
        const double first_parameter = (-b - square_root) / denominator;
        const double second_parameter = (-b + square_root) / denominator;

        if (first_parameter >= -kEpsilon && first_parameter <= 1.0 + kEpsilon) {
            return line.start + direction * std::clamp(first_parameter, 0.0, 1.0);
        }
        if (second_parameter >= -kEpsilon && second_parameter <= 1.0 + kEpsilon) {
            return line.start + direction * std::clamp(second_parameter, 0.0, 1.0);
        }
        return std::nullopt;
    }

    [[nodiscard]] static std::optional<Point2D> GetCircleCircleIntersection(const Circle &c1,
                                                                            const Circle &c2) noexcept {
        const Point2D centers_direction = c2.center_p - c1.center_p;
        const double centers_distance = centers_direction.Length();
        const double radii_sum = c1.radius + c2.radius;
        const double radii_difference = std::abs(c1.radius - c2.radius);

        if (centers_distance <= kEpsilon) {
            // Совпадающие и концентрические окружности не имеют единственной точки пересечения.
            return std::nullopt;
        }
        if (centers_distance > radii_sum + kEpsilon || centers_distance < radii_difference - kEpsilon) {
            return std::nullopt;
        }

        const double along_centers =
            (c1.radius * c1.radius - c2.radius * c2.radius + centers_distance * centers_distance) /
            (2.0 * centers_distance);
        double perpendicular_squared = c1.radius * c1.radius - along_centers * along_centers;
        if (perpendicular_squared < -kEpsilon) {
            return std::nullopt;
        }
        perpendicular_squared = std::max(0.0, perpendicular_squared);

        const Point2D base = c1.center_p + centers_direction * (along_centers / centers_distance);
        const Point2D perpendicular{-centers_direction.y / centers_distance, centers_direction.x / centers_distance};
        return base + perpendicular * std::sqrt(perpendicular_squared);
    }
};

[[nodiscard]] inline std::optional<Point2D> GetIntersectPoint(const Shape &shape1, const Shape &shape2) {
    return std::visit(IntersectionVisitor{}, shape1, shape2);
}

}  // namespace geometry::intersections
