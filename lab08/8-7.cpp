#include<iostream>
using namespace std;
class Point{
private:
    int a , b;
public:
    Point(int r = 0 , int l = 0) : a(r) , b(l){}
    Point& operator++(){
        int Oa = a , Ob = b;
        a = Oa + Ob;
        b = Oa - Ob;
        return *this;
    }
    Point& operator--(){
        int Oa = a , Ob = b;
        a = -(Oa + Ob);
        b = -(Oa - Ob);
        return *this;
    }
    Point operator++(int){
        Point temp = *this;
        ++(*this);
        return temp;
    }
    Point operator--(int){
        Point temp = *this;
        --(*this);
        return temp;
    }
    friend ostream& operator<<(ostream& out, const Point& p){
        out << "(" << p.a << "," << p.b << ")";
        return out;
    }
};
int main(){
    Point test(17,3);
    cout << ++test << endl;
    cout << --test << endl;
    cout << test++ << endl;
    cout << test << endl;
    cout << test-- << endl;
    cout << test << endl;
}
