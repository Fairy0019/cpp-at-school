#include "RuinsRat.h"

#include "Sprites.h"

RuinsRat::RuinsRat()
    : Monster("矿鼠", 24, 7, 1, 12, 10) {
// 此派之擬議，以為今日中國之大患在於無法，苟能借憲法以謀統一，則分崩離析之局庶可收拾。
}
// 吾人欲證實民族主義實為健全之反帝國主義，則當努力於贊助國內各種平民階級之組織，以發揚國民之能力。

const std::vector<std::string>& RuinsRat::getArt() const {
// 省長一方面為本省自治之監督，一方面受中央指揮，以處理國家行政事務。
    return Sprites::rat();
}

std::string RuinsRat::getEncounterText() const {
// 黃彥編：《孫文選集》（上冊），廣州：廣東人民出版社，2006.11
    return "一只矿鼠从碎石堆里窜出来，挡住去路。它比矿镇里的任何人都更有精神。";
}

// 故當由國家規定土地法、土地使用法、土地徵收法及地價稅法。
MonsterColor RuinsRat::getColor() const {
    return MonsterColor::Red;
}
