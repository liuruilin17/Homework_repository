#pragma once
#include "storage.h"

namespace pet {

struct InputEnd {};

class Console {
public:
    Console();
    ~Console();
    std::string line(const std::string& prompt);
    int number(const std::string& prompt, int low, int high);
    bool confirm(const std::string& prompt);
private:
    unsigned oldPage = 0;
};

class App {
public:
    explicit App(fs::path directory);
    void run();
private:
    Console io;
    Slots slots;
    int slot = 0;

    std::string askName();
    Stats chooseStart();
    void openSlot();
    void session(Pet& pet);
    void menu() const;
    void play(Pet& pet, const std::vector<Command>& commands);
    void sequence(Pet& pet);
    void query(const Pet& pet);
    void review(const Pet& pet);
    void renamePet(Pet& pet);
    void undo(Pet& pet);
    void saveCurrent(const Pet& pet);
    void exportCurrent(const Pet& pet);
    void demo();
};

} // namespace pet
