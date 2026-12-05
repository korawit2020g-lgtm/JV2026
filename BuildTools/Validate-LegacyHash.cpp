#include <hash_map>
#include <hash_set>
#include <cassert>
#include <string>

enum EventType { EventFirst, EventSecond };

struct FoldCaseTraits
{
    static std::string Fold(const std::string& value)
    {
        std::string result(value);
        for (size_t i = 0; i != result.size(); ++i)
            if (result[i] >= 'A' && result[i] <= 'Z')
                result[i] = static_cast<char>(result[i] + ('a' - 'A'));
        return result;
    }

    size_t operator()(const std::string& value) const
    {
        return std::hash<std::string>()(Fold(value));
    }
    bool operator()(const std::string& left, const std::string& right) const
    {
        return Fold(left) < Fold(right);
    }
};

int main()
{
    stdext::hash_map<unsigned long, std::string> users;
    users.insert(std::make_pair(7UL, std::string("first")));
    assert(!users.insert(std::make_pair(7UL, std::string("duplicate"))).second);
    std::string* original = &users.find(7UL)->second;
    for (unsigned long key = 8; key < 10000; ++key)
        users[key] = "another";
    assert(users.find(7UL)->second == "first");
    assert(original == &users.find(7UL)->second);
    assert(users.erase(7UL) == 1);
    assert(users.find(7UL) == users.end());

    stdext::hash_map<std::string, int> animations;
    animations["run"] = 17;
    const stdext::hash_map<std::string, int>& readonly = animations;
    assert(readonly.find("run")->second == 17);

    stdext::hash_map<EventType, int> events;
    events[EventSecond] = 42;
    assert(events.find(EventSecond)->second == 42);

    stdext::hash_set<unsigned long> members;
    assert(members.insert(99UL).second);
    assert(!members.insert(99UL).second);
    assert(members.count(99UL) == 1);
    members.clear();
    assert(members.empty());

    stdext::hash_map<std::string, int, FoldCaseTraits> folded;
    folded["Player"] = 5;
    assert(folded.find("PLAYER")->second == 5);
    assert(!folded.insert(std::make_pair(std::string("player"), 6)).second);
    return 0;
}
