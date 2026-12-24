#include "experiment.h"
#include <iomanip>
#include <ostream>
#include <stdexcept>

namespace pet {
namespace {

std::vector<Command> parsePattern(const std::string& pattern) {
    if (pattern.empty() || pattern.size() > 100) {
        throw std::invalid_argument("循环指令长度须为 1 至 100");
    }
    std::vector<Command> commands;
    for (char letter : pattern) {
        Command command;
        if (!parseCommand(letter, command)) {
            throw std::invalid_argument("循环指令仅允许 F、P、R、W、A");
        }
        commands.push_back(command);
    }
    return commands;
}

void countRisks(Trial& trial, const Turn& turn) {
    bool hungry = turn.after.hunger >= 80;
    bool tired = turn.after.energy <= 20;
    bool unhappy = turn.after.mood <= 20;
    if (hungry) {
        ++trial.hungry;
    }
    if (tired) {
        ++trial.tired;
    }
    if (unhappy) {
        ++trial.unhappy;
    }
    if (trial.firstRisk == 0 && (hungry || tired || unhappy)) {
        trial.firstRisk = turn.number;
    }
}

void printTrial(std::ostream& out, const Trial& trial) {
    out << "\n  指令循环 " << trial.title << '\n';
    out << "  前 " << trial.samples.size() << " 步（编号从模拟开始计算）\n";
    for (const auto& turn : trial.samples) {
        printTurn(out, turn);
    }
    out << "  最终属性  " << describe(trial.end) << '\n';
    if (trial.firstRisk == 0) {
        out << "  模拟期间没有回合以预警状态结束。\n";
    } else {
        out << "  首次预警在第 " << trial.firstRisk << " 步结束时。\n";
    }
}

void printComparison(std::ostream& out, const std::string& title, int left, int right) {
    out << "  " << title << std::setw(12) << left
        << std::setw(10) << right << std::setw(12) << left - right << '\n';
}

void printDifferences(std::ostream& out, const Trial& plan, const Trial& automatic) {
    out << "\n  指标          自定义      自主    前者减后者\n";
    printComparison(out, "过饿次数", plan.hungry, automatic.hungry);
    printComparison(out, "疲劳次数", plan.tired, automatic.tired);
    printComparison(out, "低落次数", plan.unhappy, automatic.unhappy);
    printComparison(out, "状态切换", plan.summary.changes, automatic.summary.changes);
    printComparison(out, "拒绝请求", plan.summary.redirected, automatic.summary.redirected);
    for (int i = 0; i < 4; ++i) {
        auto name = label(static_cast<State>(i)) + "次数";
        printComparison(out, name, plan.summary.frequency[i],
                         automatic.summary.frequency[i]);
    }
    out << "  预警按每步结束后的属性统计，同一步可触发多项预警。\n"
        << "  过饿为饥饿 >= 80，疲劳为精力 <= 20，低落为情绪 <= 20。\n";
}

} // namespace

Trial simulate(const Pet& pet, const std::string& pattern, int length) {
    if (length < 1 || length > 10000) {
        throw std::invalid_argument("模拟长度须为 1 至 10000");
    }
    auto commands = parsePattern(pattern);
    Trial trial;
    trial.title = pattern;
    trial.end = pet.current();
    State previous = pet.state();
    for (int i = 0; i < length; ++i) {
        // 使用模运算轮流取指令，不复制历史，也不改变当前宠物。
        Command request = commands[i % commands.size()];
        Decision choice = Rules::decide(previous, trial.end, request);
        auto next = Rules::apply(trial.end, choice.state);
        Turn turn{i + 1, request, previous, trial.end, choice, next};
        trial.summary.include(turn);
        countRisks(trial, turn);
        if (i < 5) {
            trial.samples.push_back(turn);
        }
        trial.end = next;
        previous = choice.state;
    }
    return trial;
}

void comparePlans(std::ostream& out, const Pet& pet,
                  const std::string& pattern, int length) {
    auto plan = simulate(pet, pattern, length);
    auto automatic = simulate(pet, "A", length);
    out << "\n  模拟 " << length << " 步，起点 "
        << label(pet.state()) << "  " << describe(pet.current()) << '\n';
    printTrial(out, plan);
    printTrial(out, automatic);
    printDifferences(out, plan, automatic);
    out << "  模拟结束，原存档及回合数保持不变。\n";
}

} // namespace pet
