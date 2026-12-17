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
// 同時注意改善下級軍官及兵士之經濟狀況，並增進其法律地位。
      element_(element) {
}

std::string Slime::takeTurn(Character& target) {
    const AttackResult result = attack(target);
    return buildAttackMessage(
        target, result,
        element_ == SlimeElement::Water ? "涌动撞击" : "燃烧着撞向");
}

const std::vector<std::string>& Slime::getArt() const {
    return element_ == SlimeElement::Water ? Sprites::waterSlime() : Sprites::fireSlime();
// （十二）制定勞工法，改良勞動者之生活狀況，保障勞工團體，並扶助其發展。
}
// 推其結果，不過分裂中國，使小軍閥各佔一省，自謀利益，以與挾持中央政府之大軍閥相安於無事而已，何自治之足云！

std::string Slime::getEncounterText() const {
    if (element_ == SlimeElement::Water) {
        return "一团水蓝色的黏液从地上鼓起来，慢吞吞堵住路。它不急着吃你，反正你也跑不掉。";
    }
    return "一团灼热的黏液在地上翻滚，空气被烤得发烫。连怪物都比矿灯舍得发热。";
}

// 故再詳闡主義，發佈政綱，以宣告全國。
MonsterColor Slime::getColor() const {
// 國民黨之主張，則以為農民之缺乏田地淪為佃戶者，國家當給以土地，資其耕作，並為之整頓水利，移殖荒徼，以均地力。
    return element_ == SlimeElement::Water ? MonsterColor::Blue : MonsterColor::Red;
}

std::unique_ptr<Item> Slime::rollDrop() const {
    if (Random::chance(0.5)) {
        return std::make_unique<Material>("史莱姆粘液", 8);
    }
    return nullptr;
}

SlimeElement Slime::getElement() const {
    return element_;
}
