#include "convex_hull.hpp"
#include "geometry.hpp"
#include "intersections.hpp"
#include "queries.hpp"
#include "shape_utils.hpp"
#include "triangulation.hpp"
#include "visualization.hpp"

#include <algorithm>
#include <format>
#include <memory>
#include <optional>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

using namespace geometry;

namespace {

[[nodiscard]] std::string ShapeToString(const Shape &shape) {
    return std::visit([](const auto &value) { return std::format("{}", value); }, shape);
}

[[nodiscard]] bool SupportsIntersection(const Shape &first, const Shape &second) {
    return std::visit(
        [](const auto &left, const auto &right) {
            using Left = std::remove_cvref_t<decltype(left)>;
            using Right = std::remove_cvref_t<decltype(right)>;
            return (std::same_as<Left, Line> && std::same_as<Right, Line>) ||
                   (std::same_as<Left, Line> && std::same_as<Right, Circle>) ||
                   (std::same_as<Left, Circle> && std::same_as<Right, Line>) ||
                   (std::same_as<Left, Circle> && std::same_as<Right, Circle>);
        },
        first, second);
}

[[nodiscard]] std::vector<Shape> MakeDemoShapes() {
    // Координаты подобраны по контрольному графику из задания.
    return geometry::utils::ParseShapes("circle 39 45 24; "
                                        "polygon -46 20 13 8; "
                                        "polygon 16 -31 11 10; "
                                        "triangle 28 35 39 55 49 35; "
                                        "triangle 40 -50 49 -34 57 -50; "
                                        "circle -24 36 24; "
                                        "rectangle 43 -31 14 11; "
                                        "triangle 15 35 21 48 28 35; "
                                        "triangle -24 8 -8 29 3 8; "
                                        "rectangle -43 27 14 12; "
                                        "triangle -41 -12 -34 2 -27 -12; "
                                        "polygon 13 6 12 6; "
                                        "triangle -24 8 -19 16 -16 8; "
                                        "polygon -15 -23 8 6; "
                                        "polygon -48 -15 25 4");
}

}  // namespace

void PrintAllIntersections(const Shape &shape, std::span<const Shape> others) {
    std::println("\n=== Intersections ===");

    auto supported_shapes =
        others | std::views::filter([&](const Shape &candidate) {
            return std::addressof(candidate) != std::addressof(shape) && SupportsIntersection(shape, candidate);
        });

    auto messages = supported_shapes | std::views::transform([&](const Shape &candidate) {
                        const std::string first_description = ShapeToString(shape);
                        const std::string second_description = ShapeToString(candidate);
                        return intersections::GetIntersectPoint(shape, candidate)
                            .transform([&](const Point2D &point) {
                                return std::format("Intersection found at {} between {} and {}", point,
                                                   first_description, second_description);
                            })
                            .value_or(std::format("{} and {} do not intersect", first_description, second_description));
                    });

    for (const std::string &message : messages) {
        std::println("{}", message);
    }
}

void PrintDistancesFromPointToShapes(Point2D point, std::span<const Shape> shapes) {
    std::println("\n=== Distance from Point Test ===");

    for (const Shape &shape : shapes | std::views::take(5)) {
        std::println("Distance from point {} to {} is {:.3f}", point, ShapeToString(shape),
                     queries::DistanceToPoint(shape, point));
    }
}

void PerformShapeAnalysis(std::span<const Shape> shapes) {
    std::println("\n=== Shape Analysis ===");

    /*
     * Используйте ranges и созданные классы чтобы:
     *     - Найти все пересечения между фигурами используя метод Bounding Box
     *     - Найти самую высокую фигуру (чья высота наибольшая)expected
     *     - Вывести расстояние между любыми двумя фигурами, которые поддерживают данную функциональность
     */
    // Находим все пересечения между фигурами используя метод Bounding Box
    const auto collisions = utils::FindAllCollisions(shapes);
    std::println("Found {} potential collisions (by bounding box)", collisions.size());

    // Находим самую высокую фигуру
    if (const auto highest_index = utils::FindHighestShape(shapes)) {
        std::println("Highest shape: #{} {}, top Y = {:.3f}", *highest_index, ShapeToString(shapes[*highest_index]),
                     queries::GetHeight(shapes[*highest_index]));
    }

    // Выводим расстояние между любыми двумя фигурами, которые поддерживают данную функциональность
    std::optional<std::tuple<std::size_t, std::size_t, double>> supported_distance;
    for (const std::size_t first : std::views::iota(std::size_t{0}, shapes.size())) {
        auto second_indices = std::views::iota(first + 1, shapes.size());
        const auto second = std::ranges::find_if(second_indices, [&](std::size_t index) {
            const auto distance = queries::DistanceBetweenShapes(shapes[first], shapes[index]);
            if (distance) {
                supported_distance.emplace(first, index, *distance);
                return true;
            }
            return false;
        });
        if (second != second_indices.end()) {
            break;
        }
    }

    if (supported_distance) {
        const auto [first, second, distance] = *supported_distance;
        std::println("Distance between shapes #{} and #{} is {:.3f}", first, second, distance);
    } else {
        std::println("No pair with a supported exact distance was found");
    }
}

void PerformExtraShapeAnalysis(std::span<const Shape> shapes) {
    std::println("\n=== Shape Extra Analysis ===");

    /*
     * Используйте ranges и созданные классы чтобы:
     *     - Вывести 3 любые фигуры, которые находятся выше 50.0
     *     - Вывести фигуры с наименьшей и с наибольшей высотами
     */
    // Выводим 3 любые фигуры, которые находятся выше 50.0

    std::println("Three shapes whose top Y is above 50.0:");
    for (const Shape &shape : shapes | std::views::filter([](const Shape &value) {
                                  return queries::GetHeight(value) > 50.0;
                              }) | std::views::take(3)) {
        std::println("  {} (top Y = {:.3f})", ShapeToString(shape), queries::GetHeight(shape));
    }

    if (shapes.empty()) {
        return;
    }

    // Выводим фигуры с наименьшей и с наибольшей высотами
    const auto lowest = std::ranges::min_element(shapes, std::ranges::less{}, queries::GetHeight);
    const auto highest = std::ranges::max_element(shapes, std::ranges::less{}, queries::GetHeight);
    std::println("Lowest shape: {} (top Y = {:.3f})", ShapeToString(*lowest), queries::GetHeight(*lowest));
    std::println("Highest shape: {} (top Y = {:.3f})", ShapeToString(*highest), queries::GetHeight(*highest));
}

int main() {
    std::vector<Shape> shapes = MakeDemoShapes();
    std::println("Parsed {} shapes", shapes.size());

    // Выведите индекс каждой фигуры и её высоту
    for (const auto &[index, shape] : shapes | std::views::enumerate) {
        std::println("Shape {}: top Y = {:.3f}", index, queries::GetHeight(shape));
    }

    //
    // Вызываем разработанные функции
    //
    if (!shapes.empty()) {
        PrintAllIntersections(shapes.front(), shapes);
    }
    PrintDistancesFromPointToShapes(Point2D{10.0, 10.0}, shapes);

    PerformShapeAnalysis(shapes);

    PerformExtraShapeAnalysis(shapes);

    //
    // Рисуем все фигуры
    //
    // Важно: после изучения графика - нажмите Enter чтобы продолжить выполнение и построить 2ой график
    //
    visualization::Draw(shapes);

    //
    // Формируем список из вершин всех фигур
    //
    std::vector<Point2D> points;
    for (const auto &shape : shapes) {
        std::visit(
            [&points](const auto &s) {
                const auto vertices = s.Vertices();
                points.insert(points.end(), vertices.begin(), vertices.end());
            },
            shape);
    }

    //
    // Находим список точек, для построения выпуклой оболочки - convex hull - алгоритмом Грэхема
    // Создаём из них объект класса `Polygon` и добавляем его в список shapes
    // Рисуем все фигуры
    //
    if (auto hull_result = convex_hull::GrahamScan(points)) {
        std::vector<Shape> shapes_with_hull = shapes;
        shapes_with_hull.emplace_back(Polygon{std::move(*hull_result)});
        visualization::Draw(shapes_with_hull);
    } else {
        std::println("Failed to compute convex hull: {}", hull_result.error());
    }

    //
    // после изучения графика - нажмите Enter чтобы продолжить выполнение и построить 3ий график
    //

    {
        const std::vector<Point2D> points = {{0, 0}, {10, 0}, {5, 8}, {15, 5}, {2, 12}};

        //
        // Используйте список точек points или свой, чтобы
        // выполнить алгоритм триангуляции Делоне алгоритмом Боуэра-Ватсона
        //
        // После успешного завершения алгоритма - выведите результат для проверки
        // используя geometry::visualization::Draw
        //
        if (auto triangulation_result = triangulation::DelaunayTriangulation(points)) {
            const auto &triangles = *triangulation_result;
            std::println("Delaunay triangulation result:");
            for (const auto &triangle : triangles) {
                std::println("  {}", triangle);
            }
            geometry::visualization::Draw(triangles);
        } else {
            std::println("Failed to compute triangulation: {}", triangulation_result.error());
        }
    }

    return 0;
}
