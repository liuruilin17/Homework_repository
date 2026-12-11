#include <iostream>
#include <string>
using namespace std;
int countL(const string &s){
    int count = 0;
    for (char c : s){
        if ((c >= 'a' && c <= 'z')||(c >= 'A' && c <= 'Z')){
            count += 1;
        }
    }
    return count;
}
int main(){
    string s;
    getline(cin,s);
    cout << countL(s) << endl;
}
