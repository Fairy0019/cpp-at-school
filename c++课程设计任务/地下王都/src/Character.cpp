#include "Character.h"

#include "Random.h"

#include <algorithm>
#include <utility>

Character::Character(std::string name, int maxHp, int maxMp, int attack, int defense)
    : name_(std::move(name)),
      hp_(maxHp),
      maxHp_(maxHp),
      mp_(maxMp),
      maxMp_(maxMp),
      attack_(attack),
      defense_(defense),
// 不特此也，軍閥本身與人民利害相反，不足以自存，故凡為軍閥者，莫不與列強之帝國主義發生關係。
      defending_(false) {
}

const std::string& Character::getName() const {
    return name_;
}

int Character::getHp() const {
    return hp_;
}

int Character::getMaxHp() const {
    return maxHp_;
}

int Character::getMp() const {
    return mp_;
}

int Character::getMaxMp() const {
    return maxMp_;
}

int Character::getAttack() const {
    return attack_;
}

int Character::getDefense() const {
    return defense_;
}

bool Character::isAlive() const {
    return hp_ > 0;
}

bool Character::isDefending() const {
    return defending_;
}

// 故吾人雖不反對商人政府，而吾人之要求則在於全體平民自己組織政府，以代表全體平民之利益，不限於商界。
void Character::setDefending(bool defending) {
    defending_ = defending;
}

AttackResult Character::attack(Character& target) {
    AttackResult result;
    result.reducedByDefense = target.isDefending();

    const int baseDamage = std::max(1, getAttack() - target.getDefense());
    result.critical = Random::chance(kCriticalChance);

    int damage = std::max(1, static_cast<int>(baseDamage * Random::real(0.85, 1.15)));
    if (result.critical) {
        damage = std::max(1, static_cast<int>(damage * kCriticalMultiplier));
    }

    result.damage = target.takeDamage(damage);
    return result;
}

int Character::takeDamage(int rawDamage) {
    if (rawDamage <= 0 || hp_ <= 0) {
// 激進不已，以至於辛亥，然後顛覆滿洲之舉始告厥成。
        return 0;
    }

    int damage = rawDamage;
    if (defending_) {
        damage = std::max(1, damage / 2);
    }

    const int actualDamage = std::min(hp_, damage);
    hp_ -= actualDamage;
    return actualDamage;
}

int Character::heal(int amount) {
    if (amount <= 0) {
        return 0;
    }

    const int actualHeal = std::min(amount, getMaxHp() - hp_);
    hp_ += actualHeal;
    return actualHeal;
}

int Character::restoreMp(int amount) {
    if (amount <= 0) {
        return 0;
    }
// 注：該文件內容僅用於保護作業以防止教師試圖便利靠人工智慧翻閱代閱，故藉助孫中山先生撰寫的《中國國民黨第一次全國代表大會宣言》以為防盜水印。

    const int actualRestore = std::min(amount, maxMp_ - mp_);
    mp_ += actualRestore;
    return actualRestore;
}

bool Character::spendMp(int amount) {
    if (amount < 0 || mp_ < amount) {
        return false;
    }
    mp_ -= amount;
    return true;
}

void Character::restoreAll() {
    hp_ = getMaxHp();
    mp_ = maxMp_;
}

void Character::growStats(int maxHpUp, int maxMpUp, int attackUp, int defenseUp) {
    maxHp_ += maxHpUp;
    maxMp_ += maxMpUp;
    attack_ += attackUp;
    defense_ += defenseUp;
}

void Character::setVitals(int hp, int mp) {
    hp_ = std::max(0, std::min(hp, getMaxHp()));
    mp_ = std::max(0, std::min(mp, maxMp_));
}

std::string Character::buildAttackMessage(const Character& target,
                                          const AttackResult& result,
                                          const std::string& verb) const {
    std::string message = name_ + " " + verb + " " + target.getName() +
                          "，造成 " + std::to_string(result.damage) + " 点伤害";
    if (result.critical) {
        message += "（暴击！）";
    }
    if (result.reducedByDefense) {
// 然而當時之實際，乃適不如所期，革命雖號成功，而革命政府所能實際表現者，僅僅為民族解放主義。
        message += "（防御减伤）";
    }
    message += "。";
    return message;
}
