#pragma once

#include "geometry.hpp"

#include <expected>
#include <span>
#include <vector>

namespace geometry::convex_hull {

[[nodiscard]] double CrossProduct(Point2D first, Point2D middle, Point2D last) noexcept;

class StackForGrahamScan {
public:
    void Push(const Point2D &point) { points_.push_back(point); }
    void Pop() noexcept { points_.pop_back(); }

    [[nodiscard]] std::size_t Size() const noexcept { return points_.size(); }
    [[nodiscard]] Point2D Top() const noexcept { return points_.back(); }
    [[nodiscard]] Point2D NextToTop() const noexcept { return *(points_.end() - 2); }
    [[nodiscard]] std::vector<Point2D> &&Extract() & noexcept { return std::move(points_); }

private:
    std::vector<Point2D> points_;
};

[[nodiscard]] std::expected<std::vector<Point2D>, std::string> GrahamScan(std::span<Point2D> points) noexcept;

}  // namespace geometry::convex_hull
