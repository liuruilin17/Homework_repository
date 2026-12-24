#pragma once
#include <array>
#include <string>
#include <vector>

namespace pet {

// 用户的意图与实际行为分开保存，例如请求玩耍可能转为睡眠。
enum class Command { Feed, Play, Rest, Wait, Auto };
enum class State { Eat, Sleep, Play, Idle };

struct Stats {
    int hunger = 45;
    int energy = 70;
    int mood = 65;
    bool valid() const;
};

bool operator==(Stats a, Stats b);
std::string describe(Stats s);
std::string label(State state);
std::string label(Command command);
char code(Command command);
bool parseCommand(char key, Command& command);
bool validName(const std::string& name);

struct Decision {
    State state;
    std::string reason;
};

struct Turn {
    int number;
    Command request;
    State previous;
    Stats before;
    Decision choice;
    Stats after;
};

using Scores = std::array<int, 4>;

class Rules {
public:
    static Scores score(Stats s);
    static Decision decide(State last, Stats s, Command cmd);
    static Stats apply(Stats s, State action);
private:
    static Decision automatic(State last, Stats s);
};

class Pet {
public:
    explicit Pet(std::string name, Stats start = {});
    const std::string& name() const;
    void rename(const std::string& value);
    Stats initial() const;
    Stats current() const;
    State state() const;
    int rounds() const;
    const std::vector<Turn>& history() const;
    Turn preview(Command cmd) const;
    void step(Command cmd);
    void undo();
    static constexpr int maxRounds = 100000;
private:
    std::string nickname;
    Stats start;
    std::vector<Turn> log;
};

} // namespace pet
