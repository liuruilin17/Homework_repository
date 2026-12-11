#include <iostream>
class Cat {
public:
    Cat() { ++numOfCats; }
    Cat(const Cat&) : Cat() {}
    ~Cat() { --numOfCats; }
    static int getNumOfCats() { return numOfCats; }
private:
    static int numOfCats;
};
int Cat::numOfCats = 0;
int main() {
    std::cout << "Start: " << Cat::getNumOfCats() << '\n';
    {
        Cat first;
        std::cout << "One cat: " << Cat::getNumOfCats() << '\n';
        {
            Cat second;
            Cat copy = second;
            std::cout << "After copy: "
                      << Cat::getNumOfCats() << '\n';
        }
        std::cout << "Inner scope ended: "
                  << Cat::getNumOfCats() << '\n';
    }
    std::cout << "Both scopes ended: "
              << Cat::getNumOfCats() << '\n';
}
