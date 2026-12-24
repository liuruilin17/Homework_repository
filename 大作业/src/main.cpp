#include "console.h"
#include <iostream>

int main() {
    try {
        pet::App app("saves");
        app.run();
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
