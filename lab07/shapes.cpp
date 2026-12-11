#include <iomanip>
#include <iostream>
class Shape {
public:
    virtual ~Shape() = default;
    virtual double getArea() const = 0;
};
class Rectangle : public Shape {
public:
    Rectangle(double width, double height)
        : width(width), height(height) {}
    double getArea() const override { return width * height; }
private:
    double width;
    double height;
};
class Circle : public Shape {
public:
    explicit Circle(double radius) : radius(radius) {}
    double getArea() const override { return pi * radius * radius; }
private:
    static constexpr double pi = 3.141592653589793;
    double radius;
};
class Square : public Rectangle {
public:
    explicit Square(double side) : Rectangle(side, side) {}
};
int main() {
    const Rectangle rectangle{4.0, 3.0};
    const Circle circle{2.0};
    const Square square{5.0};
    const Shape& shape = square;
    std::cout << std::fixed << std::setprecision(2)
              << "Rectangle: " << rectangle.getArea() << '\n'
              << "Circle: " << circle.getArea() << '\n'
              << "Square: " << shape.getArea() << '\n';
}
