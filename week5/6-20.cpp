#include <iostream>
using namespace std;
class SimpleCircle {
private:
int *itsRadius;
public:
SimpleCircle (int r = 0){
    itsRadius = new int(r);
}
~SimpleCircle(){
    delete itsRadius;
}
SimpleCircle(const SimpleCircle &other){
    itsRadius = new int(*other.itsRadius);
}
SimpleCircle& operator = (const SimpleCircle &other){
    if (this != &other){
        *itsRadius = *other.itsRadius;
    }
    return *this;
}
void setR (int r){
    *itsRadius = r;
}
int getR () const {
    return *itsRadius;
}
double area() const{
    double r = *itsRadius;
    return 3.1415926 * r * r;
}
};
int main(){
    SimpleCircle a(3);
    SimpleCircle b = a;
    b.setR(5);
    SimpleCircle c;
    c = b;
    cout << "a" << " " << a.getR() << endl;
    cout << "b" << " " << b.getR() << endl;
    cout << "c" << " " << c.getR() << endl;
    cout << "b" << " " << b.area() << endl;
}
