#include <iostream>
#include "friends.hpp"
int main() {
    X x{0};
    Y y;
    Z z;
    std::cout << "Initial i: " << x.getI() << '\n';
    y.g(&x);
    std::cout << "After Y::g: " << x.getI() << '\n';
    z.f(&x);
    std::cout << "After Z::f: " << x.getI() << '\n';
    h(&x);
    std::cout << "After h: " << x.getI() << '\n';
}
