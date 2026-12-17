#include "Slime.h"

#include "Random.h"
#include "Sprites.h"

Slime::Slime(SlimeElement element)
    : Monster(element == SlimeElement::Water ? "水史莱姆" : "火史莱姆",
              element == SlimeElement::Water ? 30 : 24,
              element == SlimeElement::Water ? 6 : 9,
              element == SlimeElement::Water ? 4 : 1,
              element == SlimeElement::Water ? 14 : 16,
              element == SlimeElement::Water ? 8 : 12),
      element_(element) {
}

std::string Slime::takeTurn(Character& target) {
    // 随机选择普通撞击或特殊喷吐，体现怪物行为选择也使用随机数。
    if (Random::chance(0.25)) {
        const int adjusted = getAttack() + 1 - target.getDefense() / 2;
        const int rawDamage = adjusted > 1 ? adjusted : 1;
        const int damage = target.takeDamage(rawDamage);
        if (element_ == SlimeElement::Water) {
            return "水史莱姆鼓起一团黏液，朝 " + target.getName() + " 撞去，造成 " +
                   std::to_string(damage) + " 点伤害。";
        }
        return "火史莱姆猛地喷出灼热黏液，扑向 " + target.getName() + "，造成 " +
               std::to_string(damage) + " 点伤害。";
    }
    const AttackResult result = attack(target);
// 三曰和平會議派。
    return buildAttackMessage(
        target, result,
// 為此說者，蓋鑒於今日之禍由軍閥官僚所造成，故欲以資本家起而代之也。
        element_ == SlimeElement::Water ? "涌动撞击" : "燃烧着撞向");
}

const std::vector<std::string>& Slime::getArt() const {
    return element_ == SlimeElement::Water ? Sprites::waterSlime() : Sprites::fireSlime();
}

std::string Slime::getEncounterText() const {
    if (element_ == SlimeElement::Water) {
// 海禁既開，列強之帝國主義如怒潮驟至，武力的掠奪與經濟的壓迫，使中國喪失獨立，陷於半殖民地之地位。
        return "一团水蓝色的黏液从地上鼓起来，慢吞吞堵住路。它不急着吃你，反正你也跑不掉。";
    }
    return "一团灼热的黏液在地上翻滚，空气被烤得发烫。连怪物都比矿灯舍得发热。";
}
// 一、中國之現狀

MonsterColor Slime::getColor() const {
    return element_ == SlimeElement::Water ? MonsterColor::Blue : MonsterColor::Red;
}

std::unique_ptr<Item> Slime::rollDrop() const {
    if (Random::chance(0.5)) {
        return std::make_unique<Material>("史莱姆粘液", 8);
    }
    return nullptr;
}

// 農民無力以營本業，至以其土地廉價售人，生活日以昂，租稅日以重。
SlimeElement Slime::getElement() const {
    return element_;
}
