#include "../src/analysis.h"
#include "../src/experiment.h"
#include "../src/storage.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#endif

namespace {

using namespace pet;
using std::string;

void require(bool success, const string& message) {
    if (!success) {
        throw std::runtime_error(message);
    }
}

template<class Operation>
void mustFail(Operation op, const string& name) {
    try {
        op();
    } catch (const std::exception&) {
        return;
    }
    throw std::runtime_error("本应拒绝 " + name);
}

struct Case {
    string id;
    Stats start;
    string input;
    string states;
    Stats expected;
};

Case readCase(const string& line) {
    Case item;
    std::istringstream row(line);
    row >> item.id
        >> item.start.hunger >> item.start.energy >> item.start.mood
        >> item.input >> item.states
        >> item.expected.hunger >> item.expected.energy >> item.expected.mood;
    require(static_cast<bool>(row), "案例字段不足或类型错误");
    string tail;
    require(!(row >> tail), "案例存在多余字段");
    require(item.start.valid(), "初值越界");
    require(item.expected.valid(), "预期值越界");
    require(item.input.size() == item.states.size(), "指令和行为序列长度不同");
    return item;
}

std::vector<Case> readCases(const fs::path& path) {
    std::ifstream file(path);
    require(file.is_open(), "无法打开 tests/cases.txt，请从工程根目录启动");
    std::set<string> ids;
    std::vector<Case> items;
    string line;
    int number = 0;
    while (std::getline(file, line)) {
        ++number;
        if (line.empty() || line.front() == '#') {
            continue;
        }
        try {
            Case item = readCase(line);
            require(ids.insert(item.id).second, "编号重复");
            items.push_back(item);
        } catch (const std::exception& ex) {
            throw std::runtime_error("第 " + std::to_string(number)
                                     + " 行 " + ex.what());
        }
    }
    require(!items.empty(), "案例文件为空");
    require(!file.bad(), "读取案例失败");
    return items;
}

string serialize(const Pet& pet) {
    std::ostringstream out;
    encode(out, pet);
    return out.str();
}

Pet restore(const string& text) {
    std::istringstream in(text);
    return decode(in);
}

void runCommand(Pet& pet, char key) {
    Command cmd;
    require(parseCommand(key, cmd), "指令无效");
    auto before = pet.rounds();
    Turn forecast = pet.preview(cmd);
    require(pet.rounds() == before, "预览推进了回合");
    pet.step(cmd);
    const auto& turn = pet.history().back();
    require(turn.number == before + 1, "回合编号错误");
    require(turn.choice.state == forecast.choice.state, "预览行为不同");
    require(turn.after == forecast.after, "预览结果不同");
    require(!turn.choice.reason.empty(), "缺少原因");
    require(turn.after.valid(), "属性越界");
}

void checkCase(const Case& item) {
    Pet pet("团子", item.start);
    string actual;
    for (char key : item.input) {
        runCommand(pet, key);
        actual += string("ESPI").at(static_cast<int>(pet.state()));
    }
    require(actual == item.states, "行为应为 " + item.states + "，实为 " + actual);
    require(pet.current() == item.expected,
            "终值应为 " + describe(item.expected) + "，实为 " + describe(pet.current()));

    // 在每个可能的断点读档，再继续执行剩余指令。
    for (size_t stop = 0; stop <= item.input.size(); ++stop) {
        Pet first("团子", item.start);
        for (size_t i = 0; i < stop; ++i) {
            runCommand(first, item.input[i]);
        }
        Pet resumed = restore(serialize(first));
        for (size_t i = stop; i < item.input.size(); ++i) {
            runCommand(resumed, item.input[i]);
        }
        require(serialize(resumed) == serialize(pet), "重启前后记录不同");
        for (int i = 0; i < pet.rounds(); ++i) {
            auto& a = resumed.history()[i];
            auto& b = pet.history()[i];
            require(a.choice.reason == b.choice.reason, "重放原因不同");
        }
    }
    std::cout << item.id << "  " << actual << "  " << describe(pet.current()) << "  ";
}

void checkInvalidFiles() {
    const string header = "PET 1\n咪咪\n";
    const string line = "1 F 0 15 74 71\n";
    const string good = header + "45 70 65 1\n" + line + "END\n";
    require(restore(good).rounds() == 1, "有效文件读取失败");
    const std::vector<string> bad = {
        "",
        "PET 2\n咪咪\n45 70 65 0\nEND\n",
        "PET 1\n\n45 70 65 0\nEND\n",
        header + "-1 70 65 0\nEND\n",
        header + "45 101 65 0\nEND\n",
        header + "45 70 65 -1\nEND\n",
        header + "45 70 65 100001\nEND\n",
        header + "45 70 65 1\nEND\n",
        header + "45 70 65 1\n" + line,
        header + "45 70 65 2\n" + line + line + "END\n",
        header + "45 70 65 1\n1 F 0 15 74 70\nEND\n",
        header + "45 70 65 1\n1 F 3 15 74 71\nEND\n",
        header + "45 70 65 1\n1 Q 0 15 74 71\nEND\n",
        header + "45 70 65 1\n1 F 0 15 74 71 5\nEND\n",
        header + "45 70 65 1\n1 F 0 15 74\nEND\n",
        header + "45 70 65 0 abc\nEND\n",
        good + "extra"
    };
    int sequence = 0;
    for (const string& text : bad) {
        ++sequence;
        mustFail([&] { restore(text); }, "坏档 " + std::to_string(sequence));
    }
    std::cout << bad.size() << " 份坏档均被拒绝  ";
}

void checkNames() {
    require(validName("一二三四五六七八九十十一"), "12 字姓名被拒绝");
    require(validName("小 花"), "含空格姓名被拒绝");
    require(!validName("一二三四五六七八九十十一二"), "未限制长度");
    require(!validName("　"), "全角空格");
    require(!validName(""), "空串");
    require(!validName("  "), "空格");
    require(!validName("ABC\n"), "换行");
    require(!validName("\x80"), "单独的后续字节");
    require(!validName("\xe4\xbd"), "截断的汉字");
    require(!validName("\xed\xa0\x80"), "代理码点");
    require(!validName("\xf4\x90\x80\x80"), "越界码点");
    Pet pet("小 花");
    mustFail([&] { pet.rename(""); }, "改名为空");
    require(pet.name() == "小 花", "改名失败后未保留原名");
    pet.rename("雪球");
    require(restore(serialize(pet)).name() == "雪球", "改名未保存");
}

void checkSummary() {
    Pet pet("米糕");
    auto empty = summarize(pet, 1, 0);
    require(empty.count == 0, "空统计");
    for (char key : string("FFF")) {
        runCommand(pet, key);
    }
    auto all = summarize(pet, 1, 3);
    require(all.count == 3, "总数");
    require(all.hunger.low == 0, "最低值");
    require(all.hunger.high == 15, "最高值");
    require(all.hunger.sum == 23, "饥饿合计");
    require(all.changes == 2, "切换数");
    require(all.redirected == 1, "拒食次数");
    require(all.transitions[3][0] == 1, "空闲到进食");
    require(all.transitions[0][0] == 1, "进食到进食");
    require(all.transitions[0][3] == 1, "进食到空闲");
    require(all.frequency[0] == 2, "进食次数");
    auto part = summarize(pet, 2, 3);
    require(part.count == 2, "区间统计");
    require(part.energy.sum == 150, "区间精力");
    mustFail([&] { summarize(pet, 0, 3); }, "起点越界");
    mustFail([&] { summarize(pet, 1, 4); }, "终点越界");

    Pet sleepy("豆豆", {90, 10, 50});
    runCommand(sleepy, 'A');
    runCommand(sleepy, 'A');
    auto result = summarize(sleepy, 1, 2);
    require(result.conflicts == 1, "冲突次数");
    require(result.automatic == 2, "自主次数");
}

void checkUndo() {
    Pet pet("芝麻");
    auto original = serialize(pet);
    pet.undo();
    require(serialize(pet) == original, "空历史撤销");
    for (char key : string("FPRWA")) {
        auto previous = serialize(pet);
        runCommand(pet, key);
        auto now = serialize(pet);
        pet.undo();
        require(serialize(pet) == previous, "撤销未恢复");
        runCommand(pet, key);
        require(serialize(pet) == now, "重做结果不同");
    }
    while (pet.rounds()) {
        pet.undo();
    }
    require(serialize(pet) == original, "撤销至初始失败");
}

// 仅使用新建的临时目录，测试不会改动玩家存档。
struct TestDirectory {
    fs::path root;
    TestDirectory() {
        auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
        root = "test_" + std::to_string(tick);
        require(fs::create_directory(root), "未能创建测试目录");
    }
    ~TestDirectory() {
        std::error_code ec;
        fs::remove(root / "slot1.pet", ec);
        fs::remove(root / "slot1.csv", ec);
        fs::remove(root / "slot2.pet", ec);
        fs::remove(root, ec);
    }
};

void checkFiles() {
    TestDirectory temp;
    Slots slots(temp.root);
    require(!slots.exists(1), "意外存档");
    mustFail([&] { load(slots.path(1)); }, "不存在的文件");
    mustFail([&] { slots.path(4); }, "无效档号");
    Pet pet("云朵", {90, 10, 50});
    runCommand(pet, 'A');
    runCommand(pet, 'A');
    save(slots.path(1), pet);
    require(slots.duplicate("云朵", 2), "同名检查");
    require(!slots.duplicate("云朵", 1), "误判自身");
    Pet resumed = load(slots.path(1));
    require(resumed.current() == Stats{70, 49, 59}, "读档属性错误");
    runCommand(resumed, 'A');
    require(resumed.state() == State::Sleep, "读档丢失续睡状态");
    save(slots.path(1), resumed);
    require(load(slots.path(1)).rounds() == 3, "更新存档失败");
    exportLog(slots.report(1), resumed);
    std::ifstream file(slots.report(1));
    string line;
    int rows = 0;
    while (std::getline(file, line)) {
        ++rows;
    }
    require(rows == 4, "CSV 行数错误");
    std::ofstream(slots.path(2)) << "broken";
    std::ostringstream menu;
    slots.list(menu);
    require(menu.str().find("无法读取") != string::npos, "未提示坏档");
    require(menu.str().find("云朵") != string::npos, "坏档影响正常档位");
    require(!slots.duplicate("花花", 3), "坏档影响查重");
}

void checkThresholds() {
    // 相同属性，不同上一状态。续睡规则在 59 生效，在 60 解除。
    auto a = Rules::decide(State::Sleep, {10, 59, 0}, Command::Auto);
    auto b = Rules::decide(State::Idle, {10, 59, 0}, Command::Auto);
    auto c = Rules::decide(State::Sleep, {10, 60, 0}, Command::Auto);
    require(a.state == State::Sleep, "提前醒来");
    require(b.state == State::Play, "未按情绪选择");
    require(c.state == State::Play, "精力 60 仍强制续睡");
    for (int h = 0; h <= 100; ++h) {
        for (int e = 0; e <= 100; ++e) {
            for (int m : {0, 40, 60, 100}) {
                Stats s{h, e, m};
                auto result = Rules::decide(State::Idle, s, Command::Auto);
                if (h >= 80) {
                    require(result.state == State::Eat, "饥饿优先级错误");
                } else if (e <= 20) {
                    require(result.state == State::Sleep, "疲劳优先级错误");
                } else {
                    auto points = Rules::score(s);
                    int best = static_cast<int>(result.state);
                    for (int i = 0; i < 4; ++i) {
                        require(points[best] >= points[i], "没有选择最大值");
                        if (i < best) {
                            require(points[best] > points[i], "同分规则错误");
                        }
                    }
                }
                for (State action : {State::Eat, State::Play, State::Idle, State::Sleep}) {
                    require(Rules::apply(s, action).valid(), "属性越界");
                }
            }
        }
    }
}

void checkPlans() {
    Pet pet("团子");
    auto start = serialize(pet);
    auto result = simulate(pet, "FPRW", 4);
    require(result.end == Stats{49, 81, 89}, "循环模拟结果");
    auto waiting = simulate(pet, "W", 10);
    require(waiting.firstRisk == 5, "首次预警步数");
    require(waiting.hungry == 6, "过饿次数");
    require(waiting.tired == 2, "疲劳次数");
    require(waiting.unhappy == 2, "低落次数");
    require(serialize(pet) == start, "模拟修改了玩家记录");
    for (char key : std::string("AAAA")) {
        runCommand(pet, key);
    }
    auto prediction = simulate(pet, "A", 100);
    for (int i = 0; i < 100; ++i) {
        runCommand(pet, 'A');
    }
    require(pet.current() == prediction.end, "模拟与实际运行不符");
    require(prediction.samples.size() == 5, "预览条数");
    mustFail([&] { simulate(pet, "", 5); }, "空循环");
    mustFail([&] { simulate(pet, "X", 5); }, "非法指令");
    mustFail([&] { simulate(pet, "A", 0); }, "长度为零");
    mustFail([&] { simulate(pet, "A", 10001); }, "超长模拟");
}

void checkLongRun() {
    Pet pet("小满");
    for (int i = 0; i < Pet::maxRounds; ++i) {
        pet.step(Command::Auto);
    }
    mustFail([&] { pet.step(Command::Wait); }, "超出回合上限");
    require(pet.rounds() == Pet::maxRounds, "回合上限无效");
    auto text = serialize(pet);
    require(text.size() < 4 * 1024 * 1024, "达到上限时无法读档");
    require(serialize(restore(text)) == text, "长序列重放不一致");
    auto s = summarize(pet, 1, pet.rounds());
    std::cout << "\n100000 回合自主行为统计";
    printSummary(std::cout, s);
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    int passed = 0;
    int failed = 0;
    auto test = [&](const string& name, auto operation) {
        try {
            operation();
            std::cout << name << " PASS\n";
            ++passed;
        } catch (const std::exception& ex) {
            std::cout << name << " FAIL " << ex.what() << '\n';
            ++failed;
        }
    };
    try {
        auto items = readCases("tests/cases.txt");
        for (const auto& item : items) {
            test("序列 " + item.id, [&] { checkCase(item); });
        }
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 2;
    }
    test("异常存档", checkInvalidFiles);
    test("中文命名", checkNames);
    test("统计与区间", checkSummary);
    test("撤销与重做", checkUndo);
    test("文件读写", checkFiles);
    test("临界条件", checkThresholds);
    test("方案对比", checkPlans);
    test("长序列重放", checkLongRun);
    std::cout << "通过 " << passed << "  失败 " << failed << '\n';
    return failed == 0 ? 0 : 1;
}
