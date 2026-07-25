#include "geometry.hpp"
#include <format>
#include <gtest/gtest.h>

using namespace geometry;

class GeometryTest : public ::testing::Test {
protected:
    void SetUp() override {
        p1 = Point2D{1.0, 2.0};
        p2 = Point2D{4.0, 6.0};
        p3 = Point2D{1.0, 2.0};  // Same as p1
    }

    Point2D p1, p2, p3;
};

TEST_F(GeometryTest, Point2D_Construction) {
    Point2D p{3.5, 7.2};
    EXPECT_DOUBLE_EQ(p.x, 3.5);
    EXPECT_DOUBLE_EQ(p.y, 7.2);
}

TEST_F(GeometryTest, Point2D_DefaultConstruction) {
    Point2D p;
    EXPECT_DOUBLE_EQ(p.x, 0.0);
    EXPECT_DOUBLE_EQ(p.y, 0.0);
}

TEST_F(GeometryTest, Point2D_Comparison) {
    EXPECT_TRUE(p1 == p3);
    EXPECT_FALSE(p1 == p2);
    EXPECT_TRUE(p1 < p2);
    EXPECT_FALSE(p2 < p1);
}

TEST_F(GeometryTest, Point2D_Arithmetic) {
    Point2D sum = p1 + p2;
    EXPECT_DOUBLE_EQ(sum.x, 5.0);
    EXPECT_DOUBLE_EQ(sum.y, 8.0);

    Point2D diff = p2 - p1;
    EXPECT_DOUBLE_EQ(diff.x, 3.0);
    EXPECT_DOUBLE_EQ(diff.y, 4.0);

    Point2D scaled = p1 * 2.0;
    EXPECT_DOUBLE_EQ(scaled.x, 2.0);
    EXPECT_DOUBLE_EQ(scaled.y, 4.0);

    Point2D divided = p2 / 2.0;
    EXPECT_DOUBLE_EQ(divided.x, 2.0);
    EXPECT_DOUBLE_EQ(divided.y, 3.0);
}

TEST_F(GeometryTest, Point2D_DotProduct) {
    EXPECT_DOUBLE_EQ(p1.Dot(p2), 4.0 + 12.0);  // 1*4 + 2*6 = 16
}

TEST_F(GeometryTest, Point2D_CrossProduct) {
    EXPECT_DOUBLE_EQ(p1.Cross(p2), 1.0 * 6.0 - 2.0 * 4.0);  // 6 - 8 = -2
}

TEST_F(GeometryTest, Point2D_Length) {
    Point2D p{3.0, 4.0};
    EXPECT_DOUBLE_EQ(p.Length(), 5.0);
}

TEST_F(GeometryTest, Point2D_DistanceTo) {
    EXPECT_DOUBLE_EQ(p1.DistanceTo(p2), 5.0);  // sqrt(3^2 + 4^2) = 5
}

TEST_F(GeometryTest, Point2D_Normalize) {
    Point2D p{3.0, 4.0};
    Point2D normalized = p.Normalize();
    EXPECT_NEAR(normalized.x, 0.6, 1e-10);
    EXPECT_NEAR(normalized.y, 0.8, 1e-10);
}

TEST_F(GeometryTest, Point2D_NormalizeZero) {
    Point2D p{0.0, 0.0};
    Point2D normalized = p.Normalize();
    EXPECT_DOUBLE_EQ(normalized.x, 0.0);
    EXPECT_DOUBLE_EQ(normalized.y, 0.0);
}

TEST_F(GeometryTest, Point2D_Format) {
    Point2D p{3.5, 7.2};
    std::string result = std::format("{}", p);
    EXPECT_EQ(result, "(3.50, 7.20)");
}

TEST_F(GeometryTest, Point2D_VectorFormat) {
    std::vector<Point2D> points = {{1.0, 2.0}, {3.0, 4.0}, {5.0, 6.0}};
    std::string result = std::format("{}", points);
    EXPECT_EQ(result, "(1.00, 2.00), (3.00, 4.00), (5.00, 6.00)");
}

TEST_F(GeometryTest, Point2D_VectorFormatNewLine) {
    std::vector<Point2D> points = {{1.0, 2.0}, {3.0, 4.0}};
    std::string result = std::format("{:new_line}", points);
    std::string expected = "\t(1.00, 2.00)\n\t(3.00, 4.00)\n";
    EXPECT_EQ(result, expected);
}

// Тесты для Line
TEST_F(GeometryTest, Line_Construction) {
    Line l{p1, p2};
    EXPECT_EQ(l.start, p1);
    EXPECT_EQ(l.end, p2);
}

TEST_F(GeometryTest, Line_Length) {
    Line l{{0, 0}, {3, 4}};
    EXPECT_DOUBLE_EQ(l.Length(), 5.0);
}

TEST_F(GeometryTest, Line_Direction) {
    Line l{{0, 0}, {3, 4}};
    Point2D dir = l.Direction();
    EXPECT_NEAR(dir.x, 0.6, 1e-10);
    EXPECT_NEAR(dir.y, 0.8, 1e-10);
}

TEST_F(GeometryTest, Line_BoundBox) {
    Line l{{1, 2}, {4, 6}};
    BoundingBox bb = l.BoundBox();
    EXPECT_DOUBLE_EQ(bb.min_x, 1.0);
    EXPECT_DOUBLE_EQ(bb.min_y, 2.0);
    EXPECT_DOUBLE_EQ(bb.max_x, 4.0);
    EXPECT_DOUBLE_EQ(bb.max_y, 6.0);
}

TEST_F(GeometryTest, Line_Height) {
    Line l{{0, 2}, {3, 8}};
    EXPECT_DOUBLE_EQ(l.Height(), 8.0);
}

TEST_F(GeometryTest, Line_Center) {
    Line l{{0, 0}, {4, 6}};
    Point2D center = l.Center();
    EXPECT_DOUBLE_EQ(center.x, 2.0);
    EXPECT_DOUBLE_EQ(center.y, 3.0);
}

TEST_F(GeometryTest, Line_Vertices) {
    Line l{{1, 2}, {4, 6}};
    auto verts = l.Vertices();
    EXPECT_EQ(verts[0], (Point2D{1, 2}));
    EXPECT_EQ(verts[1], (Point2D{4, 6}));
}

// Тесты для Triangle
TEST_F(GeometryTest, Triangle_Construction) {
    Triangle t{{0, 0}, {3, 0}, {0, 4}};
    EXPECT_EQ(t.a, (Point2D{0, 0}));
    EXPECT_EQ(t.b, (Point2D{3, 0}));
    EXPECT_EQ(t.c, (Point2D{0, 4}));
}

TEST_F(GeometryTest, Triangle_Area) {
    Triangle t{{0, 0}, {3, 0}, {0, 4}};
    EXPECT_DOUBLE_EQ(t.Area(), 6.0);
}

TEST_F(GeometryTest, Triangle_BoundBox) {
    Triangle t{{1, 2}, {5, 3}, {3, 7}};
    BoundingBox bb = t.BoundBox();
    EXPECT_DOUBLE_EQ(bb.min_x, 1.0);
    EXPECT_DOUBLE_EQ(bb.min_y, 2.0);
    EXPECT_DOUBLE_EQ(bb.max_x, 5.0);
    EXPECT_DOUBLE_EQ(bb.max_y, 7.0);
}

TEST_F(GeometryTest, Triangle_Height) {
    Triangle t{{0, 2}, {3, 1}, {1, 8}};
    EXPECT_DOUBLE_EQ(t.Height(), 8.0);
}

TEST_F(GeometryTest, Triangle_Center) {
    Triangle t{{0, 0}, {3, 0}, {0, 3}};
    Point2D center = t.Center();
    EXPECT_DOUBLE_EQ(center.x, 1.0);
    EXPECT_DOUBLE_EQ(center.y, 1.0);
}

// Тесты для Rectangle
TEST_F(GeometryTest, Rectangle_Construction) {
    Rectangle r{{0, 0}, 3.0, 4.0};
    EXPECT_EQ(r.bottom_left, (Point2D{0, 0}));
    EXPECT_DOUBLE_EQ(r.width, 3.0);
    EXPECT_DOUBLE_EQ(r.height, 4.0);
}

TEST_F(GeometryTest, Rectangle_TopRight) {
    Rectangle r{{1, 2}, 3.0, 4.0};
    Point2D tr = r.TopRight();
    EXPECT_DOUBLE_EQ(tr.x, 4.0);
    EXPECT_DOUBLE_EQ(tr.y, 6.0);
}

TEST_F(GeometryTest, Rectangle_BoundBox) {
    Rectangle r{{1, 2}, 3.0, 4.0};
    BoundingBox bb = r.BoundBox();
    EXPECT_DOUBLE_EQ(bb.min_x, 1.0);
    EXPECT_DOUBLE_EQ(bb.min_y, 2.0);
    EXPECT_DOUBLE_EQ(bb.max_x, 4.0);
    EXPECT_DOUBLE_EQ(bb.max_y, 6.0);
}

TEST_F(GeometryTest, Rectangle_Vertices) {
    Rectangle r{{1, 2}, 3.0, 4.0};
    auto verts = r.Vertices();
    EXPECT_EQ(verts[0], (Point2D{1, 2}));
    EXPECT_EQ(verts[1], (Point2D{4, 2}));
    EXPECT_EQ(verts[2], (Point2D{4, 6}));
    EXPECT_EQ(verts[3], (Point2D{1, 6}));
}

TEST_F(GeometryTest, Rectangle_Center) {
    Rectangle r{{0, 0}, 4.0, 6.0};
    Point2D center = r.Center();
    EXPECT_DOUBLE_EQ(center.x, 2.0);
    EXPECT_DOUBLE_EQ(center.y, 3.0);
}

// Тесты для Circle
TEST_F(GeometryTest, Circle_Construction) {
    Circle c{{1, 2}, 5.0};
    EXPECT_EQ(c.center_p, (Point2D{1, 2}));
    EXPECT_DOUBLE_EQ(c.radius, 5.0);
}

TEST_F(GeometryTest, Circle_BoundBox) {
    Circle c{{1, 2}, 5.0};
    BoundingBox bb = c.BoundBox();
    EXPECT_DOUBLE_EQ(bb.min_x, -4.0);
    EXPECT_DOUBLE_EQ(bb.min_y, -3.0);
    EXPECT_DOUBLE_EQ(bb.max_x, 6.0);
    EXPECT_DOUBLE_EQ(bb.max_y, 7.0);
}

TEST_F(GeometryTest, Circle_Height) {
    Circle c{{1, 2}, 5.0};
    EXPECT_DOUBLE_EQ(c.Height(), 7.0);
}

TEST_F(GeometryTest, Circle_Vertices) {
    Circle c{{0, 0}, 1.0};
    auto verts = c.Vertices(4);
    EXPECT_EQ(verts.size(), 4);
    EXPECT_NEAR(verts[0].x, 1.0, 1e-10);
    EXPECT_NEAR(verts[0].y, 0.0, 1e-10);
    EXPECT_NEAR(verts[1].x, 0.0, 1e-10);
    EXPECT_NEAR(verts[1].y, 1.0, 1e-10);
}

// Тесты для RegularPolygon
TEST_F(GeometryTest, RegularPolygon_Construction) {
    RegularPolygon p{{0, 0}, 5.0, 6};
    EXPECT_EQ(p.center_p, (Point2D{0, 0}));
    EXPECT_DOUBLE_EQ(p.radius, 5.0);
    EXPECT_EQ(p.sides, 6);
}

TEST_F(GeometryTest, RegularPolygon_Vertices) {
    RegularPolygon p{{0, 0}, 1.0, 4};
    auto verts = p.Vertices();
    EXPECT_EQ(verts.size(), 4);
    EXPECT_NEAR(verts[0].x, 1.0, 1e-10);
    EXPECT_NEAR(verts[0].y, 0.0, 1e-10);
}

TEST_F(GeometryTest, RegularPolygon_BoundBox) {
    RegularPolygon p{{0, 0}, 5.0, 6};
    BoundingBox bb = p.BoundBox();
    EXPECT_DOUBLE_EQ(bb.min_x, -5.0);
    EXPECT_DOUBLE_EQ(bb.min_y, -5.0);
    EXPECT_DOUBLE_EQ(bb.max_x, 5.0);
    EXPECT_DOUBLE_EQ(bb.max_y, 5.0);
}

// Тесты для Polygon
TEST_F(GeometryTest, Polygon_Construction) {
    std::vector<Point2D> pts = {{0, 0}, {2, 0}, {2, 2}, {0, 2}};
    Polygon poly{pts};
    EXPECT_EQ(poly.Vertices().size(), 4);
}

TEST_F(GeometryTest, Polygon_BoundBox) {
    std::vector<Point2D> pts = {{1, 2}, {4, 3}, {5, 7}, {2, 6}};
    Polygon poly{pts};
    BoundingBox bb = poly.BoundBox();
    EXPECT_DOUBLE_EQ(bb.min_x, 1.0);
    EXPECT_DOUBLE_EQ(bb.min_y, 2.0);
    EXPECT_DOUBLE_EQ(bb.max_x, 5.0);
    EXPECT_DOUBLE_EQ(bb.max_y, 7.0);
}

TEST_F(GeometryTest, Polygon_Height) {
    std::vector<Point2D> pts = {{0, 0}, {2, 0}, {2, 5}, {0, 5}};
    Polygon poly{pts};
    EXPECT_DOUBLE_EQ(poly.Height(), 5.0);
}

TEST_F(GeometryTest, Polygon_Center) {
    std::vector<Point2D> pts = {{0, 0}, {4, 0}, {4, 6}, {0, 6}};
    Polygon poly{pts};
    Point2D center = poly.Center();
    EXPECT_DOUBLE_EQ(center.x, 2.0);
    EXPECT_DOUBLE_EQ(center.y, 3.0);
}

// Тесты для BoundingBox
TEST_F(GeometryTest, BoundingBox_Overlaps) {
    BoundingBox bb1{0, 0, 5, 5};
    BoundingBox bb2{3, 3, 7, 7};
    BoundingBox bb3{6, 6, 8, 8};

    EXPECT_TRUE(bb1.Overlaps(bb2));
    EXPECT_FALSE(bb1.Overlaps(bb3));
}

TEST_F(GeometryTest, BoundingBox_Width) {
    BoundingBox bb{1, 2, 5, 7};
    EXPECT_DOUBLE_EQ(bb.Width(), 4.0);
}

TEST_F(GeometryTest, BoundingBox_Height) {
    BoundingBox bb{1, 2, 5, 7};
    EXPECT_DOUBLE_EQ(bb.Height(), 5.0);
}

TEST_F(GeometryTest, BoundingBox_Center) {
    BoundingBox bb{1, 2, 5, 7};
    Point2D center = bb.Center();
    EXPECT_DOUBLE_EQ(center.x, 3.0);
    EXPECT_DOUBLE_EQ(center.y, 4.5);
}

TEST_F(GeometryTest, Point2D_LexicographicOrdering) {
    EXPECT_TRUE((Point2D{0, 10}) < (Point2D{1, -10}));
    EXPECT_TRUE((Point2D{1, 1}) < (Point2D{1, 2}));
}

TEST_F(GeometryTest, Polygon_HeightIsTopCoordinate) {
    Polygon polygon{{{-5, -10}, {-2, -3}, {-8, -4}}};
    EXPECT_DOUBLE_EQ(polygon.Height(), -3.0);
}

TEST_F(GeometryTest, EmptyPolygonIsSafe) {
    Polygon polygon{{}};
    EXPECT_TRUE(polygon.Vertices().empty());
    EXPECT_TRUE(polygon.Lines().Empty());
}

TEST_F(GeometryTest, ShapeEqualityUsesVariantEquality) {
    Shape first = Circle{{0, 0}, 1.0};
    Shape second = Circle{{0, 0}, 1.0};
    EXPECT_EQ(first, second);
}
