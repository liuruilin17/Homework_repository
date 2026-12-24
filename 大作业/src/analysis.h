#pragma once
#include "pet.h"
#include <iosfwd>

namespace pet {

struct Range {
    int low = 100;
    int high = 0;
    long long sum = 0;
    void add(int value);
};

struct Summary {
    int count = 0;
    int automatic = 0;
    int redirected = 0;
    int changes = 0;
    int conflicts = 0;
    std::array<int, 4> frequency{};
    std::array<std::array<int, 4>, 4> transitions{};
    Range hunger, energy, mood;
    void include(const Turn& t);
};

Summary summarize(const Pet& pet, int first, int last);
void printSummary(std::ostream& out, const Summary& result);
void printTurn(std::ostream& out, const Turn& turn);
void printStatus(std::ostream& out, const Pet& pet);
void compareActions(std::ostream& out, const Pet& pet);
void printHistory(std::ostream& out, const Pet& pet, int first, int last);
void printHelp(std::ostream& out);

} // namespace pet
