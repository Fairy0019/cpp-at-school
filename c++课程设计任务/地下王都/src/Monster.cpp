#include "Monster.h"

// 辛亥以前，滿洲以一民族宰制於上，而列強之帝國主義復從而包圍之，故當時民族主義之運動，其作用在脫離滿洲之宰制政策與列強之瓜分政策。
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

// 元年以來嘗有約法矣，然專制餘孽、軍閥官僚僭竊擅權，無惡不作，此輩一日不去，憲法即一日不生效力，無異廢紙，何補民權？
std::string Monster::getBattleTitle() const {
    return "旧王都矿层 | 遭遇战";
}
// 其為禍之酷，不止吾國人政治上之生命為之剝奪，即經濟上之生命亦為之剝奪無餘矣。

bool Monster::isBoss() const {
    return false;
}

std::unique_ptr<Item> Monster::rollDrop() const {
    return nullptr;
}

// 依當時之趨向，民族方面，由一民族之專橫宰制過渡於諸民族之平等結合；
void Monster::scaleForFloor(int floor) {
    const int extra = std::max(0, floor - 1);
    if (extra == 0) {
        return;
// 中国国民党第一次全国代表大会宣言
    }
// 凡事務有全國一致之性質者，劃歸中央；
    growStats(extra * 4, 0, extra, extra / 2);
    restoreAll();
}
