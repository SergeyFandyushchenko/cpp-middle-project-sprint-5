#include "queries.hpp"
#include <cmath>
#include <gtest/gtest.h>

using namespace geometry;
using namespace geometry::queries;

class QueriesTest : public ::testing::Test {
protected:
    Point2D origin{0, 0};
    Point2D p1{3, 4};
    Shape line = Line{{0, 0}, {5, 5}};
    Shape triangle = Triangle{{0, 0}, {3, 0}, {0, 4}};
    Shape rect = Rectangle{{0, 0}, 4.0, 3.0};
    Shape circle = Circle{{2, 2}, 2.0};
};

TEST_F(QueriesTest, DistanceToPoint_Line) {
    double dist = DistanceToPoint(line, origin);
    EXPECT_NEAR(dist, 0.0, 1e-10);  // Линия проходит через начало координат

    double dist2 = DistanceToPoint(line, Point2D{0, 5});
    EXPECT_NEAR(dist2, std::sqrt(12.5), 1e-10);  // Расстояние до отрезка y=x
}

TEST_F(QueriesTest, DistanceToPoint_Triangle) {
    double dist = DistanceToPoint(triangle, origin);
    EXPECT_NEAR(dist, 0.0, 1e-10);

    double dist2 = DistanceToPoint(triangle, Point2D{1, 1});
    EXPECT_NEAR(dist2, 1.0, 1e-10);  // Расстояние до гипотенузы
}

TEST_F(QueriesTest, DistanceToPoint_Rectangle) {
    double dist = DistanceToPoint(rect, origin);
    EXPECT_NEAR(dist, 0.0, 1e-10);

    double dist2 = DistanceToPoint(rect, Point2D{5, 1});
    EXPECT_NEAR(dist2, 1.0, 1e-10);
}

TEST_F(QueriesTest, DistanceToPoint_Circle) {
    double dist = DistanceToPoint(circle, Point2D{2, 2});
    EXPECT_NEAR(dist, 0.0, 1e-10);

    double dist2 = DistanceToPoint(circle, Point2D{5, 2});
    EXPECT_NEAR(dist2, 1.0, 1e-10);
}

TEST_F(QueriesTest, GetBoundBox_Line) {
    BoundingBox bb = GetBoundBox(line);
    EXPECT_DOUBLE_EQ(bb.min_x, 0.0);
    EXPECT_DOUBLE_EQ(bb.min_y, 0.0);
    EXPECT_DOUBLE_EQ(bb.max_x, 5.0);
    EXPECT_DOUBLE_EQ(bb.max_y, 5.0);
}

TEST_F(QueriesTest, GetBoundBox_Triangle) {
    BoundingBox bb = GetBoundBox(triangle);
    EXPECT_DOUBLE_EQ(bb.min_x, 0.0);
    EXPECT_DOUBLE_EQ(bb.min_y, 0.0);
    EXPECT_DOUBLE_EQ(bb.max_x, 3.0);
    EXPECT_DOUBLE_EQ(bb.max_y, 4.0);
}

TEST_F(QueriesTest, GetBoundBox_Rectangle) {
    BoundingBox bb = GetBoundBox(rect);
    EXPECT_DOUBLE_EQ(bb.min_x, 0.0);
    EXPECT_DOUBLE_EQ(bb.min_y, 0.0);
    EXPECT_DOUBLE_EQ(bb.max_x, 4.0);
    EXPECT_DOUBLE_EQ(bb.max_y, 3.0);
}

TEST_F(QueriesTest, GetBoundBox_Circle) {
    BoundingBox bb = GetBoundBox(circle);
    EXPECT_DOUBLE_EQ(bb.min_x, 0.0);
    EXPECT_DOUBLE_EQ(bb.min_y, 0.0);
    EXPECT_DOUBLE_EQ(bb.max_x, 4.0);
    EXPECT_DOUBLE_EQ(bb.max_y, 4.0);
}

TEST_F(QueriesTest, GetHeight_Line) { EXPECT_DOUBLE_EQ(GetHeight(line), 5.0); }

TEST_F(QueriesTest, GetHeight_Triangle) { EXPECT_DOUBLE_EQ(GetHeight(triangle), 4.0); }

TEST_F(QueriesTest, GetHeight_Rectangle) { EXPECT_DOUBLE_EQ(GetHeight(rect), 3.0); }

TEST_F(QueriesTest, GetHeight_Circle) { EXPECT_DOUBLE_EQ(GetHeight(circle), 4.0); }

TEST_F(QueriesTest, BoundingBoxesOverlap) {
    Shape line = Line{{0, 0}, {2, 2}};
    Shape circle = Circle{{1, 1}, 1.0};
    Shape far_circle = Circle{{10, 10}, 1.0};

    EXPECT_TRUE(BoundingBoxesOverlap(line, circle));
    EXPECT_FALSE(BoundingBoxesOverlap(line, far_circle));
}

TEST_F(QueriesTest, DistanceBetweenShapes_Circles) {
    Shape c1 = Circle{{0, 0}, 2.0};
    Shape c2 = Circle{{5, 0}, 2.0};

    auto dist = DistanceBetweenShapes(c1, c2);
    ASSERT_TRUE(dist.has_value());
    EXPECT_NEAR(*dist, 1.0, 1e-10);
}

TEST_F(QueriesTest, DistanceBetweenShapes_Lines) {
    Shape l1 = Line{{0, 0}, {0, 5}};
    Shape l2 = Line{{3, 0}, {3, 5}};

    auto dist = DistanceBetweenShapes(l1, l2);
    ASSERT_TRUE(dist.has_value());
    EXPECT_NEAR(*dist, 3.0, 1e-10);
}

TEST_F(QueriesTest, DistanceBetweenShapes_Unsupported) {
    Shape line = Line{{0, 0}, {1, 1}};
    Shape circle = Circle{{0, 0}, 1.0};

    auto dist = DistanceBetweenShapes(line, circle);
    EXPECT_FALSE(dist.has_value());
}

TEST_F(QueriesTest, DistanceBetweenShapes_CrossingLinesIsZero) {
    Shape first = Line{{0, 0}, {5, 5}};
    Shape second = Line{{0, 5}, {5, 0}};
    auto distance = DistanceBetweenShapes(first, second);
    ASSERT_TRUE(distance.has_value());
    EXPECT_NEAR(*distance, 0.0, 1e-10);
}

TEST_F(QueriesTest, DistanceToPoint_PolygonUsesEdges) {
    Shape polygon = Polygon{{{0, 0}, {2, 0}, {2, 2}, {0, 2}}};
    EXPECT_NEAR(DistanceToPoint(polygon, Point2D{1, 1}), 1.0, 1e-10);
}
