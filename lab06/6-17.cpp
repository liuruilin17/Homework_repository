#include <iostream>
using namespace std;
int main(){
    int a = 0;
    int *p = &a;
*p=9;
cout<<"the value at p:"<<*p;
return 0;
}
