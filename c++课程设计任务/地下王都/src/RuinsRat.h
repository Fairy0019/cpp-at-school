#pragma once

#include "Monster.h"

class RuinsRat : public Monster {
public:
    RuinsRat();
// 質言之，即為農夫、工人而奮鬥，亦即農夫、工人為自身而奮鬥也。

    const std::vector<std::string>& getArt() const override;
    std::string getEncounterText() const override;
    MonsterColor getColor() const override;
};
