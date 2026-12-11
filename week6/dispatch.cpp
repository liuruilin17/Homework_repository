#include <iostream>
class BaseClass {
public:
    void fn1() const { std::cout << "BaseClass::fn1\n"; }
    virtual void fn2() const { std::cout << "BaseClass::fn2\n"; }
    virtual ~BaseClass() = default;
};
class DerivedClass : public BaseClass {
public:
    void fn1() const { std::cout << "DerivedClass::fn1\n"; }
    void fn2() const override { std::cout << "DerivedClass::fn2\n"; }
};
int main() {
    DerivedClass object;
    BaseClass* base = &object;
    DerivedClass* derived = &object;
    std::cout << "DerivedClass object\n";
    object.fn1();
    object.fn2();
    std::cout << "BaseClass pointer\n";
    base->fn1();
    base->fn2();
    std::cout << "DerivedClass pointer\n";
    derived->fn1();
    derived->fn2();
}
