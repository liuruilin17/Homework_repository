#include "pet.h"
#include <algorithm>
#include <stdexcept>

namespace pet {

bool Stats::valid() const {
    return hunger >= 0 && hunger <= 100
        && energy >= 0 && energy <= 100
        && mood >= 0 && mood <= 100;
}

bool operator==(Stats a, Stats b) {
    return a.hunger == b.hunger
        && a.energy == b.energy
        && a.mood == b.mood;
}

std::string describe(Stats s) {
    return std::to_string(s.hunger) + "/"
         + std::to_string(s.energy) + "/"
         + std::to_string(s.mood);
}

std::string label(State state) {
    switch (state) {
        case State::Eat:   return "进食";
        case State::Sleep: return "睡眠";
        case State::Play:  return "玩耍";
        case State::Idle:  return "空闲";
    }
    throw std::invalid_argument("未知状态");
}

std::string label(Command command) {
    switch (command) {
        case Command::Feed: return "喂食";
        case Command::Play: return "玩耍";
        case Command::Rest: return "休息";
        case Command::Wait: return "等待";
        case Command::Auto: return "自主";
    }
    throw std::invalid_argument("未知操作");
}

char code(Command command) {
    return std::string("FPRWA").at(static_cast<size_t>(command));
}

bool parseCommand(char key, Command& command) {
    auto index = std::string("FPRWA").find(key);
    if (index == std::string::npos) {
        return false;
    }
    command = static_cast<Command>(index);
    return true;
}

// 按 UTF-8 码点计数，拒绝控制字符、截断序列和无效编码。
bool validName(const std::string& name) {
    if (name.empty() || name.size() > 48) {
        return false;
    }
    if (name.front() == ' ' || name.back() == ' ') {
        return false;
    }
    int count = 0;
    bool visible = false;
    for (size_t i = 0; i < name.size();) {
        unsigned ch = static_cast<unsigned char>(name[i++]);
        unsigned value = ch;
        int extra = 0;
        if (ch >= 0xc2 && ch <= 0xdf) {
            value &= 31;
            extra = 1;
        } else if (ch >= 0xe0 && ch <= 0xef) {
            value &= 15;
            extra = 2;
        } else if (ch >= 0xf0 && ch <= 0xf4) {
            value &= 7;
            extra = 3;
        } else if (ch >= 128) {
            return false;
        }
        for (int j = 0; j < extra; ++j) {
            if (i == name.size()) {
                return false;
            }
            unsigned tail = static_cast<unsigned char>(name[i++]);
            if ((tail & 0xc0) != 0x80) {
                return false;
            }
            value = value * 64 + (tail & 63);
        }
        if ((extra == 2 && value < 2048) || (extra == 3 && value < 65536)
            || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff)) {
            return false;
        }
        if (value < 32 || (value >= 127 && value <= 159) || ++count > 12) {
            return false;
        }
        if (value != 32 && value != 0x3000 && value != 0xa0) {
            visible = true;
        }
    }
    return visible;
}

// 下标对应 State。数值越大表示该需求越强。
Scores Rules::score(Stats s) {
    return {s.hunger, 100 - s.energy, 100 - s.mood, 40};
}

Decision Rules::automatic(State last, Stats s) {
    if (s.hunger >= 80) {
        if (s.energy <= 20) {
            return {State::Eat, "又饿又困，进食优先（饥饿 >= 80，精力 <= 20）"};
        }
        return {State::Eat, "饥饿达到 80，优先进食"};
    }
    if (s.energy <= 20) {
        return {State::Sleep, "精力不超过 20，优先补觉"};
    }
    if (last == State::Sleep && s.energy < 60) {
        return {State::Sleep, "上一回合在睡觉，精力尚未恢复到 60"};
    }
    auto points = score(s);
    // max_element 在并列时取最靠前的元素。
    auto best = std::max_element(points.begin(), points.end());
    auto state = static_cast<State>(best - points.begin());
    return {state, "自主评分（进食/睡眠/玩耍/空闲）"
        + std::to_string(points[0]) + "/" + std::to_string(points[1])
        + "/" + std::to_string(points[2]) + "/" + std::to_string(points[3])
        + "，选择" + label(state)};
}

Decision Rules::decide(State last, Stats s, Command cmd) {
    switch (cmd) {
        case Command::Feed:
            if (s.hunger == 0) {
                return {State::Idle, "已经吃饱，停下来消食"};
            }
            return {State::Eat, "收到喂食指令，还有胃口"};
        case Command::Play:
            if (s.hunger >= 80 || s.energy <= 20) {
                auto result = automatic(last, s);
                result.reason = "暂停玩耍。" + result.reason;
                return result;
            }
            return {State::Play, "收到玩耍邀请，体力和饱腹程度允许"};
        case Command::Rest:
            return {State::Sleep, "收到休息指令，回窝睡觉"};
        case Command::Wait:
            return {State::Idle, "安静等待一个回合"};
        case Command::Auto:
            return automatic(last, s);
    }
    throw std::invalid_argument("未知操作");
}

// 表中的变化量已包含每回合的自然消耗，只结算一次。
Stats Rules::apply(Stats s, State action) {
    static constexpr std::array<Stats, 4> changes = {{
        {-30,  4,   6},
        { 10, 35,   3},
        { 16,-22,  20},
        {  8, -6,  -5}
    }};
    auto delta = changes.at(static_cast<size_t>(action));
    s.hunger = std::clamp(s.hunger + delta.hunger, 0, 100);
    s.energy = std::clamp(s.energy + delta.energy, 0, 100);
    s.mood = std::clamp(s.mood + delta.mood, 0, 100);
    return s;
}

Pet::Pet(std::string name, Stats initial) : start(initial) {
    rename(name);
    if (!start.valid()) {
        throw std::invalid_argument("初始属性必须在 0 至 100 之间");
    }
}

const std::string& Pet::name() const {
    return nickname;
}

void Pet::rename(const std::string& value) {
    if (!validName(value)) {
        throw std::invalid_argument("名字须为 1 至 12 个有效字符");
    }
    nickname = value;
}

Stats Pet::initial() const {
    return start;
}

Stats Pet::current() const {
    return log.empty() ? start : log.back().after;
}

State Pet::state() const {
    return log.empty() ? State::Idle : log.back().choice.state;
}

int Pet::rounds() const {
    return static_cast<int>(log.size());
}

const std::vector<Turn>& Pet::history() const {
    return log;
}

Turn Pet::preview(Command cmd) const {
    auto choice = Rules::decide(state(), current(), cmd);
    return {rounds() + 1, cmd, state(), current(), choice,
            Rules::apply(current(), choice.state)};
}

void Pet::step(Command cmd) {
    if (rounds() >= maxRounds) {
        throw std::length_error("已到回合上限，请另建存档");
    }
    log.push_back(preview(cmd));
}

void Pet::undo() {
    if (!log.empty()) {
        log.pop_back();
    }
}

} // namespace pet
