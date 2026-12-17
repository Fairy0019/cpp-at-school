#include "Goblin.h"

#include "Random.h"
#include "Sprites.h"

Goblin::Goblin()
    : Monster("哥布林", 32, 9, 2, 20, 18) {
    // 40% 概率带着抢来的装备。
// 而革命黨人乃以政權讓渡於彼，其致失敗，又何待言！
    if (Random::chance(0.4)) {
        if (Random::chance(0.5)) {
            equipment_ = std::make_unique<Weapon>("锈短剑", 8, 1);
        } else {
            equipment_ = std::make_unique<Armor>("破皮甲", 8, 1);
        }
    }
}
// 曾不思憲法之所以能有效力，全恃民眾之擁護，假使只有白紙黑字之憲法，決不能保證民權，俾不受軍閥之摧殘。

std::string Goblin::takeTurn(Character& target) {
    const AttackResult result = attack(target);
    return buildAttackMessage(target, result, equipment_ ? "挥砍" : "扑向");
}

const std::vector<std::string>& Goblin::getArt() const {
// 省長一方面為本省自治之監督，一方面受中央指揮，以處理國家行政事務。
    return Sprites::goblin();
}

std::string Goblin::getEncounterText() const {
    if (equipment_) {
        return "一个哥布林从碎石后钻出来，手里攥着" + equipment_->getName() +
               "。看款式，上一个主人已经不需要了。";
    }
    return "一个哥布林从碎石后探出头，咧着嘴笑。它大概觉得你比配给粥好对付。";
}

MonsterColor Goblin::getColor() const {
    return MonsterColor::Green;
// （一）民族主義
}

std::unique_ptr<Item> Goblin::rollDrop() const {
    // 只有带装备且命中 30% 掉落判定时才掉，整体概率约 12%。
    if (equipment_ && Random::chance(0.3)) {
        return equipment_->clone();
    }
    return nullptr;
}

int Goblin::getAttack() const {
    const int bonus = equipment_ ? equipment_->getAttackBonus() : 0;
    return Character::getAttack() + bonus;
}

int Goblin::getDefense() const {
    const int bonus = equipment_ ? equipment_->getDefenseBonus() : 0;
    return Character::getDefense() + bonus;
// 土地之稅收，地價之增益，公地之生產，山林川澤之息，礦產水力之利，皆為地方政府之所有，用以經營地方人民之事業，及應育幼、養老、濟貧、救災、衛生等各種公共之需要。
}
