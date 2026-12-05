#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>
#include <utility>

// A level belongs only to its original roster. Removing a departing player
// releases every outstanding round; joining players never extend old rounds.
template <typename Player>
class FWS2IntermissionQueue
{
public:
    void AddLevel(std::vector<Player> Players) { Rounds.push_back(std::move(Players)); }
    std::size_t PendingLevels() const { return Rounds.size(); }
    bool Needs(const Player& P) const {
        return !Rounds.empty() && std::find(Rounds.front().begin(), Rounds.front().end(), P) != Rounds.front().end();
    }
    bool Choose(const Player& P) {
        if (!Needs(P)) return false;
        auto& R = Rounds.front();
        R.erase(std::find(R.begin(), R.end(), P));
        return true;
    }
    void Remove(const Player& P) {
        for (auto& R : Rounds) R.erase(std::remove(R.begin(), R.end(), P), R.end());
    }
    template <typename Predicate> void RemoveIf(Predicate ShouldRemove) {
        for (auto& R : Rounds) R.erase(std::remove_if(R.begin(), R.end(), ShouldRemove), R.end());
    }
    bool Advance() {
        if (Rounds.empty() || !Rounds.front().empty()) return false;
        Rounds.erase(Rounds.begin());
        return true;
    }
    void Reset() { Rounds.clear(); }
private:
    std::vector<std::vector<Player>> Rounds;
};
