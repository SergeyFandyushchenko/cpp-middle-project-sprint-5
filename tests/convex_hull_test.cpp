#include "convex_hull.hpp"
#include <gtest/gtest.h>
#include <vector>

using namespace geometry;
using namespace geometry::convex_hull;

class ConvexHullTest : public ::testing::Test {
protected:
    std::vector<Point2D> GetSquarePoints() { return {{0, 0}, {1, 0}, {1, 1}, {0, 1}}; }

    std::vector<Point2D> GetTrianglePoints() { return {{0, 0}, {2, 0}, {1, 2}}; }

    std::vector<Point2D> GetComplexPoints() { return {{0, 0}, {2, 0}, {3, 1}, {2, 2}, {0, 2}, {1, 1}}; }
};

TEST_F(ConvexHullTest, CrossProduct) {
    Point2D p1{0, 0};
    Point2D middle{1, 1};
    Point2D p2{2, 2};

    // Collinear points
    EXPECT_NEAR(CrossProduct(p1, middle, p2), 0.0, 1e-10);

    Point2D p3{0, 2};
    // Counter-clockwise
    EXPECT_GT(CrossProduct(p1, middle, p3), 0.0);

    Point2D p4{2, 0};
    // Clockwise
    EXPECT_LT(CrossProduct(p1, middle, p4), 0.0);
}

TEST_F(ConvexHullTest, GrahamScan_Triangle) {
    auto points = GetTrianglePoints();
    auto result = GrahamScan(points);

    ASSERT_TRUE(result.has_value());
    auto hull = result.value();
    EXPECT_EQ(hull.size(), 3);

    // Проверяем, что все точки принадлежат оболочке
    for (const auto &p : points) {
        bool found = std::any_of(hull.begin(), hull.end(), [&p](const Point2D &h) {
            return std::abs(h.x - p.x) < 1e-10 && std::abs(h.y - p.y) < 1e-10;
        });
        EXPECT_TRUE(found) << "Point (" << p.x << ", " << p.y << ") not in hull";
    }
}

TEST_F(ConvexHullTest, GrahamScan_Square) {
    auto points = GetSquarePoints();
    auto result = GrahamScan(points);

    ASSERT_TRUE(result.has_value());
    auto hull = result.value();
    EXPECT_EQ(hull.size(), 4);

    // Проверяем порядок обхода (должен быть против часовой стрелки)
    for (size_t i = 0; i < hull.size(); ++i) {
        size_t j = (i + 1) % hull.size();
        size_t k = (i + 2) % hull.size();
        EXPECT_GT(CrossProduct(hull[i], hull[j], hull[k]), 0.0);
    }
}

TEST_F(ConvexHullTest, GrahamScan_Complex) {
    auto points = GetComplexPoints();
    auto result = GrahamScan(points);

    ASSERT_TRUE(result.has_value());
    auto hull = result.value();

    // Пять крайних точек образуют выпуклую оболочку.
    EXPECT_EQ(hull.size(), 5);

    // Проверяем, что внутренняя точка (1,1) не входит в оболочку
    bool inner_found = std::any_of(hull.begin(), hull.end(), [](const Point2D &p) {
        return std::abs(p.x - 1.0) < 1e-10 && std::abs(p.y - 1.0) < 1e-10;
    });
    EXPECT_FALSE(inner_found);
}

TEST_F(ConvexHullTest, GrahamScan_LessThanThreePoints) {
    std::vector<Point2D> points = {{0, 0}, {1, 1}};
    auto result = GrahamScan(points);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), "At least three points are required for convex hull.");
}

TEST_F(ConvexHullTest, GrahamScan_CollinearPoints) {
    std::vector<Point2D> points = {{0, 0}, {1, 0}, {2, 0}, {3, 0}};
    auto result = GrahamScan(points);

    ASSERT_TRUE(result.has_value());
    auto hull = result.value();
    // Все точки коллинеарны, оболочка должна содержать только крайние точки
    EXPECT_EQ(hull.size(), 2);
}

TEST_F(ConvexHullTest, StackForGrahamScan) {
    StackForGrahamScan stack;
    EXPECT_EQ(stack.Size(), 0);

    stack.Push({0, 0});
    EXPECT_EQ(stack.Size(), 1);
    EXPECT_EQ(stack.Top(), (Point2D{0, 0}));

    stack.Push({1, 1});
    EXPECT_EQ(stack.Size(), 2);
    EXPECT_EQ(stack.Top(), (Point2D{1, 1}));
    EXPECT_EQ(stack.NextToTop(), (Point2D{0, 0}));

    stack.Pop();
    EXPECT_EQ(stack.Size(), 1);
    EXPECT_EQ(stack.Top(), (Point2D{0, 0}));

    auto extracted = stack.Extract();
    EXPECT_EQ(extracted.size(), 1);
}