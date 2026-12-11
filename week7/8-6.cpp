#include<iostream>
using namespace std;
class Shape{
    public:
    virtual double getArea() = 0;
    virtual double getPerim() = 0;
};
class Rectangle : public Shape{
    private:
    double length , width;
    public:
    Rectangle(double l = 0 , double w = 0) : length(l) , width(w){}
    double getArea() override {
        return length * width;
    }
    double getPerim() override {
        return (length + width) * 2;
    }
};
class Circle : public Shape{
    private:
    double rr;
    public:
    Circle(double r = 0) : rr(r){}
    double getArea() override {
        return 3.14 * rr * rr;
    }
    double getPerim() override {
        return 2 * 3.14 * rr;
    }
};
int main(){
    Rectangle fang(7,9);
    Circle yuan(17);
    Shape* shuzu[] = {&fang,&yuan};
    for(Shape* temp : shuzu){
        cout << temp->getArea() << endl;
        cout << temp->getPerim() << endl;
    }
}
