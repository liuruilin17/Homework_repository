#include <iostream>
using namespace std;

class DataType {
    enum Kind { Character, Integer, Floating } kind;
    union {
        char ch;
        int num;
        double value;
    };
public:
    DataType(char c) : kind(Character), ch(c) {}
    DataType(int n) : kind(Integer), num(n) {}
    DataType(double d) : kind(Floating), value(d) {}
    void show() const {
        switch (kind) {
            case Character: cout << "char: " << ch; break;
            case Integer: cout << "int: " << num; break;
            case Floating: cout << "double: " << value; break;
        }
        cout << endl;
    }
};

int main() {
    DataType a('A'), b(42), c(3.14);
    a.show();
    b.show();
    c.show();
}
