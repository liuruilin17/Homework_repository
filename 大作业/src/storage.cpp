#include "storage.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace pet {

void encode(std::ostream& out, const Pet& pet) {
    auto start = pet.initial();
    out << "PET 1\n" << pet.name() << '\n';
    out << start.hunger << ' ' << start.energy << ' '
        << start.mood << ' ' << pet.rounds() << '\n';
    for (const Turn& t : pet.history()) {
        out << t.number << ' ' << code(t.request) << ' '
            << static_cast<int>(t.choice.state) << ' '
            << t.after.hunger << ' ' << t.after.energy << ' '
            << t.after.mood << '\n';
    }
    out << "END\n";
}

namespace {

std::string readLine(std::istream& in) {
    std::string line;
    if (!std::getline(in, line)) {
        throw std::runtime_error("文件不完整");
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

template<class... Fields>
void fields(std::istream& in, Fields&... values) {
    std::istringstream row(readLine(in));
    std::string extra;
    if (!(row >> ... >> values) || row >> extra) {
        throw std::runtime_error("存档字段异常");
    }
}

void replayRow(std::istream& in, Pet& pet) {
    int number, state;
    Stats saved;
    std::string token;
    fields(in, number, token, state, saved.hunger, saved.energy, saved.mood);
    if (number != pet.rounds() + 1) {
        throw std::runtime_error("回合重复或缺失");
    }
    Command cmd;
    if (token.size() != 1 || !parseCommand(token[0], cmd)) {
        throw std::runtime_error("存档中有未知指令");
    }
    pet.step(cmd);
    if (static_cast<int>(pet.state()) != state || !(pet.current() == saved)) {
        throw std::runtime_error("第 " + std::to_string(number) + " 回合与重放结果不符");
    }
}

// 写完并关闭临时文件后才替换目标，避免中途失败截断原存档。
template<class Writer>
void writeFile(const fs::path& path, Writer write) {
    if (path.has_parent_path()) {
        fs::create_directories(path.parent_path());
    }
    fs::path temp = path;
    temp += ".tmp";
    std::ofstream out(temp, std::ios::binary);
    if (!out) {
        throw std::runtime_error("无法创建临时文件，请检查目录写权限");
    }
    write(out);
    out.close();
    if (!out) {
        throw std::runtime_error("写入失败，请检查可用空间");
    }
#ifdef _WIN32
    bool ok = MoveFileExW(temp.c_str(), path.c_str(),
                          MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
    std::error_code error;
    fs::rename(temp, path, error);
    bool ok = !error;
#endif
    if (!ok) {
        throw std::runtime_error("替换文件失败，请检查文件是否被占用");
    }
}

} // namespace

Pet decode(std::istream& in) {
    if (readLine(in) != "PET 1") {
        throw std::runtime_error("存档版本不匹配");
    }
    auto name = readLine(in);
    Stats start;
    int count;
    fields(in, start.hunger, start.energy, start.mood, count);
    if (count < 0 || count > Pet::maxRounds) {
        throw std::runtime_error("存档回合数越界");
    }
    Pet result(name, start);
    for (int i = 0; i < count; ++i) {
        replayRow(in, result);
    }
    if (readLine(in) != "END" || in.peek() != EOF || in.bad()) {
        throw std::runtime_error("文件末尾异常");
    }
    return result;
}

Pet load(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("无法打开存档");
    }
    if (fs::file_size(path) > 4 * 1024 * 1024) {
        throw std::runtime_error("文件超过存档大小限制");
    }
    return decode(in);
}

void save(const fs::path& path, const Pet& pet) {
    writeFile(path, [&](std::ostream& out) {
        encode(out, pet);
    });
}

void exportLog(const fs::path& path, const Pet& pet) {
    writeFile(path, [&](std::ostream& out) {
        out << "\xef\xbb\xbf回合,请求,原状态,实际行为,饥饿,精力,情绪,原因\n";
        for (const auto& t : pet.history()) {
            out << t.number << ',' << label(t.request) << ','
                << label(t.previous) << ',' << label(t.choice.state) << ','
                << t.after.hunger << ',' << t.after.energy << ','
                << t.after.mood << ",\"" << t.choice.reason << "\"\n";
        }
    });
}

Slots::Slots(fs::path directory) : folder(std::move(directory)) {}

fs::path Slots::path(int slot) const {
    if (slot < 1 || slot > 3) {
        throw std::out_of_range("档位必须为 1 至 3");
    }
    return folder / ("slot" + std::to_string(slot) + ".pet");
}

fs::path Slots::report(int slot) const {
    auto csv = path(slot);
    csv.replace_extension(".csv");
    return csv;
}

bool Slots::exists(int slot) const {
    return fs::exists(path(slot));
}

void Slots::list(std::ostream& out) const {
    for (int i = 1; i <= 3; ++i) {
        out << "  [" << i << "]  ";
        try {
            if (!exists(i)) {
                out << "空档 · 创建宠物";
            } else {
                auto pet = load(path(i));
                out << pet.name() << "   第 " << pet.rounds() << " 回合   "
                    << label(pet.state()) << "   " << describe(pet.current());
            }
        } catch (const std::exception& ex) {
            out << "无法读取 · " << ex.what();
        }
        out << '\n';
    }
}

bool Slots::duplicate(const std::string& name, int except) const {
    for (int i = 1; i <= 3; ++i) {
        if (i == except || !exists(i)) {
            continue;
        }
        try {
            if (load(path(i)).name() == name) {
                return true;
            }
        } catch (const std::exception&) {
            // 损坏的档位保留原件，不影响其他档位。
        }
    }
    return false;
}

} // namespace pet
