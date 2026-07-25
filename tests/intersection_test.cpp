#include "intersections.hpp"
#include <gtest/gtest.h>
#include <stdexcept>

using namespace geometry;
using namespace geometry::intersections;

class IntersectionTest : public ::testing::Test {
protected:
    Shape line1 = Line{{0, 0}, {5, 5}};
    Shape line2 = Line{{0, 5}, {5, 0}};
    Shape line3 = Line{{0, 0}, {5, 0}};
    Shape circle1 = Circle{{2, 2}, 2.0};
    Shape circle2 = Circle{{5, 2}, 2.0};
    Shape triangle = Triangle{{0, 0}, {3, 0}, {0, 3}};
    Shape rect = Rectangle{{0, 0}, 3.0, 3.0};
};

TEST_F(IntersectionTest, LineLine_Intersect) {
    auto result = GetIntersectPoint(line1, line2);
    ASSERT_TRUE(result.has_value());
    EXPECT_NEAR(result->x, 2.5, 1e-10);
    EXPECT_NEAR(result->y, 2.5, 1e-10);
}

TEST_F(IntersectionTest, LineLine_Parallel) {
    auto result = GetIntersectPoint(line1, Line{{0, 1}, {5, 6}});
    EXPECT_FALSE(result.has_value());
}

TEST_F(IntersectionTest, LineLine_NoIntersect) {
    auto result = GetIntersectPoint(line3, Line{{0, 1}, {1, 1}});
    EXPECT_FALSE(result.has_value());
}

TEST_F(IntersectionTest, LineCircle_Intersect) {
    auto result = GetIntersectPoint(line1, circle1);
    ASSERT_TRUE(result.has_value());
    // Линия y=x пересекает окружность с центром (2,2) и радиусом 2
    // Точки пересечения: (0.586, 0.586) и (3.414, 3.414)
    // Обе точки находятся на отрезке от (0,0) до (5,5)
    EXPECT_TRUE((std::abs(result->x - 0.586) < 0.01) || (std::abs(result->x - 3.414) < 0.01));
}

TEST_F(IntersectionTest, LineCircle_Tangent) {
    Line tangent{{-2, 0}, {2, 0}};
    Circle circle{{0, 2}, 2.0};
    auto result = GetIntersectPoint(tangent, circle);
    ASSERT_TRUE(result.has_value());
    EXPECT_NEAR(result->x, 0.0, 1e-10);
    EXPECT_NEAR(result->y, 0.0, 1e-10);
}

TEST_F(IntersectionTest, LineCircle_NoIntersect) {
    Line far_line{{10, 10}, {12, 12}};
    auto result = GetIntersectPoint(far_line, circle1);
    EXPECT_FALSE(result.has_value());
}

TEST_F(IntersectionTest, CircleCircle_Intersect) {
    auto result = GetIntersectPoint(circle1, circle2);
    ASSERT_TRUE(result.has_value());
    // Возвращается одна из двух корректных точек пересечения.
    EXPECT_NEAR(result->x, 3.5, 1e-10);
    EXPECT_NEAR(result->y, 2.0 + std::sqrt(1.75), 1e-10);
    EXPECT_NEAR(result->DistanceTo(std::get<Circle>(circle1).center_p), std::get<Circle>(circle1).radius, 1e-10);
    EXPECT_NEAR(result->DistanceTo(std::get<Circle>(circle2).center_p), std::get<Circle>(circle2).radius, 1e-10);
}

TEST_F(IntersectionTest, CircleCircle_NoIntersect) {
    Circle far_circle{{10, 10}, 1.0};
    auto result = GetIntersectPoint(circle1, far_circle);
    EXPECT_FALSE(result.has_value());
}

TEST_F(IntersectionTest, CircleCircle_Tangent) {
    Circle c1{{0, 0}, 2.0};
    Circle c2{{4, 0}, 2.0};
    auto result = GetIntersectPoint(c1, c2);
    ASSERT_TRUE(result.has_value());
    EXPECT_NEAR(result->x, 2.0, 1e-10);
    EXPECT_NEAR(result->y, 0.0, 1e-10);
}

TEST_F(IntersectionTest, UnsupportedCombination) {
    Shape line = Line{{0, 0}, {1, 1}};
    Shape triangle = Triangle{{0, 0}, {1, 0}, {0, 1}};

    EXPECT_THROW(GetIntersectPoint(line, triangle), std::logic_error);
}

TEST_F(IntersectionTest, UnsupportedCombination2) {
    Shape rect1 = Rectangle{{0, 0}, 2.0, 2.0};
    Shape rect2 = Rectangle{{1, 1}, 2.0, 2.0};

    EXPECT_THROW(GetIntersectPoint(rect1, rect2), std::logic_error);
}

TEST_F(IntersectionTest, CircleCircle_CoincidentHasNoSingleIntersection) {
    Shape first = Circle{{0, 0}, 2.0};
    Shape second = Circle{{0, 0}, 2.0};
    EXPECT_FALSE(GetIntersectPoint(first, second).has_value());
}

TEST_F(IntersectionTest, DegenerateLineCircle) {
    Shape point_line = Line{{1, 0}, {1, 0}};
    Shape circle = Circle{{0, 0}, 1.0};
    auto result = GetIntersectPoint(point_line, circle);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, (Point2D{1, 0}));
}
