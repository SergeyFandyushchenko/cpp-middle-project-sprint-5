#include "shape_utils.hpp"
#include <gtest/gtest.h>

using namespace geometry;
using namespace geometry::utils;

class ShapeUtilsTest : public ::testing::Test {
protected:
    std::string valid_input = "circle 0 0 1.5; line 1 2 3 4; triangle 0 0 1 0 0.5 1";
    std::string invalid_input = "circle 0 0; line 1 2 3 4; triangle 0 0 1 0";
    std::string mixed_input = "circle 0 0 1.5; badshape; line 1 2 3 4";
};

TEST_F(ShapeUtilsTest, ParseShapes_Valid) {
    auto shapes = ParseShapes(valid_input);
    EXPECT_EQ(shapes.size(), 3);

    EXPECT_TRUE(std::holds_alternative<Circle>(shapes[0]));
    EXPECT_TRUE(std::holds_alternative<Line>(shapes[1]));
    EXPECT_TRUE(std::holds_alternative<Triangle>(shapes[2]));
}

TEST_F(ShapeUtilsTest, ParseShapes_InvalidSkipped) {
    auto shapes = ParseShapes(mixed_input);
    EXPECT_EQ(shapes.size(), 2);  // "badshape" должен быть пропущен
}

TEST_F(ShapeUtilsTest, ParseShapes_Empty) {
    auto shapes = ParseShapes("");
    EXPECT_TRUE(shapes.empty());
}

TEST_F(ShapeUtilsTest, ParseShapes_Circle) {
    auto shapes = ParseShapes("circle 1.0 2.0 3.5");
    ASSERT_EQ(shapes.size(), 1);

    auto *circle = std::get_if<Circle>(&shapes[0]);
    ASSERT_NE(circle, nullptr);
    EXPECT_NEAR(circle->center_p.x, 1.0, 1e-10);
    EXPECT_NEAR(circle->center_p.y, 2.0, 1e-10);
    EXPECT_NEAR(circle->radius, 3.5, 1e-10);
}

TEST_F(ShapeUtilsTest, ParseShapes_Circle_InvalidRadius) {
    auto shapes = ParseShapes("circle 0 0 -1.0");
    EXPECT_TRUE(shapes.empty());
}

TEST_F(ShapeUtilsTest, ParseShapes_Line) {
    auto shapes = ParseShapes("line 1 2 3 4");
    ASSERT_EQ(shapes.size(), 1);

    auto *line = std::get_if<Line>(&shapes[0]);
    ASSERT_NE(line, nullptr);
    EXPECT_NEAR(line->start.x, 1.0, 1e-10);
    EXPECT_NEAR(line->start.y, 2.0, 1e-10);
    EXPECT_NEAR(line->end.x, 3.0, 1e-10);
    EXPECT_NEAR(line->end.y, 4.0, 1e-10);
}

TEST_F(ShapeUtilsTest, ParseShapes_Triangle) {
    auto shapes = ParseShapes("triangle 0 0 1 0 0.5 1");
    ASSERT_EQ(shapes.size(), 1);

    auto *triangle = std::get_if<Triangle>(&shapes[0]);
    ASSERT_NE(triangle, nullptr);
    EXPECT_NEAR(triangle->a.x, 0.0, 1e-10);
    EXPECT_NEAR(triangle->a.y, 0.0, 1e-10);
    EXPECT_NEAR(triangle->b.x, 1.0, 1e-10);
    EXPECT_NEAR(triangle->b.y, 0.0, 1e-10);
    EXPECT_NEAR(triangle->c.x, 0.5, 1e-10);
    EXPECT_NEAR(triangle->c.y, 1.0, 1e-10);
}

TEST_F(ShapeUtilsTest, ParseShapes_Rectangle) {
    auto shapes = ParseShapes("rectangle 0 0 3.0 4.0");
    ASSERT_EQ(shapes.size(), 1);

    auto *rect = std::get_if<Rectangle>(&shapes[0]);
    ASSERT_NE(rect, nullptr);
    EXPECT_NEAR(rect->bottom_left.x, 0.0, 1e-10);
    EXPECT_NEAR(rect->bottom_left.y, 0.0, 1e-10);
    EXPECT_NEAR(rect->width, 3.0, 1e-10);
    EXPECT_NEAR(rect->height, 4.0, 1e-10);
}

TEST_F(ShapeUtilsTest, ParseShapes_Rectangle_InvalidDimensions) {
    auto shapes = ParseShapes("rectangle 0 0 -1.0 4.0");
    EXPECT_TRUE(shapes.empty());
}

TEST_F(ShapeUtilsTest, ParseShapes_Polygon) {
    auto shapes = ParseShapes("polygon 1 2 3.0 5");
    ASSERT_EQ(shapes.size(), 1);

    auto *poly = std::get_if<RegularPolygon>(&shapes[0]);
    ASSERT_NE(poly, nullptr);
    EXPECT_NEAR(poly->center_p.x, 1.0, 1e-10);
    EXPECT_NEAR(poly->center_p.y, 2.0, 1e-10);
    EXPECT_NEAR(poly->radius, 3.0, 1e-10);
    EXPECT_EQ(poly->sides, 5);
}

TEST_F(ShapeUtilsTest, ParseShapes_Polygon_InvalidSides) {
    auto shapes = ParseShapes("polygon 0 0 1.0 2");  // Сторон < 3
    EXPECT_TRUE(shapes.empty());
}

TEST_F(ShapeUtilsTest, ParseShapes_WhitespaceHandling) {
    auto shapes = ParseShapes("  circle 0 0 1.5  ;  line 1 2 3 4  ");
    EXPECT_EQ(shapes.size(), 2);
}

// Тесты для FindAllCollisions уже есть, но добавим еще несколько
TEST_F(ShapeUtilsTest, FindAllCollisions_OverlappingRectangles) {
    std::vector<Shape> shapes = {Rectangle{{0, 0}, 3.0, 3.0}, Rectangle{{2, 2}, 3.0, 3.0}, Rectangle{{5, 5}, 1.0, 1.0}};

    auto collisions = FindAllCollisions(shapes);
    // Вторая и третья рамки касаются в точке (5, 5), что тоже считается overlap.
    EXPECT_EQ(collisions.size(), 2);
}

TEST_F(ShapeUtilsTest, FindAllCollisions_NoCollisions) {
    std::vector<Shape> shapes = {Circle{{0, 0}, 1.0}, Circle{{10, 0}, 1.0}, Circle{{0, 10}, 1.0}};

    auto collisions = FindAllCollisions(shapes);
    EXPECT_EQ(collisions.size(), 0);
}

TEST_F(ShapeUtilsTest, FindHighestShape_Empty) {
    std::vector<Shape> shapes;
    auto result = FindHighestShape(shapes);
    EXPECT_FALSE(result.has_value());
}

TEST_F(ShapeUtilsTest, FindHighestShape_Tie) {
    std::vector<Shape> shapes = {Circle{{0, 0}, 5.0}, Circle{{10, 0}, 5.0}};

    auto result = FindHighestShape(shapes);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 0);  // Первая из равных
}