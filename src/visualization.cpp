#include "visualization.hpp"

#include <matplot/matplot.h>

#include <ranges>
#include <string>
#include <variant>

namespace geometry::visualization {

template <class... Ts>
struct Multilambda : Ts... {
    using Ts::operator()...;
};

template <class... Ts>
Multilambda(Ts...) -> Multilambda<Ts...>;

[[nodiscard]] auto DrawConfig() {
    using namespace matplot;

    auto f = figure(false);
    f->backend()->run_command("unset warnings");
    f->ioff();
    f->size(900, 900);

    hold(on);
    axis(equal);
    grid(on);
    return f;
}

void Draw(std::span<const geometry::Shape> shapes) {
    using namespace geometry;
    using namespace matplot;

    const auto fh = DrawConfig();
    const Multilambda shape_drawer{[](const Line &line) {
                                       const auto lines = line.Lines();
                                       plot(lines.x, lines.y)->line_width(2).color("yellow");
                                   },
                                   [](const Triangle &tri) {
                                       const auto lines = tri.Lines();
                                       plot(lines.x, lines.y)->line_width(2).color("blue");
                                   },
                                   [](const Rectangle &rect) {
                                       const auto lines = rect.Lines();
                                       plot(lines.x, lines.y)->line_width(2).color("green");
                                   },
                                   [](const RegularPolygon &poly) {
                                       const auto lines = poly.Lines();
                                       plot(lines.x, lines.y)->line_width(2).color("magenta");
                                   },
                                   [](const Circle &circle) {
                                       const auto lines = circle.Lines();
                                       plot(lines.x, lines.y)->line_width(2).color("red");
                                   },
                                   [](const Polygon &poly) {
                                       const auto lines = poly.Lines();
                                       plot(lines.x, lines.y)->line_width(2).color("cyan");
                                   }};

    for (const auto &[index, shape] : std::views::enumerate(shapes)) {
        /**
         * @brief Для каждой фигуры примените `std::visit` с помощью мульти-лямбдs (Multilambda),
         *    которая обрабатывает каждый возможный тип фигуры отдельно.
         *    Внутри каждой лямбды:
         *    - Вызовите метод `.Lines()` у фигуры — он возвращает структуру с двумя векторами:
         *      `.x` и `.y`, содержащими координаты точек для отрисовки.
         *    - Передайте эти координаты в функцию `plot(lines.x, lines.y)`.
         *    - Настройте внешний вид линии: установите толщину `.line_width(2)` и задайте цвет `.color()`:
         *        • Line      → "yellow"
         *        • Triangle  → "blue"
         *        • Rectangle → "green"
         *        • RegularPolygon → "magenta"
         *        • Circle    → "red"
         *        • Polygon   → "cyan"
         *
         */

        std::visit(shape_drawer, shape);

        const Point2D center = std::visit([](const auto &s) { return s.Center(); }, shape);
        auto t = text(center.x, center.y, std::to_string(index));
        t->font_size(14);
        t->color("black");
    }

    fh->show();
}

void Draw(std::span<const geometry::triangulation::DelaunayTriangle> triangles) {
    using namespace geometry;
    using namespace matplot;

    const auto fh = DrawConfig();

    for (const auto &[index, d_triangle] : std::views::enumerate(triangles)) {
        const Triangle tri{d_triangle.a, d_triangle.b, d_triangle.c};
        const auto lines = tri.Lines();
        plot(lines.x, lines.y)->line_width(2).color("cyan");

        // Add triangle number
        const auto center = tri.Center();
        auto t = text(center.x, center.y, std::to_string(index));
        t->font_size(14);
        t->color("black");
    }

    // Display plot
    fh->show();
}

}  // namespace geometry::visualization
