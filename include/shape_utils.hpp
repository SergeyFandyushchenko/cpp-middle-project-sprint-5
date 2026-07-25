#pragma once

#include "geometry.hpp"

#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace geometry::utils {

[[nodiscard]] std::vector<Shape> ParseShapes(std::string_view input);

[[nodiscard]] std::vector<std::pair<Shape, Shape>> FindAllCollisions(std::span<const Shape> shapes);

[[nodiscard]] std::optional<size_t> FindHighestShape(std::span<const Shape> shapes);

}  // namespace geometry::utils
