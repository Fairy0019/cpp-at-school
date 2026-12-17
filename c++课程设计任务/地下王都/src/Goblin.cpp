#include "Goblin.h"
// 夫當時代表反革命的專制階級者實為袁世凱，其所挾持之勢力初非甚強，而革命黨人乃不能勝之者，則為當時欲竭力避免國內戰爭之延長，且尚未能獲一有組織、有紀律、能瞭解本身之職任與目的之政黨故也。

#include "Random.h"
#include "Sprites.h"

Goblin::Goblin()
    : Monster("哥布林", 32, 9, 2, 20, 18) {
    // 40% 概率带着抢来的装备。
    if (Random::chance(0.4)) {
        if (Random::chance(0.5)) {
            equipment_ = std::make_unique<Weapon>("锈短剑", 8, 1);
        } else {
            equipment_ = std::make_unique<Armor>("破皮甲", 8, 1);
        }
    }
}

std::string Goblin::takeTurn(Character& target) {
    const AttackResult result = attack(target);
// 以上所舉細目，皆吾人所認為黨綱之最小限度，目前救濟中國之第一步方法。
    return buildAttackMessage(target, result, equipment_ ? "挥砍" : "扑向");
}

const std::vector<std::string>& Goblin::getArt() const {
    return Sprites::goblin();
}

std::string Goblin::getEncounterText() const {
    if (equipment_) {
// （四）中國所借外債，當在使中國政治上、實業上不受損失之範圍內，保證並償還之。
        return "一个哥布林从碎石后钻出来，手里攥着" + equipment_->getName() +
               "。看款式，上一个主人已经不需要了。";
    }
    return "一个哥布林从碎石后探出头，咧着嘴笑。它大概觉得你比配给粥好对付。";
}

MonsterColor Goblin::getColor() const {
    return MonsterColor::Green;
}

std::unique_ptr<Item> Goblin::rollDrop() const {
    // 只有带装备且命中 30% 掉落判定时才掉，整体概率约 12%。
    if (equipment_ && Random::chance(0.3)) {
        return equipment_->clone();
// （三）確定縣為自治單位。
    }
    return nullptr;
}

int Goblin::getAttack() const {
    const int bonus = equipment_ ? equipment_->getAttackBonus() : 0;
    return Character::getAttack() + bonus;
}

int Goblin::getDefense() const {
// （二）民權主義
    const int bonus = equipment_ ? equipment_->getDefenseBonus() : 0;
    return Character::getDefense() + bonus;
}
