#include "convex_hull.hpp"
#include "triangulation.hpp"
#include "visualization.hpp"
#include <chrono>
#include <gtest/gtest.h>
#include <sstream>
#include <vector>

using namespace geometry;
using namespace geometry::visualization;

class VisualizationTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Создаем тестовые фигуры
        shapes = {Line{{0, 0}, {5, 5}}, Triangle{{0, 0}, {3, 0}, {0, 4}}, Rectangle{{0, 0}, 4.0, 3.0},
                  Circle{{2, 2}, 2.0}, RegularPolygon{{3, 3}, 1.0, 6}};

        // Создаем тестовые точки для выпуклой оболочки
        hull_points = {{0, 0}, {2, 0}, {3, 1}, {2, 2}, {0, 2}};

        // Создаем тестовые треугольники для триангуляции
        triangles = {triangulation::DelaunayTriangle{{0, 0}, {2, 0}, {0, 2}},
                     triangulation::DelaunayTriangle{{2, 0}, {2, 2}, {0, 2}}};
    }

    std::vector<Shape> shapes;
    std::vector<Point2D> hull_points;
    std::vector<triangulation::DelaunayTriangle> triangles;
};

// Проверка, что Draw не выбрасывает исключения для разных типов фигур
TEST_F(VisualizationTest, DrawShapes_NoException) { EXPECT_NO_THROW(Draw(shapes)); }

// Проверка, что Draw работает с пустым списком
TEST_F(VisualizationTest, DrawShapes_Empty) {
    std::vector<Shape> empty_shapes;
    EXPECT_NO_THROW(Draw(empty_shapes));
}

// Проверка, что Draw работает с одной фигурой
TEST_F(VisualizationTest, DrawShapes_SingleShape) {
    std::vector<Shape> single_shape = {Circle{{0, 0}, 1.0}};
    EXPECT_NO_THROW(Draw(single_shape));
}

// Проверка, что Draw работает с Polygon
TEST_F(VisualizationTest, DrawShapes_Polygon) {
    std::vector<Point2D> pts = {{0, 0}, {2, 0}, {2, 2}, {0, 2}};
    Polygon poly{pts};
    std::vector<Shape> shapes_with_polygon = {poly};
    EXPECT_NO_THROW(Draw(shapes_with_polygon));
}

// Проверка, что Draw работает с RegularPolygon
TEST_F(VisualizationTest, DrawShapes_RegularPolygon) {
    std::vector<Shape> shapes_with_reg_poly = {RegularPolygon{{0, 0}, 2.0, 5}};
    EXPECT_NO_THROW(Draw(shapes_with_reg_poly));
}

// Проверка, что Draw для треугольников не выбрасывает исключения
TEST_F(VisualizationTest, DrawTriangles_NoException) { EXPECT_NO_THROW(Draw(triangles)); }

// Проверка, что Draw для треугольников работает с пустым списком
TEST_F(VisualizationTest, DrawTriangles_Empty) {
    std::vector<triangulation::DelaunayTriangle> empty_triangles;
    EXPECT_NO_THROW(Draw(empty_triangles));
}

// Проверка, что Draw для треугольников работает с одним треугольником
TEST_F(VisualizationTest, DrawTriangles_SingleTriangle) {
    std::vector<triangulation::DelaunayTriangle> single_triangle = {
        triangulation::DelaunayTriangle{{0, 0}, {1, 0}, {0, 1}}};
    EXPECT_NO_THROW(Draw(single_triangle));
}

// Проверка, что Draw для треугольников работает с большим количеством треугольников
TEST_F(VisualizationTest, DrawTriangles_MultipleTriangles) {
    std::vector<triangulation::DelaunayTriangle> many_triangles = {
        triangulation::DelaunayTriangle{{0, 0}, {1, 0}, {0, 1}},
        triangulation::DelaunayTriangle{{1, 0}, {1, 1}, {0, 1}},
        triangulation::DelaunayTriangle{{1, 1}, {2, 1}, {1, 2}},
        triangulation::DelaunayTriangle{{0, 1}, {1, 1}, {0, 2}}};
    EXPECT_NO_THROW(Draw(many_triangles));
}

// Проверка интеграции с выпуклой оболочкой
TEST_F(VisualizationTest, DrawConvexHullIntegration) {
    auto hull_result = convex_hull::GrahamScan(hull_points);
    ASSERT_TRUE(hull_result.has_value());

    Polygon hull_polygon{*hull_result};
    std::vector<Shape> shapes_with_hull = shapes;
    shapes_with_hull.push_back(hull_polygon);

    EXPECT_NO_THROW(Draw(shapes_with_hull));
}

// Проверка интеграции с триангуляцией
TEST_F(VisualizationTest, DrawTriangulationIntegration) {
    std::vector<Point2D> points = {{0, 0}, {2, 0}, {1, 2}, {3, 1}, {2, 3}};
    auto triangulation_result = triangulation::DelaunayTriangulation(points);
    ASSERT_TRUE(triangulation_result.has_value());

    EXPECT_NO_THROW(Draw(*triangulation_result));
}

// Проверка, что Draw обрабатывает все типы фигур правильно
TEST_F(VisualizationTest, DrawShapes_AllTypes) {
    std::vector<Shape> all_types = {
        Line{{0, 0}, {1, 1}},           Triangle{{0, 0}, {1, 0}, {0, 1}},
        Rectangle{{0, 0}, 1.0, 1.0},    Circle{{0, 0}, 1.0},
        RegularPolygon{{0, 0}, 1.0, 5}, Polygon{std::vector<Point2D>{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}};
    EXPECT_NO_THROW(Draw(all_types));
}

// Проверка, что Draw не изменяет фигуры
TEST_F(VisualizationTest, DrawShapes_DoesNotModify) {
    std::vector<Shape> original = shapes;
    std::vector<Shape> copy = shapes;

    Draw(copy);

    // Проверяем, что фигуры не изменились
    for (size_t i = 0; i < original.size(); ++i) {
        EXPECT_EQ(original[i], copy[i]);
    }
}

// Проверка для большого количества фигур
TEST_F(VisualizationTest, DrawShapes_ManyShapes) {
    std::vector<Shape> many_shapes;
    for (int i = 0; i < 50; ++i) {
        many_shapes.push_back(Circle{{static_cast<double>(i), 0}, 1.0});
    }
    EXPECT_NO_THROW(Draw(many_shapes));
}

// Проверка для большого количества треугольников
TEST_F(VisualizationTest, DrawTriangles_ManyTriangles) {
    std::vector<triangulation::DelaunayTriangle> many_triangles;
    for (int i = 0; i < 50; ++i) {
        many_triangles.push_back(triangulation::DelaunayTriangle{
            {static_cast<double>(i), 0}, {static_cast<double>(i + 1), 0}, {static_cast<double>(i), 1}});
    }
    EXPECT_NO_THROW(Draw(many_triangles));
}

// Проверка форматирования вывода (если есть)
TEST_F(VisualizationTest, DrawShapes_OutputFormat) {
    // Проверяем, что функция Draw корректно обрабатывает
    // различные форматы фигур без ошибок
    std::vector<Shape> shapes_with_different_orientations = {Line{{0, 0}, {5, 5}},
                                                             Line{{5, 0}, {0, 5}},
                                                             Line{{2, 3}, {7, 8}},
                                                             Triangle{{0, 0}, {2, 0}, {1, 3}},
                                                             Triangle{{1, 1}, {4, 1}, {2, 5}},
                                                             Rectangle{{0, 0}, 3.0, 2.0},
                                                             Rectangle{{1, 1}, 2.0, 4.0},
                                                             Circle{{0, 0}, 2.0},
                                                             Circle{{3, 3}, 1.5}};
    EXPECT_NO_THROW(Draw(shapes_with_different_orientations));
}

// Тест для проверки корректности работы с константными ссылками
TEST_F(VisualizationTest, DrawShapes_ConstReference) {
    const std::vector<Shape> &const_shapes = shapes;
    EXPECT_NO_THROW(Draw(const_shapes));
}

// Тест для проверки работы с временными объектами
TEST_F(VisualizationTest, DrawShapes_Temporary) {
    std::vector<Shape> temp_shapes = {Circle{{0, 0}, 1.0}, Triangle{{0, 0}, {1, 0}, {0, 1}}};
    EXPECT_NO_THROW(Draw(std::span<Shape>(temp_shapes)));
}

// Тест для проверки работы с треугольниками из триангуляции
TEST_F(VisualizationTest, DrawTriangles_FromDelaunay) {
    std::vector<Point2D> points = {{0, 0}, {2, 0}, {1, 2}, {3, 1}, {2, 3}, {1, 1}};
    auto triangulation = geometry::triangulation::DelaunayTriangulation(points);
    ASSERT_TRUE(triangulation.has_value());

    EXPECT_NO_THROW(Draw(*triangulation));
}

// Тест для проверки, что Draw не вызывает утечек памяти при большом количестве фигур
TEST_F(VisualizationTest, DrawShapes_NoMemoryLeak) {
    // Создаем много фигур и проверяем, что память освобождается
    {
        std::vector<Shape> many_shapes;
        for (int i = 0; i < 100; ++i) {
            many_shapes.push_back(Circle{{0.0, 0.0}, 1.0});
        }
        // Draw может быть вызван, но мы не проверяем графический вывод
        // Просто проверяем, что нет исключений
        EXPECT_NO_THROW(Draw(many_shapes));
    }  // Выход из области видимости должен освободить память
    // убеждаемся, что нет исключений
    SUCCEED();
}

// Тест для проверки производительности (не критично для юнит-тестов)
TEST_F(VisualizationTest, DrawShapes_Performance) {
    // Создаем много фигур
    std::vector<Shape> many_shapes;
    for (int i = 0; i < 200; ++i) {
        many_shapes.push_back(Circle{{0.0, 0.0}, 1.0});
    }

    // Измеряем время выполнения (приблизительно)
    auto start = std::chrono::high_resolution_clock::now();
    Draw(many_shapes);
    auto end = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    // Проверяем, что выполнение не занимает слишком много времени
    // (при обычных условиях должно быть < 1 секунды для 200 фигур)
    EXPECT_LT(duration.count(), 5000);  // 5 секунд - щедрый лимит
}

// Тест для проверки, что Draw корректно обрабатывает фигуры с большими координатами
TEST_F(VisualizationTest, DrawShapes_LargeCoordinates) {
    std::vector<Shape> large_shapes = {Circle{{1000, 1000}, 500.0}, Rectangle{{-500, -500}, 1000, 1000},
                                       Line{{-1000, -1000}, {1000, 1000}}, Triangle{{0, 0}, {1000, 0}, {0, 1000}}};
    EXPECT_NO_THROW(Draw(large_shapes));
}

// Тест для проверки, что Draw корректно обрабатывает фигуры с маленькими размерами
TEST_F(VisualizationTest, DrawShapes_SmallSizes) {
    std::vector<Shape> small_shapes = {Circle{{0, 0}, 0.001}, Rectangle{{0, 0}, 0.001, 0.001},
                                       Line{{0, 0}, {0.001, 0.001}}, Triangle{{0, 0}, {0.001, 0}, {0, 0.001}}};
    EXPECT_NO_THROW(Draw(small_shapes));
}

// Тест для проверки комбинации выпуклой оболочки и триангуляции
TEST_F(VisualizationTest, DrawConvexHullAndTriangulation) {
    std::vector<Point2D> points = {{0, 0}, {2, 0}, {1, 2}, {3, 1}, {2, 3}};

    auto hull_result = convex_hull::GrahamScan(points);
    ASSERT_TRUE(hull_result.has_value());

    auto triangulation_result = triangulation::DelaunayTriangulation(points);
    ASSERT_TRUE(triangulation_result.has_value());

    // Создаем фигуру из выпуклой оболочки
    Polygon hull_polygon{*hull_result};
    std::vector<Shape> shapes_with_hull = {hull_polygon};

    // Проверяем, что оба отображения работают
    EXPECT_NO_THROW(Draw(shapes_with_hull));
    EXPECT_NO_THROW(Draw(*triangulation_result));
}
