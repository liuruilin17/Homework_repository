#include <iostream>
struct Base1 { int x; };
struct Base2 { float y; };
struct Derived : Base1, Base2 {};
int main() {
    auto* pd = new Derived{};
    pd->x = 1;
    pd->y = 2.0f;
    Base2* pb = pd;
    std::cout << pd->y << ' ' << pb->y << '\n';
    delete pd;
}
