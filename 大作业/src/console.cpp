#include "console.h"
#include "analysis.h"
#include "experiment.h"
#include <algorithm>
#include <charconv>
#include <cctype>
#include <iostream>
#include <utility>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace pet {

using std::cout;
using std::string;

namespace {

string trim(string line) {
    auto first = line.find_first_not_of(" \t\r\n");
    if (first == string::npos) {
        return {};
    }
    auto last = line.find_last_not_of(" \t\r\n");
    return line.substr(first, last - first + 1);
}

#ifdef _WIN32
// 宽字符读取中文，避免旧控制台在 UTF-8 输入模式下丢失汉字。
string windowsLine(HANDLE input) {
    std::wstring line;
    for (;;) {
        wchar_t buffer[256];
        DWORD count = 0;
        if (!ReadConsoleW(input, buffer, 256, &count, nullptr) || !count) {
            throw InputEnd{};
        }
        line.append(buffer, count);
        if (line.back() == L'\n') {
            break;
        }
    }
    if (line.front() == 26) {
        throw InputEnd{};
    }
    int length = static_cast<int>(line.size());
    int bytes = WideCharToMultiByte(CP_UTF8, 0, line.data(), length,
                                    nullptr, 0, nullptr, nullptr);
    string result(bytes, '\0');
    WideCharToMultiByte(CP_UTF8, 0, line.data(), length,
                        result.data(), bytes, nullptr, nullptr);
    return result;
}
#endif

std::vector<Command> translate(string text) {
    std::vector<Command> commands;
    for (unsigned char ch : text) {
        if (ch == ' ') {
            continue;
        }
        Command cmd;
        if (!parseCommand(static_cast<char>(std::toupper(ch)), cmd)) {
            throw std::runtime_error("存在未知字母，整段操作已取消");
        }
        commands.push_back(cmd);
        if (commands.size() > 100) {
            throw std::runtime_error("每次最多输入 100 条指令");
        }
    }
    return commands;
}

} // namespace

Console::Console() {
#ifdef _WIN32
    oldPage = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
#endif
}

Console::~Console() {
    cout.flush();
#ifdef _WIN32
    if (oldPage) {
        SetConsoleOutputCP(oldPage);
    }
#endif
}

string Console::line(const string& prompt) {
    cout << prompt << std::flush;
#ifdef _WIN32
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(input, &mode)) {
        return trim(windowsLine(input));
    }
#endif
    string text;
    if (!std::getline(std::cin, text)) {
        throw InputEnd{};
    }
    return trim(text);
}

int Console::number(const string& prompt, int low, int high) {
    for (;;) {
        string input = line(prompt);
        int value = 0;
        const char* end = input.data() + input.size();
        auto parsed = std::from_chars(input.data(), end, value);
        if (parsed.ec == std::errc() && parsed.ptr == end
            && value >= low && value <= high) {
            return value;
        }
        cout << "  请输入 " << low << " 至 " << high << " 之间的整数。\n";
    }
}

bool Console::confirm(const string& prompt) {
    return number(prompt + "  1 确认 / 0 取消 > ", 0, 1) == 1;
}

App::App(fs::path directory) : slots(std::move(directory)) {}

void App::run() {
    try {
        for (;;) {
            cout << "\n  /\\_/\\    虚拟宠物系统  ·  选择档位\n"
                 << "  ( o.o )   数值顺序为饥饿 / 精力 / 情绪\n"
                 << "  ----------------------------------------------------\n";
            slots.list(cout);
            cout << "  [4]  验收演示（不写入存档）\n"
                 << "  [5]  饲养手册\n"
                 << "  [0]  退出\n";
            slot = io.number("  请选择 > ", 0, 5);
            if (slot == 0) {
                return;
            }
            if (slot == 4) {
                demo();
            } else if (slot == 5) {
                printHelp(cout);
            } else {
                try {
                    openSlot();
                } catch (const std::exception& ex) {
                    cout << "  未能进入档位，原文件保留。"
                         << ex.what() << '\n';
                }
            }
        }
    } catch (const InputEnd&) {
        cout << "\n  输入结束。\n";
    }
}

string App::askName() {
    for (;;) {
        string name = io.line("  宠物名字（1 至 12 字，回车取消）> ");
        if (name.empty()) {
            return {};
        }
        if (!validName(name)) {
            cout << "  名字过长或含无效字符，请重新输入。\n";
        } else if (slots.duplicate(name, slot)) {
            cout << "  其他档位已有同名宠物。\n";
        } else {
            return name;
        }
    }
}

Stats App::chooseStart() {
    cout << "  1 日常 45/70/65    2 又饿又困 90/10/50    3 自定义\n";
    int mode = io.number("  选择初始属性 > ", 1, 3);
    if (mode == 1) {
        return {};
    }
    if (mode == 2) {
        return {90, 10, 50};
    }
    Stats start;
    start.hunger = io.number("  饥饿 > ", 0, 100);
    start.energy = io.number("  精力 > ", 0, 100);
    start.mood = io.number("  情绪 > ", 0, 100);
    return start;
}

void App::openSlot() {
    auto path = slots.path(slot);
    if (slots.exists(slot)) {
        Pet pet = load(path);
        cout << "  读档成功，欢迎回来！\n";
        session(pet);
        return;
    }
    string name = askName();
    if (name.empty()) {
        return;
    }
    Pet pet(name, chooseStart());
    saveCurrent(pet);
    session(pet);
}

void App::menu() const {
    cout << "\n  [1] 喂食    [2] 玩耍    [3] 休息    [4] 等待    [5] 自主\n"
         << "  [6] 状态    [7] 日志    [8] 统计    [9] 连续操作\n"
         << "  [10] 预览   [11] 改名   [12] 撤销   [13] 导出日志\n"
         << "  [14] 手册   [15] 另建宠物替换本档   [16] 方案对比\n"
         << "  [0] 保存并返回\n";
}

void App::saveCurrent(const Pet& pet) {
    save(slots.path(slot), pet);
}

void App::session(Pet& pet) {
    printStatus(cout, pet);
    for (;;) {
        menu();
        int choice = io.number("  操作 > ", 0, 16);
        try {
            if (choice >= 1 && choice <= 5) {
                play(pet, {static_cast<Command>(choice - 1)});
                continue;
            }
            switch (choice) {
                case 0:
                    saveCurrent(pet);
                    cout << "  已保存至档位 " << slot << "。\n";
                    return;
                case 6:
                    printStatus(cout, pet);
                    break;
                case 7:
                    query(pet);
                    break;
                case 8:
                    review(pet);
                    break;
                case 9:
                    sequence(pet);
                    break;
                case 10:
                    compareActions(cout, pet);
                    break;
                case 11:
                    renamePet(pet);
                    break;
                case 12:
                    undo(pet);
                    break;
                case 13:
                    exportCurrent(pet);
                    break;
                case 14:
                    printHelp(cout);
                    break;
                case 16: {
                    cout << "  从当前状态分别模拟指定循环与全自主策略，不影响存档。\n";
                    auto pattern = io.line("  输入大写指令循环（例如 FPRW，回车取消）> ");
                    if (!pattern.empty()) {
                        int steps = io.number("  模拟步数 > ", 1, 10000);
                        comparePlans(cout, pet, pattern, steps);
                    }
                    break;
                }
                case 15: {
                    string name = askName();
                    if (name.empty()) {
                        break;
                    }
                    Pet replacement(name, chooseStart());
                    if (io.confirm("  确认清除本档原有记录并替换？")) {
                        saveCurrent(replacement);
                        pet = std::move(replacement);
                        printStatus(cout, pet);
                    }
                    break;
                }
            }
        } catch (const std::exception& ex) {
            cout << "  操作未完成。" << ex.what() << '\n';
        }
    }
}

void App::play(Pet& pet, const std::vector<Command>& commands) {
    int old = pet.rounds();
    try {
        for (Command cmd : commands) {
            pet.step(cmd);
        }
        saveCurrent(pet);
    } catch (...) {
        // 整组指令一起提交，保存失败时恢复原回合。
        while (pet.rounds() > old) {
            pet.undo();
        }
        throw;
    }
    printHistory(cout, pet, old + 1, pet.rounds());
    printStatus(cout, pet);
}

void App::sequence(Pet& pet) {
    cout << "  F 喂食  P 玩耍  R 休息  W 等待  A 自主\n";
    auto commands = translate(io.line("  输入 1 至 100 条指令，回车取消 > "));
    if (!commands.empty()) {
        play(pet, commands);
    }
}

void App::query(const Pet& pet) {
    if (!pet.rounds()) {
        cout << "  还没有行为记录。\n";
        return;
    }
    int first = io.number("  起始回合（0 查看最近十条）> ", 0, pet.rounds());
    if (first == 0) {
        printHistory(cout, pet, std::max(1, pet.rounds() - 9), pet.rounds());
        return;
    }
    int last = io.number("  结束回合 > ", first, pet.rounds());
    int filter = io.number("  0 全部  1 进食  2 睡眠  3 玩耍  4 空闲 > ", 0, 4);
    int hits = 0;
    for (int i = first; i <= last; ++i) {
        const Turn& turn = pet.history()[i - 1];
        if (filter == 0 || filter == static_cast<int>(turn.choice.state) + 1) {
            printTurn(cout, turn);
            ++hits;
        }
    }
    cout << "  符合条件的记录共 " << hits << " 条。\n";
}

void App::review(const Pet& pet) {
    int first = 1;
    int last = pet.rounds();
    if (last > 1 && io.confirm("  是否仅统计指定区间？")) {
        first = io.number("  起始回合 > ", 1, last);
        last = io.number("  结束回合 > ", first, last);
    }
    printSummary(cout, summarize(pet, first, last));
}

void App::renamePet(Pet& pet) {
    auto name = askName();
    if (name.empty() || name == pet.name()) {
        return;
    }
    auto old = pet.name();
    pet.rename(name);
    try {
        saveCurrent(pet);
    } catch (...) {
        pet.rename(old);
        throw;
    }
    printStatus(cout, pet);
}

void App::undo(Pet& pet) {
    if (!pet.rounds()) {
        cout << "  没有可以撤销的操作。\n";
        return;
    }
    printTurn(cout, pet.history().back());
    if (io.confirm("  撤销这一回合并更新存档？")) {
        auto command = pet.history().back().request;
        pet.undo();
        try {
            saveCurrent(pet);
        } catch (...) {
            pet.step(command);
            throw;
        }
        printStatus(cout, pet);
    }
}

void App::exportCurrent(const Pet& pet) {
    if (pet.rounds() == 0) {
        cout << "  日志为空，暂无可导出内容。\n";
        return;
    }
    auto path = slots.report(slot);
    if (fs::exists(path) && !io.confirm("  覆盖上次导出的 CSV 文件？")) {
        return;
    }
    exportLog(path, pet);
    cout << "  已导出至 " << path.generic_string() << '\n';
}

void App::demo() {
    struct Example {
        string title;
        Stats start;
        string commands;
    };
    const Example examples[] = {
        {"连续喂食", {}, "FFF"},
        {"又饿又困", {90, 10, 50}, "AAA"},
        {"触及上下限", {95, 3, 2}, "WWRRR"},
        {"同分时的选择", {50, 50, 50}, "A"},
        {"自主照料", {}, "AAAAAAAAAA"}
    };
    for (const auto& example : examples) {
        cout << "\n  " << example.title << "  " << example.commands << '\n';
        Pet sample("团子", example.start);
        for (Command cmd : translate(example.commands)) {
            sample.step(cmd);
        }
        printHistory(cout, sample, 1, sample.rounds());
    }
    cout << "\n  读档演示请进入任一空档，操作后选 0 返回，再次进入同一档位。\n";
}

} // namespace pet
