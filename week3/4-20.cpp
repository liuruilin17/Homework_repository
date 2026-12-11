#include <iostream>
using namespace std;

class Complex {
    double real, imag;
public:
    Complex(double r, double i = 0) : real(r), imag(i) {}
    void add(const Complex& other) {
        real += other.real;
        imag += other.imag;
    }
    void show() const {
        cout << real;
        if (imag >= 0) cout << '+';
        cout << imag << 'i' << endl;
    }
};

int main() {
    Complex c1(3, 5);
    Complex c2 = 4.5;
    c1.add(c2);
    c1.show();
}
