#pragma once
#include "analysis.h"

namespace pet {

// 在同一份快照上比较不同的操作顺序，快照不写入存档。
struct Trial {
    std::string title;
    Summary summary;
    Stats end;
    int hungry = 0;
    int tired = 0;
    int unhappy = 0;
    int firstRisk = 0;
    std::vector<Turn> samples;
};

Trial simulate(const Pet& pet, const std::string& pattern, int length);
void comparePlans(std::ostream& out, const Pet& pet,
                  const std::string& pattern, int length);

} // namespace pet
