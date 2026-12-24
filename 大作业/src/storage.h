#pragma once
#include "pet.h"
#include <filesystem>
#include <iosfwd>

namespace pet {

namespace fs = std::filesystem;

void encode(std::ostream& out, const Pet& pet);
Pet decode(std::istream& in);
Pet load(const fs::path& path);
void save(const fs::path& path, const Pet& pet);
void exportLog(const fs::path& path, const Pet& pet);

class Slots {
public:
    explicit Slots(fs::path directory);
    fs::path path(int slot) const;
    fs::path report(int slot) const;
    bool exists(int slot) const;
    void list(std::ostream& out) const;
    bool duplicate(const std::string& name, int except) const;
private:
    fs::path folder;
};

} // namespace pet
