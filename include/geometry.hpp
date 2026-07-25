#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <numbers>
#include <ranges>
#include <span>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace geometry {

/*
 * Добавьте к методам класса Point2D и Lines2DDyn все необходимые аттрибуты и спецификаторы
 * Важно: Возвращаемый тип и принимаемые аргументы менять не нужно
 */
struct Point2D {
    double x, y;

    constexpr Point2D() noexcept : x(0.0), y(0.0) {}
    constexpr Point2D(double x, double y) noexcept : x(x), y(y) {}

    // Comparison
    [[nodiscard]] constexpr auto operator<=>(const Point2D &other) const noexcept = default;
    [[nodiscard]] constexpr bool operator==(const Point2D &other) const noexcept = default;

    [[nodiscard]] constexpr Point2D operator+(const Point2D &other) const noexcept {
        return {x + other.x, y + other.y};
    }
    [[nodiscard]] constexpr Point2D operator-(const Point2D &other) const noexcept {
        return {x - other.x, y - other.y};
    }
    [[nodiscard]] constexpr Point2D operator*(double value) const noexcept { return {x * value, y * value}; }
    [[nodiscard]] constexpr Point2D operator/(double value) const noexcept { return {x / value, y / value}; }

    // Binary geometry operations
    [[nodiscard]] constexpr double Dot(const Point2D &other) const noexcept { return x * other.x + y * other.y; }
    [[nodiscard]] constexpr double Cross(const Point2D &other) const noexcept { return x * other.y - y * other.x; }

    [[nodiscard]] double Length() const noexcept { return std::sqrt(x * x + y * y); }
    [[nodiscard]] double DistanceTo(const Point2D &other) const noexcept { return (*this - other).Length(); }

    [[nodiscard]] Point2D Normalize() const noexcept {
        const double len = Length();
        return len > 0.0 ? Point2D{x / len, y / len} : Point2D{};
    }
};

template <size_t N>
struct Lines2D {
    std::array<double, N> x;
    std::array<double, N> y;

    [[nodiscard]] constexpr bool operator==(const Lines2D &other) const noexcept = default;
};

struct Lines2DDyn {
    std::vector<double> x;
    std::vector<double> y;

    void Reserve(size_t n) {
        x.reserve(n);
        y.reserve(n);
    }

    void PushBack(Point2D p) {
        x.push_back(p.x);
        y.push_back(p.y);
    }

    void PushBack(double px, double py) {
        x.push_back(px);
        y.push_back(py);
    }

    [[nodiscard]] Point2D Front() const noexcept { return {x.front(), y.front()}; }
    [[nodiscard]] bool Empty() const noexcept { return x.empty(); }
    [[nodiscard]] std::size_t Size() const noexcept { return x.size(); }
    [[nodiscard]] bool operator==(const Lines2DDyn &other) const = default;
};

struct BoundingBox {
    double min_x, min_y, max_x, max_y;

    constexpr BoundingBox() noexcept : min_x(0.0), min_y(0.0), max_x(0.0), max_y(0.0) {}
    constexpr BoundingBox(double min_x, double min_y, double max_x, double max_y) noexcept
        : min_x(min_x), min_y(min_y), max_x(max_x), max_y(max_y) {}

    [[nodiscard]] constexpr bool Overlaps(const BoundingBox &other) const noexcept {
        return !(max_x < other.min_x || min_x > other.max_x || max_y < other.min_y || min_y > other.max_y);
    }

    [[nodiscard]] constexpr double Width() const noexcept { return max_x - min_x; }
    [[nodiscard]] constexpr double Height() const noexcept { return max_y - min_y; }
    [[nodiscard]] constexpr Point2D Center() const noexcept { return {(min_x + max_x) / 2.0, (min_y + max_y) / 2.0}; }
    [[nodiscard]] constexpr bool operator==(const BoundingBox &other) const noexcept = default;
};

struct Line {
    Point2D start, end;

    constexpr Line(Point2D start, Point2D end) noexcept : start(start), end(end) {}

    [[nodiscard]] double Length() const noexcept { return start.DistanceTo(end); }
    [[nodiscard]] Point2D Direction() const noexcept { return (end - start).Normalize(); }
    [[nodiscard]] constexpr BoundingBox BoundBox() const noexcept {
        return {std::min(start.x, end.x), std::min(start.y, end.y), std::max(start.x, end.x), std::max(start.y, end.y)};
    }
    [[nodiscard]] constexpr double Height() const noexcept { return std::max(start.y, end.y); }
    [[nodiscard]] constexpr Point2D Center() const noexcept { return (start + end) / 2.0; }
    [[nodiscard]] constexpr std::array<Point2D, 2> Vertices() const noexcept { return {start, end}; }
    [[nodiscard]] constexpr Lines2D<2> Lines() const noexcept { return {{start.x, end.x}, {start.y, end.y}}; }
    [[nodiscard]] constexpr bool operator==(const Line &other) const noexcept = default;
};

struct Triangle {
    Point2D a, b, c;

    constexpr Triangle(Point2D a, Point2D b, Point2D c) noexcept : a(a), b(b), c(c) {}

    [[nodiscard]] constexpr double Area() const noexcept { return std::abs((b - a).Cross(c - a)) / 2.0; }
    [[nodiscard]] constexpr BoundingBox BoundBox() const noexcept {
        return {std::min({a.x, b.x, c.x}), std::min({a.y, b.y, c.y}), std::max({a.x, b.x, c.x}),
                std::max({a.y, b.y, c.y})};
    }
    [[nodiscard]] constexpr std::array<Point2D, 3> Vertices() const noexcept { return {a, b, c}; }
    [[nodiscard]] constexpr double Height() const noexcept { return std::max({a.y, b.y, c.y}); }
    [[nodiscard]] constexpr Point2D Center() const noexcept { return (a + b + c) / 3.0; }
    [[nodiscard]] constexpr Lines2D<4> Lines() const noexcept { return {{a.x, b.x, c.x, a.x}, {a.y, b.y, c.y, a.y}}; }
    [[nodiscard]] constexpr bool operator==(const Triangle &other) const noexcept = default;
};

struct Rectangle {
    Point2D bottom_left;
    double width, height;

    constexpr Rectangle(Point2D bottom_left, double width, double height) noexcept
        : bottom_left(bottom_left), width(width), height(height) {}

    [[nodiscard]] constexpr Point2D TopRight() const noexcept {
        return {bottom_left.x + width, bottom_left.y + height};
    }
    [[nodiscard]] constexpr BoundingBox BoundBox() const noexcept {
        return {bottom_left.x, bottom_left.y, bottom_left.x + width, bottom_left.y + height};
    }
    [[nodiscard]] constexpr std::array<Point2D, 4> Vertices() const noexcept {
        return {bottom_left,
                {bottom_left.x + width, bottom_left.y},
                {bottom_left.x + width, bottom_left.y + height},
                {bottom_left.x, bottom_left.y + height}};
    }
    [[nodiscard]] constexpr double Height() const noexcept { return bottom_left.y + height; }
    [[nodiscard]] constexpr Point2D Center() const noexcept { return bottom_left + Point2D{width, height} / 2.0; }
    [[nodiscard]] constexpr Lines2D<5> Lines() const noexcept {
        return {{bottom_left.x, bottom_left.x, bottom_left.x + width, bottom_left.x + width, bottom_left.x},
                {bottom_left.y, bottom_left.y + height, bottom_left.y + height, bottom_left.y, bottom_left.y}};
    }
    [[nodiscard]] constexpr bool operator==(const Rectangle &other) const noexcept = default;
};

struct RegularPolygon {
    Point2D center_p;
    double radius;
    int sides;

    constexpr RegularPolygon(Point2D center, double radius, int sides) noexcept
        : center_p(center), radius(radius), sides(sides) {}

    [[nodiscard]] std::vector<Point2D> Vertices() const {
        std::vector<Point2D> points;
        if (sides <= 0) {
            return points;
        }

        points.reserve(static_cast<std::size_t>(sides));
        for (int i = 0; i < sides; ++i) {
            const double angle = 2.0 * std::numbers::pi * static_cast<double>(i) / static_cast<double>(sides);
            points.emplace_back(center_p.x + radius * std::cos(angle), center_p.y + radius * std::sin(angle));
        }
        return points;
    }

    [[nodiscard]] constexpr BoundingBox BoundBox() const noexcept {
        return {center_p.x - radius, center_p.y - radius, center_p.x + radius, center_p.y + radius};
    }
    [[nodiscard]] constexpr double Height() const noexcept { return center_p.y + radius; }
    [[nodiscard]] constexpr Point2D Center() const noexcept { return center_p; }

    [[nodiscard]] Lines2DDyn Lines() const {
        const auto verts = Vertices();
        Lines2DDyn lines;
        if (verts.empty()) {
            return lines;
        }

        lines.Reserve(verts.size() + 1);
        for (const auto &p : verts) {
            lines.PushBack(p);
        }
        lines.PushBack(lines.Front());
        return lines;
    }

    [[nodiscard]] constexpr bool operator==(const RegularPolygon &other) const noexcept = default;
};

struct Circle {
    Point2D center_p;
    double radius;

    constexpr Circle(Point2D center, double radius) noexcept : center_p(center), radius(radius) {}

    [[nodiscard]] constexpr BoundingBox BoundBox() const noexcept {
        return {center_p.x - radius, center_p.y - radius, center_p.x + radius, center_p.y + radius};
    }
    [[nodiscard]] constexpr double Height() const noexcept { return center_p.y + radius; }
    [[nodiscard]] constexpr Point2D Center() const noexcept { return center_p; }

    [[nodiscard]] std::vector<Point2D> Vertices(size_t N = 30) const {
        std::vector<Point2D> points;
        if (N == 0) {
            return points;
        }

        points.reserve(N);
        for (const auto i : std::views::iota(size_t{0}, N)) {
            const double angle = 2.0 * std::numbers::pi * static_cast<double>(i) / static_cast<double>(N);
            points.emplace_back(center_p.x + radius * std::cos(angle), center_p.y + radius * std::sin(angle));
        }
        return points;
    }

    [[nodiscard]] Lines2DDyn Lines(size_t N = 100) const {
        Lines2DDyn lines;
        if (N == 0) {
            return lines;
        }

        lines.Reserve(N + 1);
        for (const auto i : std::views::iota(size_t{0}, N)) {
            const double angle = 2.0 * std::numbers::pi * static_cast<double>(i) / static_cast<double>(N);
            lines.PushBack(center_p.x + radius * std::cos(angle), center_p.y + radius * std::sin(angle));
        }
        lines.PushBack(lines.Front());
        return lines;
    }

    [[nodiscard]] constexpr bool operator==(const Circle &other) const noexcept = default;
};

class Polygon {
public:
    constexpr Polygon(std::vector<Point2D> points) noexcept : points_(std::move(points)) { CalculateBoundBox(); }

    [[nodiscard]] constexpr BoundingBox BoundBox() const noexcept { return bounding_box_; }
    [[nodiscard]] constexpr double Height() const noexcept { return bounding_box_.max_y; }
    [[nodiscard]] constexpr Point2D Center() const noexcept { return bounding_box_.Center(); }
    [[nodiscard]] constexpr std::span<const Point2D> Vertices() const noexcept { return points_; }

    [[nodiscard]] Lines2DDyn Lines() const {
        Lines2DDyn lines;
        if (points_.empty()) {
            return lines;
        }

        lines.Reserve(points_.size() + 1);
        for (const auto &p : points_) {
            lines.PushBack(p);
        }
        lines.PushBack(lines.Front());
        return lines;
    }

    [[nodiscard]] constexpr bool operator==(const Polygon &other) const noexcept = default;

private:
    constexpr void CalculateBoundBox() noexcept {
        if (points_.empty()) {
            bounding_box_ = {};
            return;
        }

        const auto [min_x, max_x] = std::ranges::minmax_element(points_, {}, &Point2D::x);
        const auto [min_y, max_y] = std::ranges::minmax_element(points_, {}, &Point2D::y);
        bounding_box_ = {min_x->x, min_y->y, max_x->x, max_y->y};
    }

    std::vector<Point2D> points_;
    BoundingBox bounding_box_;
};

using Shape = std::variant<Line, Triangle, Rectangle, RegularPolygon, Circle, Polygon>;

}  // namespace geometry

template <>
struct std::formatter<geometry::Point2D> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

    template <typename FormatContext>
    auto format(const geometry::Point2D &p, FormatContext &ctx) const {
        return std::format_to(ctx.out(), "({:.2f}, {:.2f})", p.x, p.y);
    }
};
template <>
struct std::formatter<std::vector<geometry::Point2D>> {
    bool use_new_line = false;

    constexpr auto parse(std::format_parse_context &ctx) {
        constexpr std::string_view new_line_spec = "new_line";
        const std::string_view spec{ctx.begin(), ctx.end()};

        if (spec.starts_with(new_line_spec)) {
            use_new_line = true;
            return ctx.begin() + static_cast<std::ptrdiff_t>(new_line_spec.size());
        }
        return ctx.begin();
    }

    template <typename FormatContext>
    auto format(const std::vector<geometry::Point2D> &v, FormatContext &ctx) const {
        auto out = ctx.out();
        if (use_new_line) {
            for (const auto &p : v) {
                out = std::format_to(out, "\t{}\n", p);
            }
            return out;
        }

        for (std::size_t i = 0; i < v.size(); ++i) {
            if (i != 0) {
                out = std::format_to(out, ", ");
            }
            out = std::format_to(out, "{}", v[i]);
        }
        return out;
    }
};

template <>
struct std::formatter<geometry::Line> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

    template <typename FormatContext>
    auto format(const geometry::Line &l, FormatContext &ctx) const {
        return std::format_to(ctx.out(), "Line({}, {})", l.start, l.end);
    }
};

template <>
struct std::formatter<geometry::Circle> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

    template <typename FormatContext>
    auto format(const geometry::Circle &c, FormatContext &ctx) const {
        return std::format_to(ctx.out(), "Circle(center={}, r={:.2f})", c.center_p, c.radius);
    }
};

template <>
struct std::formatter<geometry::Rectangle> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

    template <typename FormatContext>
    auto format(const geometry::Rectangle &r, FormatContext &ctx) const {
        return std::format_to(ctx.out(), "Rectangle(bottom_left={}, w={:.2f}, h={:.2f})", r.bottom_left, r.width,
                              r.height);
    }
};

template <>
struct std::formatter<geometry::RegularPolygon> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

    template <typename FormatContext>
    auto format(const geometry::RegularPolygon &p, FormatContext &ctx) const {
        return std::format_to(ctx.out(), "RegularPolygon(center={}, r={:.2f}, sides={})", p.center_p, p.radius,
                              p.sides);
    }
};
template <>
struct std::formatter<geometry::Triangle> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

    template <typename FormatContext>
    auto format(const geometry::Triangle &t, FormatContext &ctx) const {
        return std::format_to(ctx.out(), "Triangle({}, {}, {})", t.a, t.b, t.c);
    }
};
template <>
struct std::formatter<geometry::Polygon> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

    template <typename FormatContext>
    auto format(const geometry::Polygon &poly, FormatContext &ctx) const {
        auto out = std::format_to(ctx.out(), "Polygon[{} points]: [", poly.Vertices().size());
        for (std::size_t i = 0; i < poly.Vertices().size(); ++i) {
            if (i != 0) {
                out = std::format_to(out, ", ");
            }
            out = std::format_to(out, "{}", poly.Vertices()[i]);
        }
        return std::format_to(out, "]");
    }
};
