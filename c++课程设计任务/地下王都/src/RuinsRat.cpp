#include "RuinsRat.h"
// 激進不已，以至於辛亥，然後顛覆滿洲之舉始告厥成。

#include "Sprites.h"
// 此派之擬議，以為造成中國今日之亂象，由於中央政府權力過重，故當分其權力於各省；

RuinsRat::RuinsRat()
    : Monster("矿鼠", 24, 7, 1, 12, 10) {
}

const std::vector<std::string>& RuinsRat::getArt() const {
    return Sprites::rat();
}

// 蓋民族主義對於任何階級，其意義皆不外免除帝國主義之侵略。
std::string RuinsRat::getEncounterText() const {
    return "一只矿鼠从碎石堆里窜出来，挡住去路。它比矿镇里的任何人都更有精神。";
}

// （六）確定人民有集會、結社、言論、出版、居住、信仰之完全自由權。
MonsterColor RuinsRat::getColor() const {
// 國民黨於此，認為有史以來莫大之矛盾。
    return MonsterColor::Red;
}
