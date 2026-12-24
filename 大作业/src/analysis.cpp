#include "analysis.h"
#include <algorithm>
#include <iomanip>
#include <ostream>
#include <stdexcept>

namespace pet {

void Range::add(int value) {
    low = std::min(low, value);
    high = std::max(high, value);
    sum += value;
}

void Summary::include(const Turn& t) {
    ++count;
    if (t.request == Command::Auto) {
        ++automatic;
    }
    if ((t.request == Command::Play && t.choice.state != State::Play)
        || (t.request == Command::Feed && t.choice.state != State::Eat)) {
        ++redirected;
    }
    if (t.previous != t.choice.state) {
        ++changes;
    }
    if (t.before.hunger >= 80 && t.before.energy <= 20) {
        ++conflicts;
    }
    auto from = static_cast<size_t>(t.previous);
    auto to = static_cast<size_t>(t.choice.state);
    ++frequency.at(to);
    ++transitions.at(from).at(to);
    hunger.add(t.after.hunger);
    energy.add(t.after.energy);
    mood.add(t.after.mood);
}

Summary summarize(const Pet& pet, int first, int last) {
    Summary result;
    if (first < 1 || last > pet.rounds()) {
        throw std::out_of_range("统计区间越界");
    }
    for (int i = first; i <= last; ++i) {
        result.include(pet.history().at(i - 1));
    }
    return result;
}

namespace {

void showRange(std::ostream& out, std::string name, Range r, int n) {
    out << "  " << name << std::setw(10) << r.low << std::setw(10) << r.high
        << std::setw(12) << static_cast<double>(r.sum) / n << '\n';
}

void meter(std::ostream& out, std::string name, int value) {
    int filled = value / 5;
    out << "  " << name << "  [" << std::string(filled, '#')
        << std::string(20 - filled, '.') << "] "
        << std::setw(3) << value << " / 100\n";
}

std::string face(State state) {
    switch (state) {
        case State::Sleep: return "(-.-) zZ";
        case State::Play:  return "(^o^)/";
        case State::Eat:   return "(=^w^=)";
        case State::Idle:  return "(o.o)";
    }
    return "";
}

} // namespace

void printSummary(std::ostream& out, const Summary& s) {
    if (s.count == 0) {
        out << "还没有可统计的回合。\n";
        return;
    }
    const auto flags = out.flags();
    const auto digits = out.precision();
    out << std::fixed << std::setprecision(1);
    out << "\n  回合 " << s.count << "   自主 " << s.automatic
        << "   拒食或暂停玩耍 " << s.redirected << '\n'
        << "  状态切换 " << s.changes << "   回合开始时又饿又困 "
        << s.conflicts << "\n\n";
    out << "  属性    最小值    最大值      平均值\n";
    showRange(out, "饥饿", s.hunger, s.count);
    showRange(out, "精力", s.energy, s.count);
    showRange(out, "情绪", s.mood, s.count);
    out << "\n  转移次数（行是原状态，列是新状态）\n";
    out << "  原状态    进食    睡眠    玩耍    空闲\n";
    for (int i = 0; i < 4; ++i) {
        out << "    " << label(static_cast<State>(i));
        for (int n : s.transitions[i]) {
            out << std::setw(8) << n;
        }
        out << '\n';
    }
    out << "    合计";
    for (int n : s.frequency) {
        out << std::setw(8) << n;
    }
    out << '\n';
    out.flags(flags);
    out.precision(digits);
}

void printTurn(std::ostream& out, const Turn& t) {
    out << "  #" << t.number << "  " << label(t.request)
        << "  |  " << label(t.previous) << " -> " << label(t.choice.state)
        << "  |  " << describe(t.before) << " -> " << describe(t.after)
        << "\n      " << t.choice.reason << '\n';
}

void printStatus(std::ostream& out, const Pet& pet) {
    auto s = pet.current();
    out << "\n  " << face(pet.state()) << "   " << pet.name()
        << "   第 " << pet.rounds() << " 回合   " << label(pet.state()) << '\n';
    meter(out, "饥饿", s.hunger);
    meter(out, "精力", s.energy);
    meter(out, "情绪", s.mood);
    if (pet.rounds() == 0) {
        out << "  刚到新家，正在熟悉环境。\n";
    } else {
        out << "  原因  " << pet.history().back().choice.reason << '\n';
    }
    auto next = pet.preview(Command::Auto);
    out << "  下一步建议  " << label(next.choice.state)
        << " · " << next.choice.reason << '\n';
}

void compareActions(std::ostream& out, const Pet& pet) {
    out << "\n  操作预览（不计回合）  饥饿/精力/情绪\n";
    for (Command cmd : {Command::Feed, Command::Play, Command::Rest,
                        Command::Wait, Command::Auto}) {
        auto t = pet.preview(cmd);
        out << "  " << code(cmd) << "  " << label(cmd) << " -> "
            << label(t.choice.state) << "  " << describe(t.after)
            << "  " << t.choice.reason << '\n';
    }
}

void printHistory(std::ostream& out, const Pet& pet, int first, int last) {
    out << "\n  操作  |  行为变化  |  饥饿/精力/情绪\n";
    for (int i = first; i <= last; ++i) {
        printTurn(out, pet.history().at(i - 1));
    }
}

void printHelp(std::ostream& out) {
    out << R"(
  饲养手册
  三项属性限制在 0 至 100，饥饿越高越需要进食。
  行为       饥饿    精力    情绪
  进食        -30      +4      +6
  睡眠        +10     +35      +3
  玩耍        +16     -22     +20
  空闲         +8      -6      -5

  饥饿为零时喂食会改为空闲。过饿或过累时，玩耍改为自主处理。
  自主顺序为饥饿 >= 80 先吃，精力 <= 20 先睡，睡眠中精力 < 60 续睡。
  其余情况比较饥饿、100 减精力、100 减情绪、40，按表中顺序取最高分。
  输入序列示例 FFF 为连续喂食，WWWWWWWWAA 为等待后自主处理。
  查看、查询和改名均不消耗回合。每次操作完成后保存，离线时间不计。
)";
}

} // namespace pet
