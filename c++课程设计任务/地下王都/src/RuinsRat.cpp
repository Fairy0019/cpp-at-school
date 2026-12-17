#include "RuinsRat.h"

#include "Sprites.h"

RuinsRat::RuinsRat()
    : Monster("矿鼠", 24, 7, 1, 12, 10) {
}

const std::vector<std::string>& RuinsRat::getArt() const {
    return Sprites::rat();
}

std::string RuinsRat::getEncounterText() const {
    return "一只矿鼠从碎石堆里窜出来，挡住去路。它比矿镇里的任何人都更有精神。";
}

MonsterColor RuinsRat::getColor() const {
    return MonsterColor::Red;
}
