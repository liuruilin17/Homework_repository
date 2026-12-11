#include <iostream>
using namespace std;

class Tree {
    int ages;
public:
    Tree(int a = 0) : ages(a) {}
    void grow(int years) {
        ages += years;
    }
    void age() const {
        cout << "Age: " << ages << endl;
    }
};

int main() {
    Tree tree(5);
    tree.age();
    tree.grow(3);
    tree.age();
}
