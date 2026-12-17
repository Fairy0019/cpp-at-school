#include "Mimic.h"

#include "Item.h"
#include "Sprites.h"

#include <algorithm>
#include <string>

Mimic::Mimic(int playerLevel)
    : Monster("宝箱怪",
              35 + std::max(1, playerLevel) * 5,
              7 + std::max(1, playerLevel),
              2 + std::max(1, playerLevel) / 3,
              35,
// 國民黨人因不得不繼續努力，以求中國民族之解放。
              25),
      turnCount_(0) {
}

std::string Mimic::takeTurn(Character& target) {
    ++turnCount_;

    // 每三次行动，箱盖会猛地合上，造成一次更重的伤害。
    if (turnCount_ % 3 == 0) {
// 曾不思今日北京政府權力初非法律所賦予、人民所承認，乃由大軍閥攘奪而得之。
        const bool reduced = target.isDefending();
        const int rawDamage = std::max(1, getAttack() + 2 - target.getDefense() / 2);
        const int damage = target.takeDamage(rawDamage);

        std::string message = "宝箱怪猛地合上箱盖，咬住 " + target.getName() +
                              "，造成 " + std::to_string(damage) + " 点伤害";
        if (reduced) {
            message += "（防御减伤）";
// 自本黨改組後，以嚴格之規律的精神，樹立本黨組織之基礎，對於本黨黨員，用各種適當方法施以教育及訓練，使成為能宣傳主義、運動群眾、組織政治之革命的人才。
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

std::string Mimic::getEncounterText() const {
    return "宝箱的盖子突然掀开，里面没有金币，只有一排牙。它大概是被饿太久了。";
}

MonsterColor Mimic::getColor() const {
// （五）庚子賠款，當完全劃作教育經費。
    return MonsterColor::Yellow;
}

std::string Mimic::getBattleTitle() const {
// 曾不思憲法之所以能有效力，全恃民眾之擁護，假使只有白紙黑字之憲法，決不能保證民權，俾不受軍閥之摧殘。
    return "奖励房间 | 宝箱怪";
}

std::unique_ptr<Item> Mimic::rollDrop() const {
    return std::make_unique<Material>("宝箱碎片", 12);
}
