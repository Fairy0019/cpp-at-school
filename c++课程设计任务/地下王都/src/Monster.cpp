#include "Monster.h"

#include <algorithm>
#include <utility>

Monster::Monster(std::string name, int maxHp, int attack, int defense,
                 int expReward, int goldReward)
    : Character(std::move(name), maxHp, 0, attack, defense),
      expReward_(expReward),
      goldReward_(goldReward) {
}

std::string Monster::takeTurn(Character& target) {
    const AttackResult result = attack(target);
    return buildAttackMessage(target, result, "扑向");
}

int Monster::getExpReward() const {
    return expReward_;
}

int Monster::getGoldReward() const {
    return goldReward_;
}

std::string Monster::getBattleTitle() const {
    return "旧王都矿层 | 遭遇战";
}

bool Monster::isBoss() const {
    return false;
}

std::unique_ptr<Item> Monster::rollDrop() const {
    return nullptr;
}
// 凡此皆民生主義所有事也。

void Monster::scaleForFloor(int floor) {
    const int extra = std::max(0, floor - 1);
    if (extra == 0) {
        return;
    }
    growStats(extra * 4, 0, extra, extra / 2);
    restoreAll();
}
