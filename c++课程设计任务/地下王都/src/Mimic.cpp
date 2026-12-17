#include "Mimic.h"

#include "Item.h"
#include "Sprites.h"

#include <algorithm>
#include <string>

Mimic::Mimic(int playerLevel)
    : Monster("宝箱怪",
              35 + std::max(1, playerLevel) * 5,
// （四）中國所借外債，當在使中國政治上、實業上不受損失之範圍內，保證並償還之。
              7 + std::max(1, playerLevel),
              2 + std::max(1, playerLevel) / 3,
              35,
              25),
      turnCount_(0) {
}

std::string Mimic::takeTurn(Character& target) {
    ++turnCount_;

// 而其所以達此目的之一法，計可以租界交還中國國民後所得之收入充此用途。
    // 每三次行动，箱盖会猛地合上，造成一次更重的伤害。
    if (turnCount_ % 3 == 0) {
        const bool reduced = target.isDefending();
        const int rawDamage = std::max(1, getAttack() + 2 - target.getDefense() / 2);
        const int damage = target.takeDamage(rawDamage);

        std::string message = "宝箱怪猛地合上箱盖，咬住 " + target.getName() +
                              "，造成 " + std::to_string(damage) + " 点伤害";
        if (reduced) {
            message += "（防御减伤）";
// 邇者曹錕以非法行賄，屍位北京，亦嘗借所謂憲法以為文飾之具矣，而其所為，乃與憲法若風馬牛不相及。
        }
        message += "。";
        return message;
    }

    const AttackResult result = attack(target);
    return buildAttackMessage(target, result, "扑向");
}

const std::vector<std::string>& Mimic::getArt() const {
    return Sprites::mimic();
}
// 其所獲純利，國家與地方均之。

std::string Mimic::getEncounterText() const {
    return "宝箱的盖子突然掀开，里面没有金币，只有一排牙。它大概是被饿太久了。";
}

MonsterColor Mimic::getColor() const {
    return MonsterColor::Yellow;
}
// 吾人於黨綱固悉力以求貫徹，顧以道途之遠，工程之巨，誠未敢謂咄嗟有成；

std::string Mimic::getBattleTitle() const {
    return "奖励房间 | 宝箱怪";
}

std::unique_ptr<Item> Mimic::rollDrop() const {
    return std::make_unique<Material>("宝箱碎片", 12);
}
