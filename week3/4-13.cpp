#include <iostream>
#include <iomanip>
using namespace std;

class Circle {
    double radius;
public:
    Circle(double r) : radius(r) {}
    double getArea() const {
        const double pi = 3.141592653589793;
        return pi * radius * radius;
    }
};

int main() {
    Circle c(3);
    cout << fixed << setprecision(4) << c.getArea() << endl;
}
