#include "shape_utils.hpp"

#include "queries.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <limits>
#include <optional>
#include <ranges>
#include <span>
#include <string_view>
#include <system_error>
#include <vector>

namespace geometry::utils {
// Разбивает строку на слова (по пробелам), игнорируя лишние пробелы
[[nodiscard]] std::vector<std::string_view> SplitIntoWords(std::string_view s) {
    std::vector<std::string_view> words;
    size_t start = 0;

    while (start < s.size()) {
        while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
            ++start;
        }
        if (start == s.size()) {
            break;
        }

        const std::size_t word_begin = start;
        while (start < s.size() && !std::isspace(static_cast<unsigned char>(s[start]))) {
            ++start;
        }
        words.push_back(s.substr(word_begin, start - word_begin));
    }
    return words;
}

// Безопасный парсинг строки в double (без исключений)
[[nodiscard]] std::optional<double> ParseDouble(std::string_view s) noexcept {
    double value = 0.0;
    const auto result = std::from_chars(s.data(), s.data() + s.size(), value);
    if (result.ec == std::errc{} && result.ptr == s.data() + s.size() && std::isfinite(value)) {
        return value;
    }
    return std::nullopt;
}

// Парсит строку в вектор double
[[nodiscard]] std::optional<std::vector<double>> ParseDoubles(std::span<const std::string_view> s) {
    if (s.empty()) {
        return std::nullopt;
    }
    std::vector<double> values;
    values.reserve(s.size());
    for (const std::string_view token : s) {
        const auto value = ParseDouble(token);
        if (!value) {
            return std::nullopt;
        }
        values.push_back(*value);
    }
    return values;
}

// Проверяет размер вектора и возвращает его, если совпадает
[[nodiscard]] std::optional<std::span<const double>> RequireSize(std::span<const double> v, size_t expected) noexcept {
    return v.size() == expected ? std::optional<std::span<const double>>{v} : std::nullopt;
}

// Проверяет, что значение > 0
[[nodiscard]] std::optional<double> RequirePositive(double x) noexcept {
    return (x > 0.0) ? std::make_optional(x) : std::nullopt;
}

// Проверяет, что double представляет целое число >= min_value
[[nodiscard]] std::optional<int> RequireIntegerAtLeast(double d, int min_value) noexcept {
    if (!std::isfinite(d) || std::trunc(d) != d || d < static_cast<double>(min_value) ||
        d > static_cast<double>(std::numeric_limits<int>::max())) {
        return std::nullopt;
    }
    return static_cast<int>(d);
}

// Конструкторы фигур

/**
    @brief Создаёт круг из параметров
    @note Пример того как могла бы выглядеть эта функция:
        if (v.size() != 3) return std::nullopt;
        if (v[2] <= 0) return std::nullopt; // радиус должен быть > 0
        return Circle{{v[0], v[1]}, v[2]};
*/
[[nodiscard]] std::optional<Shape> MakeCircle(std::span<const double> values) {
    return RequireSize(values, 3).and_then([](std::span<const double> parameters) -> std::optional<Shape> {
        return RequirePositive(parameters[2]).transform([&](double radius) -> Shape {
            return Circle{{parameters[0], parameters[1]}, radius};
        });
    });
}

/**
    @brief Создаёт линию из параметров
    @note Пример того как могла бы выглядеть эта функция:
        if (v.size() != 4) return std::nullopt;
        return Line{{v[0], v[1]}, {v[2], v[3]}};
*/
[[nodiscard]] std::optional<Shape> MakeLine(std::span<const double> values) {
    return RequireSize(values, 4).transform([](std::span<const double> parameters) -> Shape {
        return Line{{parameters[0], parameters[1]}, {parameters[2], parameters[3]}};
    });
}

/**
    @brief Создаёт треугольник из параметров
    @note Пример того как могла бы выглядеть эта функция:
        if (v.size() != 6) return std::nullopt;
        return Triangle{{v[0], v[1]}, {v[2], v[3]}, {v[4], v[5]}};
*/
[[nodiscard]] std::optional<Shape> MakeTriangle(std::span<const double> values) {
    return RequireSize(values, 6).transform([](std::span<const double> parameters) -> Shape {
        return Triangle{{parameters[0], parameters[1]}, {parameters[2], parameters[3]}, {parameters[4], parameters[5]}};
    });
}

[[nodiscard]] std::optional<Shape> MakeRectangle(std::span<const double> values) {
    return RequireSize(values, 4).and_then([](std::span<const double> parameters) -> std::optional<Shape> {
        return RequirePositive(parameters[2]).and_then([&](double width) -> std::optional<Shape> {
            return RequirePositive(parameters[3]).transform([&](double height) -> Shape {
                return Rectangle{{parameters[0], parameters[1]}, width, height};
            });
        });
    });
}

/**
    @brief Создаёт правильный многоугольник из параметров
    @note Пример того как могла бы выглядеть эта функция:
        if (v.size() != 4) return std::nullopt;
        if (v[2] <= 0) return std::nullopt; // радиус > 0
        auto sides_opt = parse_double(std::to_string(v[3])); // v[3] — double, но sides — целое
        if (!sides_opt.has_value()) return std::nullopt;
        int sides = static_cast<int>(v[3]);
        if (sides != v[3] || sides < 3) return std::nullopt; // должно быть целым и >=3
        return RegularPolygon{{v[0], v[1]}, v[2], sides};
*/
[[nodiscard]] std::optional<Shape> MakePolygon(std::span<const double> values) {
    return RequireSize(values, 4).and_then([](std::span<const double> parameters) -> std::optional<Shape> {
        return RequirePositive(parameters[2]).and_then([&](double radius) -> std::optional<Shape> {
            return RequireIntegerAtLeast(parameters[3], 3).transform([&](int sides) -> Shape {
                return RegularPolygon{{parameters[0], parameters[1]}, radius, sides};
            });
        });
    });
}

using ShapeMaker = std::optional<Shape> (*)(std::span<const double>);

[[nodiscard]] std::optional<ShapeMaker> GetMaker(std::string_view type) noexcept {
    if (type == "circle") {
        return &MakeCircle;
    }
    if (type == "line") {
        return &MakeLine;
    }
    if (type == "triangle") {
        return &MakeTriangle;
    }
    if (type == "rectangle") {
        return &MakeRectangle;
    }
    if (type == "polygon") {
        return &MakePolygon;
    }
    return std::nullopt;
}

[[nodiscard]] std::optional<Shape> ParseSingleShape(std::string_view token) {
    const std::vector<std::string_view> parts = SplitIntoWords(token);
    if (parts.size() < 2) {
        return std::nullopt;
    }

    const std::span<const std::string_view> parameters{parts.begin() + 1, parts.end()};
    return GetMaker(parts.front()).and_then([&](ShapeMaker maker) {
        return ParseDoubles(parameters).and_then([&](const std::vector<double> &values) { return maker(values); });
    });
}

[[nodiscard]] std::string_view Trim(std::string_view text) noexcept {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
        text.remove_prefix(1);
    }
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
        text.remove_suffix(1);
    }
    return text;
}

std::vector<Shape> ParseShapes(std::string_view input) {
    std::vector<Shape> result;

    std::size_t token_begin = 0;
    while (token_begin <= input.size()) {
        const std::size_t delimiter = input.find(';', token_begin);
        const std::size_t token_end = delimiter == std::string_view::npos ? input.size() : delimiter;
        const std::string_view token = Trim(input.substr(token_begin, token_end - token_begin));

        if (!token.empty()) {
            ParseSingleShape(token).transform([&](Shape shape) {
                result.push_back(std::move(shape));
                return true;
            });
        }

        if (delimiter == std::string_view::npos) {
            break;
        }
        token_begin = delimiter + 1;
    }

    return result;
}

std::vector<std::pair<Shape, Shape>> FindAllCollisions(std::span<const Shape> shapes) {
    std::vector<std::pair<Shape, Shape>> collisions;
    if (shapes.size() < 2) {
        return collisions;
    }

    /*
     * Используйте библиотеку ranges, чтобы найти все коллизии между фигурами методом BoundingBoxesOverlap
     *
     * Также используйте наиболее эффективный метод добавления объектов в collisions
     */
    collisions.reserve(shapes.size() * (shapes.size() - 1) / 2);
    const auto indices = std::views::iota(std::size_t{0}, shapes.size());
    std::ranges::for_each(indices, [&](std::size_t first) {
        auto overlapping = std::views::iota(first + 1, shapes.size()) | std::views::filter([&](std::size_t second) {
                               return queries::BoundingBoxesOverlap(shapes[first], shapes[second]);
                           });
        std::ranges::for_each(overlapping,
                              [&](std::size_t second) { collisions.emplace_back(shapes[first], shapes[second]); });
    });

    return collisions;
}

std::optional<size_t> FindHighestShape(std::span<const Shape> shapes) {

    /*
     * Используйте библиотеку ranges, чтобы найти самую высокую фигуру
     *
     * Важно: использование ручной итерации по фигурам не разрешается
     */

    if (shapes.empty()) {
        return std::nullopt;
    }

    const auto indices = std::views::iota(std::size_t{0}, shapes.size());
    const auto highest = std::ranges::max_element(indices, std::ranges::less{},
                                                  [&](std::size_t index) { return queries::GetHeight(shapes[index]); });
    return *highest;
}

}  // namespace geometry::utils
