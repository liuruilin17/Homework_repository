#include <iostream>
#include <string>
using namespace std;

struct Date {
    int year, month, day;
    void show() const {
        cout << year << '-' << month << '-' << day;
    }
};

class Person {
    string number, gender, id;
    Date birthday;
public:
    Person() : birthday{0, 0, 0} {}
    Person(const Person& p) = default;
    ~Person() = default;

    bool input() {
        return bool(cin >> number >> gender >> birthday.year
                        >> birthday.month >> birthday.day >> id);
    }
    inline void show(string label = "Person") const {
        cout << label << ": " << number << ' ' << gender << ' ';
        birthday.show();
        cout << ' ' << id << endl;
    }
};

int main() {
    Person p;
    if (!p.input()) return 1;
    Person copy(p);
    p.show();
    copy.show("Copy");
}
