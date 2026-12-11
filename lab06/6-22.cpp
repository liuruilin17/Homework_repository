#include <iostream>
#include <string>
using namespace std;
void reverse(string &s){
    if (s.size() <= 1){
        return;
    }
    char first = s[0];
    s.erase(0,1);
    reverse(s);
    s.push_back(first);
}
int main(){
    string s;
    getline(cin, s);
    reverse(s);
    cout << s << endl;
}
