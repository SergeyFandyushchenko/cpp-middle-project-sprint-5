#include "triangulation.hpp"
#include <gtest/gtest.h>
#include <vector>

using namespace geometry;
using namespace geometry::triangulation;

class TriangulationTest : public ::testing::Test {
protected:
    std::vector<Point2D> GetSquarePoints() { return {{0, 0}, {1, 0}, {1, 1}, {0, 1}}; }

    std::vector<Point2D> GetTrianglePoints() { return {{0, 0}, {2, 0}, {1, 2}}; }

    std::vector<Point2D> GetComplexPoints() { return {{0, 0}, {3, 0}, {3, 3}, {0, 3}, {1, 1}, {2, 2}}; }
};

TEST_F(TriangulationTest, DelaunayTriangle_ContainsPoint) {
    DelaunayTriangle tri{{0, 0}, {2, 0}, {0, 2}};

    // Точка внутри треугольника
    EXPECT_TRUE(tri.ContainsPoint({0.5, 0.5}));
    // Точка на границе
    EXPECT_TRUE(tri.ContainsPoint({1, 0}));
    // Точка вне треугольника
    EXPECT_FALSE(tri.ContainsPoint({2, 2}));
}

TEST_F(TriangulationTest, DelaunayTriangle_Circumcenter) {
    DelaunayTriangle tri{{0, 0}, {2, 0}, {0, 2}};
    Point2D center = tri.Circumcenter();
    EXPECT_NEAR(center.x, 1.0, 1e-10);
    EXPECT_NEAR(center.y, 1.0, 1e-10);
}

TEST_F(TriangulationTest, DelaunayTriangle_Circumradius) {
    DelaunayTriangle tri{{0, 0}, {2, 0}, {0, 2}};
    double radius = tri.Circumradius();
    EXPECT_NEAR(radius, std::sqrt(2.0), 1e-10);
}

TEST_F(TriangulationTest, DelaunayTriangle_SharesEdge) {
    DelaunayTriangle tri1{{0, 0}, {1, 0}, {0, 1}};
    DelaunayTriangle tri2{{1, 0}, {1, 1}, {0, 1}};
    DelaunayTriangle tri3{{2, 0}, {3, 0}, {2, 1}};

    EXPECT_TRUE(tri1.SharesEdge(tri2));
    EXPECT_FALSE(tri1.SharesEdge(tri3));
}

TEST_F(TriangulationTest, DelaunayTriangle_Vertices) {
    DelaunayTriangle tri{{0, 0}, {1, 0}, {0, 1}};
    auto verts = tri.vertices();
    EXPECT_EQ(verts.size(), 3);
    EXPECT_EQ(verts[0], (Point2D{0, 0}));
    EXPECT_EQ(verts[1], (Point2D{1, 0}));
    EXPECT_EQ(verts[2], (Point2D{0, 1}));
}

TEST_F(TriangulationTest, DelaunayTriangulation_Triangle) {
    auto points = GetTrianglePoints();
    auto result = DelaunayTriangulation(points);

    ASSERT_TRUE(result.has_value());
    auto triangles = result.value();
    EXPECT_EQ(triangles.size(), 1);
}

TEST_F(TriangulationTest, DelaunayTriangulation_Square) {
    auto points = GetSquarePoints();
    auto result = DelaunayTriangulation(points);

    ASSERT_TRUE(result.has_value());
    auto triangles = result.value();
    EXPECT_EQ(triangles.size(), 2);

    // Все исходные точки должны использоваться как вершины триангуляции.
    for (const auto &point : points) {
        const bool used = std::ranges::any_of(triangles, [&](const DelaunayTriangle &triangle) {
            const auto vertices = triangle.Vertices();
            return std::ranges::find(vertices, point) != vertices.end();
        });
        EXPECT_TRUE(used);
    }
}

TEST_F(TriangulationTest, DelaunayTriangulation_Complex) {
    auto points = GetComplexPoints();
    auto result = DelaunayTriangulation(points);

    ASSERT_TRUE(result.has_value());
    auto triangles = result.value();

    // Количество треугольников должно быть: 2n - 2 - h
    // где n - количество точек, h - количество точек на выпуклой оболочке
    // Для наших 6 точек с 4 точками на оболочке: 2*6 - 2 - 4 = 6
    EXPECT_EQ(triangles.size(), 6);
}

TEST_F(TriangulationTest, DelaunayTriangulation_LessThanThreePoints) {
    std::vector<Point2D> points = {{0, 0}, {1, 1}};
    auto result = DelaunayTriangulation(points);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), "At least three points are required for triangulation.");
}

TEST_F(TriangulationTest, Edge_Construction) {
    Edge e1{{0, 0}, {1, 1}};
    Edge e2{{1, 1}, {0, 0}};  // Должны быть одинаковыми

    EXPECT_TRUE(e1 == e2);
    EXPECT_FALSE(e1 < e2);
}

TEST_F(TriangulationTest, Edge_Comparison) {
    Edge e1{{0, 0}, {1, 1}};
    Edge e2{{0, 0}, {2, 2}};
    Edge e3{{1, 0}, {2, 2}};

    EXPECT_TRUE(e1 < e2);
    EXPECT_TRUE(e2 < e3);
}

// TODO: