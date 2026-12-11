#include <iostream>
#include <stdexcept>
using namespace std;

class CPU {
    unsigned int frequency : 12;
    unsigned int is64 : 1;
    unsigned int coreCode : 2;
    unsigned int hyperThread : 1;
public:
    CPU(int mhz, int bits, int cores, bool ht) {
        if (mhz <= 0 || mhz > 3000 ||
            (bits != 32 && bits != 64) ||
            (cores != 1 && cores != 2 && cores != 4))
            throw invalid_argument("Invalid CPU");
        frequency = mhz;
        is64 = (bits == 64);
        coreCode = cores == 1 ? 0 : (cores == 2 ? 1 : 2);
        hyperThread = ht;
    }
    void show() const {
        cout << frequency << " MHz, " << (is64 ? 64 : 32)
             << " bits, " << (1 << coreCode) << " cores, HT: "
             << (hyperThread ? "yes" : "no") << endl;
    }
};

int main() {
    CPU cpu(3000, 64, 4, true);
    cpu.show();
    cout << "sizeof(CPU) = " << sizeof(CPU) << endl;
}
